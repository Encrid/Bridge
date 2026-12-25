/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "rules_word.h"

/*
** Draws a place outside the scratch arena. A list whose items begin at 0 has
** them in the row, so 0 is no fault in a value.
*/
static uint32_t draw_outside(const word_fault_t *f, rules_rng_t *r,
    uint32_t place)
{
    uint32_t at;

    if (f->a) {
        at = (uint32_t)abi_outside(r, place, f->a);
        return (at || f->place != WORD_BLOB ? at : f->a);
    }
    if (place)
        return (ABI_SCRATCH_AT + ABI_SCRATCH + 8 * rules_below(r, 900));
    return (8 * rules_below(r, ABI_SCRATCH_AT / 8));
}

/* Draws the value of a spoilt word. */
static uint32_t draw_bad(const word_fault_t *f, const word_plan_t *q,
    rules_rng_t *r, uint32_t place)
{
    if (f->bad == WORD_FROM || f->bad == WORD_PAST)
        return ((f->bad == WORD_PAST ? q->p.declared : f->a)
            + (rules_below(r, 2) ? rules_below(r, f->b) : 0));
    if (f->bad == WORD_SLOT)
        return (q->slot[f->a]);
    if (f->bad == WORD_ODD)
        return (ABI_SCRATCH_AT + 2048 + rules_below(r, 64) * 8 + 1
            + rules_below(r, 7));
    if (f->bad == WORD_OUT)
        return (draw_outside(f, r, place));
    return (f->a);
}

/* Puts a text in place of a blob, and its length after its place. */
static void put_text(word_plan_t *q, uint32_t blob, const char *text)
{
    abi_step_t *s = &q->p.steps[q->p.step_count - 1];
    const uint32_t len = (uint32_t)strlen(text);

    memcpy(q->p.blobs[blob], text, len);
    q->p.blob_len[blob] = len;
    for (uint32_t i = 2; i + 1 < s->count; i++)
        if (s->words[i] == (ABI_BLOB | blob))
            s->words[i + 1] = len;
}

/* Puts v in a field of a term: its slot, access, oper or field. */
static void put_term(word_plan_t *q, uint32_t word, uint32_t v)
{
    static const uint32_t AT[4] = { 0, 4, 5, 6 };
    static const uint32_t LEN[4] = { 4, 1, 1, 2 };

    memcpy(q->p.blobs[q->terms] + word / 4 * sizeof(bridge_term_t)
        + AT[word % 4], &v, LEN[word % 4]);
}

static void spoil(word_plan_t *q, const word_fault_t *f, uint32_t v)
{
    const uint32_t blob = q->blob + f->word / 16;

    if (f->bad == WORD_SAME)
        return;
    if (f->bad == WORD_NAMED)
        put_text(q, blob, f->with);
    else if (f->place == WORD_TERM)
        put_term(q, f->word, v);
    else if (f->place == WORD_BLOB)
        memcpy(q->p.blobs[blob] + 4 * (f->word % 16), &v, 4);
    else if (f->place == WORD_CHANGES)
        q->p.changes = (int32_t)v;
    else if (f->place == WORD_SPAWNS)
        q->p.spawns = (int32_t)v;
    else
        q->p.steps[q->p.step_count - 1].words[2 + f->word] = v;
}

/* Writes the text of a fault: $n, $s and $v are what it names. */
static void write_why(word_plan_t *q, const word_fault_t *f, uint32_t v)
{
    char *why = q->p.why;
    const size_t most = sizeof(q->p.why);
    size_t at = 0;
    char number[16];
    const char *part;

    snprintf(number, sizeof(number), "%u", v);
    for (const char *c = f->text; *c && at + 1 < most; c++) {
        part = c[0] != '$' ? nullptr : c[1] == 'n' ? q->p.name
            : c[1] == 's' ? q->sub : number;
        if (!part) {
            why[at++] = *c;
            continue;
        }
        at += (size_t)snprintf(why + at, most - at, "%s", part);
        c++;
    }
    why[at < most ? at : most - 1] = '\0';
    q->p.where = q->p.steps[q->p.step_count - 1].words[1] ? ABI_IN_ACT
        : ABI_AT_LOAD;
}

/* A system with 1 term and no change, of a function that the module has. */
static void add_late(word_plan_t *q)
{
    const bridge_term_t term = { q->slot[WORD_POS], BRIDGE_READ, BRIDGE_AND,
        0 };
    const char *late = strcmp(q->sub, "look") ? "look" : "walk";
    const int64_t name = abi_blob(&q->p, late, 4);
    const int64_t phase = abi_blob(&q->p, "update", 6);

    word_add(q, 0, (int64_t[14]){ ABI_ADD_SYSTEM,
        sizeof(bridge_system_statement_t), name, 4, phase, 6,
        abi_blob(&q->p, &term, sizeof(term)), 1, 0, 0, 0, 0, BRIDGE_IDLE_RUN,
        BRIDGE_RUN_SHARED }, 14);
}

/*
** A spawn after a refused call, which says it if it has an id. Or a module that
** insists adds a system after a refused call of its init: the text stays that
** of the first refusal.
*/
static void go_on(word_plan_t *q, const word_fault_t *f, rules_rng_t *r)
{
    q->p.insists = !q->p.steps[q->p.step_count - 1].words[1]
        && rules_below(r, 2);
    if (q->p.insists) {
        add_late(q);
        return;
    }
    if (f->place == WORD_SPAWNS)
        return;
    if (q->p.spawns == BRIDGE_NONE)
        q->p.spawns = 1;
    word_add(q, (uint32_t)q->p.steps[q->p.step_count - 1].words[1],
        (int64_t[3]){ ABI_SPAWN, 1, 1 }, 3);
}

/* A bare world keeps the entities of its trials, so each trial has its own. */
static bool renew(abi_world_t *x, rules_try_t *t)
{
    abi_close(x);
    if (!abi_open(x, true))
        return (true);
    snprintf(t->why, sizeof(t->why), "no bare world: %.300s", x->heard);
    return (false);
}

/*
** Tries the call with its word spoilt, which must be refused with its text:
** a spawn after it gives no id, as the module does not go on. Then its
** twin, which must work. The twin of a fault of a bare world is the same
** plan in a world that has a budget. Where nothing is spoilt, the fault must
** be noticed as missing.
*/
static bool try_fault(abi_world_t *x, const word_fault_t *f, rules_rng_t *r,
    bool spoils, rules_try_t *t)
{
    static word_plan_t q;
    const rules_rng_t from = *r;
    char why[sizeof(t->why)];
    uint32_t v;
    bool bare;
    bool ok = true;

    for (uint32_t i = 0; ok && i < 3; i++) {
        if (i == 1 && f->bad != WORD_OUT)
            continue;
        *r = from;
        q = (word_plan_t){ .p = { .persistent = BRIDGE_NONE,
            .spawns = BRIDGE_NONE } };
        f->make(&q, r);
        v = draw_bad(f, &q, r, i);
        if (i < 2) {
            if (spoils)
                spoil(&q, f, v);
            write_why(&q, f, v);
            go_on(&q, f, r);
        }
        bare = f->bare && spoils && i < 2;
        ok = (!bare || renew(&x[1], t)) && abi_try(&x[bare], &q.p, t);
        if (ok && i < 2 && abi_said(x, "went on"))
            ok = abi_say_fault(t, x, "a call after the refused one acted");
        if (ok)
            continue;
        memcpy(why, t->why, sizeof(why));
        snprintf(t->why, sizeof(t->why), "%s, %s: %s", f->name, i < 2
            ? "fault" : "twin", why);
    }
    return (ok);
}

/* With the flag unspoilt, the try is wrong if 1 fault is not noticed. */
static bool try_all(abi_world_t *x, const word_fault_t *f, uint32_t n,
    rules_try_t *t)
{
    const bool spoils = !t->flag || strcmp(t->flag, "unspoilt");
    rules_rng_t r;
    uint32_t picked = 0;
    bool ok = true;

    for (uint32_t k = 0; ok && k < n; k++) {
        if (spoils && t->flag && strcmp(t->flag, f[k].name))
            continue;
        r = (rules_rng_t){ t->seed * 0x9e3779b97f4a7c15ull + 211 + k };
        ok = try_fault(x, &f[k], &r, spoils, t) == spoils;
        picked++;
    }
    printf("word: seed %llu: %u faults with their twins\n",
        (unsigned long long)t->seed, picked);
    return (ok);
}

/*
** Each call with 1 word that its contract refuses is refused with the text
** of that word, and the world keeps its state. Its twin, the same call with
** that word as it was, works. The flag names 1 fault, or is unspoilt.
*/
bool rules_word(rules_try_t *t)
{
    static abi_world_t x[2];
    const word_fault_t *f;
    uint32_t n = word_faults(&f);
    bool ok = !abi_open(&x[0], false);

    x[1] = (abi_world_t){};
    if (!ok)
        snprintf(t->why, sizeof(t->why), "no world: %.300s", x[0].heard);
    ok = ok && try_all(x, f, n, t);
    n = word_faults_act(&f);
    ok = ok && try_all(x, f, n, t);
    if (ok && t->flag && !strcmp(t->flag, "unspoilt")) {
        snprintf(t->why, sizeof(t->why), "each fault is noticed as missing");
        ok = false;
    }
    abi_close(&x[0]);
    abi_close(&x[1]);
    return (ok);
}
