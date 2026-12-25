/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "rules_refused.h"

typedef uint32_t (*refused_table_fn_t)(const refused_trial_t **trials);

static const refused_table_fn_t TABLES[] = { refused_host_trials,
    refused_write_trials, refused_load_trials, refused_module_trials };

constexpr uint32_t REFUSED_MOST = 256;

typedef struct {
    const refused_trial_t *k[REFUSED_MOST];
    uint32_t count;
    rules_bytes_t image[REFUSED_MOST + REFUSED_LAST];
    rules_bytes_t side[REFUSED_MOST + REFUSED_LAST];
} refused_plan_t;

/* Takes each trial, or the one that the flag names. */
static bool take_trials(refused_plan_t *p, rules_try_t *t)
{
    const refused_trial_t *k;
    uint32_t n;

    *p = (refused_plan_t){};
    for (uint32_t i = 0; i < sizeof(TABLES) / sizeof(*TABLES); i++) {
        n = TABLES[i](&k);
        for (uint32_t j = 0; j < n && p->count < REFUSED_MOST; j++)
            if (!t->flag || !strcmp(t->flag, k[j].name))
                p->k[p->count++] = &k[j];
    }
    if (!p->count)
        snprintf(t->why, sizeof(t->why), "no trial '%s'", t->flag);
    return (p->count > 0);
}

static void fail(rules_try_t *t, const refused_trial_t *k, const char *what,
    const char *heard)
{
    char why[sizeof(t->why)];

    memcpy(why, t->why, sizeof(why));
    snprintf(t->why, sizeof(t->why), "%s: %s%s: %.300s", k->name, what, why,
        heard);
    for (char *c = t->why; *c; c++)
        if (*c == '\n')
            *c = '|';
}

/* Prints the text of the refusal, which the case matches with the docs. */
static void say_trial(const refused_t *x, rules_try_t *t)
{
    const char *at = strstr(x->heard, x->k->says);
    const char *end = at;

    while (at > x->heard && at[-1] != '\n')
        at--;
    while (end && *end && *end != '\n')
        end++;
    if (t->seed == t->first)
        printf("refused: %s of %s: %.*s\n", x->k->name, x->k->call,
            (int)(end - at), at);
}

/*
** A reload that is refused can take ids and bytes of an arena until the next
** frame. Its tables and their rows are the same at once.
*/
static bool same_tables(rules_bytes_t was, rules_bytes_t now, rules_try_t *t)
{
    uint64_t at[2];
    uint64_t len[2];

    for (uint32_t id = 3; id < 5; id++) {
        len[0] = rules_section(was, id, &at[0]);
        len[1] = rules_section(now, id, &at[1]);
        if (at[0] && at[1] && len[0] == len[1]
            && !memcmp(was.at + at[0], now.at + at[1],
            (size_t)len[0] + 16))
            continue;
        snprintf(t->why, sizeof(t->why), "right after: section %u of the "
            "images differs", id + 1);
        return (false);
    }
    return (true);
}

/* Makes the refused call, and claims its text and that nothing changed. */
static bool refuse(refused_t *x, rules_try_t *t)
{
    rules_bytes_t was = rules_take(x->s.h.w, -1);
    rules_bytes_t now;
    uint64_t sum[2] = { 1, 2 };
    bool refused;

    (void)bridge_checksum(x->s.h.w, &sum[0]);
    refused = x->k->run(x);
    (void)bridge_checksum(x->s.h.w, &sum[1]);
    now = rules_take(x->s.h.w, -1);
    if (!refused || !strstr(x->heard, x->k->says))
        fail(t, x->k, refused ? "it was refused with another text"
            : "it was not refused", x->heard);
    else if (x->k->kind == REFUSED_NOW && (!rules_same(was, now, t,
        "right after") || sum[0] != sum[1]))
        fail(t, x->k, "the refused call changed the world, ", x->heard);
    else if (x->k->kind == REFUSED_FRAME && !same_tables(was, now, t))
        fail(t, x->k, "the refused call changed the tables, ", x->heard);
    else
        say_trial(x, t);
    free(was.at);
    free(now.at);
    return (!t->why[0]);
}

/*
** Claims that the holder wrote its rows in each pass, and that the world
** takes its own image right after the holder went, as no table holds a type that is gone.
*/
static bool takes_own(refused_t *x, uint32_t steps, rules_try_t *t)
{
    rules_bytes_t b;
    int got;

    refused_pass(x);
    b = rules_take(x->s.h.w, -1);
    got = bridge_apply_image(x->s.h.w, b.at, (uint64_t)b.len);
    free(b.at);
    if (x->held != 2 * ((steps + 5) / 6 + 1))
        snprintf(t->why, sizeof(t->why), "the holder did %u of its steps: "
            "%s", x->held, x->unheld);
    else if (got)
        snprintf(t->why, sizeof(t->why), "the world refuses its own image: "
            "%.300s", rules_last_say());
    return (!t->why[0]);
}

/*
** The systems run right after the refused call, before a write. With validate,
** none of them wrote a column that it did not declare.
*/
static bool runs_on(refused_t *x, rules_try_t *t)
{
    refused_forget(x);
    rules_frame(&x->s);
    if (strstr(x->heard, "that it did not declare to write"))
        snprintf(t->why, sizeof(t->why), "the frame after %s: %.300s",
            x->k ? x->k->name : "a step", x->heard);
    return (!t->why[0]);
}

/* Runs each step and each trial, and keeps the image after each of them. */
static bool run_world(refused_plan_t *p, bool refuses, rules_try_t *t)
{
    static refused_t x;
    rules_rng_t r = { t->seed * 0x9e3779b97f4a7c15ull };
    bool ok = refused_open(&x, t->seed, rules_below(&r, 4) == 2
        ? REFUSED_BARE : REFUSED_PLAIN);

    if (!ok)
        snprintf(t->why, sizeof(t->why), "no world: %.300s",
            rules_last_say());
    x.refuse = refuses;
    for (uint32_t i = 0; ok && i < p->count + REFUSED_LAST; i++) {
        refused_step(&x, i);
        if (x.left) {
            snprintf(t->why, sizeof(t->why), "%u rows are left of the types "
                "that the holder let go", x.left);
            ok = false;
            break;
        }
        x.k = i < p->count ? p->k[i] : nullptr;
        refused_before(&x);
        if (x.k && refuses)
            ok = refuse(&x, t);
        else if (x.k && x.k->kind == REFUSED_BOTH)
            (void)x.k->run(&x);
        ok = ok && runs_on(&x, t);
        refused_after(&x);
        rules_frame(&x.s);
        p->image[i] = rules_take(x.s.h.w, -1);
        p->side[i] = x.side;
        x.side = (rules_bytes_t){};
    }
    ok = ok && takes_own(&x, p->count + REFUSED_LAST, t);
    refused_close(&x);
    return (ok);
}

static void drop(refused_plan_t *p)
{
    for (uint32_t i = 0; i < REFUSED_MOST + REFUSED_LAST; i++) {
        free(p->image[i].at);
        free(p->side[i].at);
    }
}

/* Claims that a world and its twin are the same after each step. */
static bool same_twin(const refused_plan_t *p, rules_try_t *t)
{
    const refused_trial_t *k;
    char at[48];
    bool ok = true;

    for (uint32_t i = 0; ok && i < p[0].count + REFUSED_LAST; i++) {
        k = p[0].k[i < p[0].count ? i : p[0].count - 1];
        snprintf(at, sizeof(at), "of its twin at step %u", i);
        ok = rules_same(p[1].image[i], p[0].image[i], t, at)
            && (!p[0].side[i].at
            || rules_same(p[1].side[i], p[0].side[i], t, "of a new world"));
        if (!ok)
            fail(t, k, "the last refused call left a difference, ", "");
    }
    return (ok);
}

/*
** A refused call changes nothing: docs/extern/bridge.h.md, *Writing the
** world*, *bridge_load*, *bridge_reload* and *bridge_set_order*. A world
** makes 1 refused call after the other, with valid work between them. A
** twin does the valid work alone, and both have the same image after each
** step, so state outside the image shows too. The flag names 1 trial.
*/
bool rules_refused(rules_try_t *t)
{
    static refused_plan_t p[2];
    bool ok = take_trials(&p[0], t) && take_trials(&p[1], t);

    ok = ok && run_world(&p[0], true, t) && run_world(&p[1], false, t)
        && same_twin(p, t);
    printf("refused: seed %llu: %u trials\n", (unsigned long long)t->seed,
        ok ? p[0].count : 0);
    drop(&p[0]);
    drop(&p[1]);
    return (ok);
}
