/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "rules_plan.h"
#include "rules_spoiled.h"

constexpr uint32_t STEPS = 3;

static const char DRIFT[] = "drift:drift@0.1.0";

/*
** Loads 1500 entities with references, or with lists and a singleton. A
** second module writes its share in each phase.
*/
static bool load_drift(rules_world_t *s, uint64_t seed)
{
    bridge_artifact_t a;
    bridge_artifact_t b;

    host_state_guarded(&a, DRIFT, seed % 2 ? "drift-refs"
        : "drift-lists-bag");
    a.cfg.spawns = 1600;
    a.cfg.changes = 1 << 18;
    a.cfg.persistent = 1 << 16;
    host_state_guarded(&b, "beats:beats@0.1.0", "beats");
    b.cfg.persistent = 1024;
    return (!bridge_load(s->h.w, &a) && !bridge_load(s->h.w, &b));
}

/*
** Writes a type of 1 entity of the module, so that its part is short. The
** value of a Link is a reference to the last entity of the table.
*/
static void write_one(rules_world_t *s, const char *name, uint32_t row)
{
    uint64_t value[2] = {};
    const uint32_t type = plan_find_type(s->h.w, name);
    static bridge_table_row_t rows[REFUSED_TABLES];
    int n = bridge_list_tables(s->h.w, rows, REFUSED_TABLES);
    bridge_edit_t e = { BRIDGE_EDIT_ATTACH, type, 0, value };

    for (int i = 0; type != BRIDGE_NO_SLOT && i < n; i++)
        if (rows[i].rows > row && bridge_read_value(s->h.w, rows[i].ids[row],
            type, (bridge_buffer_t){}) >= 0) {
            e.id = rows[i].ids[row];
            if (!strcmp(name, "drift:Link"))
                value[0] = rows[i].ids[rows[i].rows - 1];
            (void)bridge_write(s->h.w, DRIFT, &e, 1);
            return;
        }
}

/*
** Gives each 1 and each 2 of 4 types to an entity, and destroys them all. So
** storage keeps empty tables, and more than 1 has as many types.
*/
static void leave_empty(rules_world_t *s)
{
    static const uint32_t TYPES[4] = { RULES_POS, RULES_MARK, RULES_LIT,
        RULES_ZONE };
    bridge_edit_t e[16];
    uint64_t ids[10];
    uint32_t n = 0;
    uint32_t k = 0;

    rules_find_types(s);
    if (bridge_spawn(s->h.w, REFUSED_ME, ids, 10))
        return;
    for (uint32_t i = 0; i < 4; i++)
        for (uint32_t j = i; j < 4; j++, k++) {
            e[n++] = (bridge_edit_t){ BRIDGE_EDIT_ATTACH, s->types[TYPES[i]],
                ids[k], nullptr };
            if (j > i)
                e[n++] = (bridge_edit_t){ BRIDGE_EDIT_ATTACH,
                    s->types[TYPES[j]], ids[k], nullptr };
        }
    (void)bridge_write(s->h.w, REFUSED_ME, e, n);
    for (k = 0; k < 10; k++)
        e[k] = (bridge_edit_t){ BRIDGE_EDIT_DESTROY, 0, ids[k], nullptr };
    (void)bridge_write(s->h.w, REFUSED_ME, e, 10);
}

/*
** The server does its valid work, then runs 1 phase of 2. A phase has 1
** barrier, so the changes of an observer wait in the queues of its image. A quiet step
** loads and allocates nothing, so each section of the delta comes in parts.
*/
static void advance(refused_t *x, uint32_t step, bool quiet)
{
    if (!quiet)
        refused_step(x, 6 * step + 1);
    write_one(&x->s, "drift:Link", step);
    write_one(&x->s, "drift:Spot", step);
    rules_frame(&x->s);
    leave_empty(&x->s);
    (void)bridge_run_phase(x->s.h.w, "update");
}

static bool fail(rules_try_t *t, const char *what, const spoil_t *p)
{
    char was[256];

    snprintf(was, sizeof(was), "%s", t->why);
    snprintf(t->why, sizeof(t->why), "%s, by %s of the %s in section %u at "
        "%u: %s", what, spoil_name(p), p->image ? "image" : "delta",
        p->section + 1, p->word, was);
    return (false);
}

/*
** A delta states the checksum of its end, so a spoiled one that applies gives
** that state. A spoiled image can state another world. That world is valid:
** it takes its own image, and it runs.
*/
static bool judge_applied(refused_t *x, const rules_bytes_t *b,
    const spoil_t *p, rules_try_t *t)
{
    bridge_world_t *w = x->s.h.w;
    const rules_bytes_t base = b[0];
    rules_bytes_t own = rules_take(w, -1);
    bool ok = own.len > 0 && (p->image || rules_same(b[2], own, t,
        "after it")) && !bridge_apply_image(w, own.at, (uint64_t)own.len);

    free(own.at);
    t->merged++;
    if (!ok)
        return (fail(t, "the world that took it is not valid", p));
    if (p->image)
        rules_frame(&x->s);
    if (bridge_apply_image(w, base.at, (uint64_t)base.len))
        return (fail(t, "the world that took it refuses the base", p));
    return (true);
}

static bool judge(refused_t *x, const spoil_t *p, const rules_bytes_t *b,
    rules_bytes_t bad, rules_try_t *t)
{
    bridge_world_t *w = x->s.h.w;
    rules_bytes_t now;
    int got;
    bool ok;

    refused_forget(x);
    got = bridge_apply_image(w, bad.at, (uint64_t)bad.len);
    if (got == 0)
        return (judge_applied(x, b, p, t));
    if (t->flag && !strcmp(t->flag, "tick"))
        rules_frame(&x->s);
    now = rules_take(w, -1);
    ok = got == 1 && rules_same(b[0], now, t, "after it");
    free(now.at);
    t->refused++;
    if (!ok)
        return (fail(t, "the refused bytes changed the world", p));
    return (x->heard[0] || fail(t, "it was refused with no text", p));
}

/* Applies each spoiled delta or image to a world that holds the base. */
static bool try_each(refused_t *x, const rules_bytes_t *b, rules_try_t *t)
{
    rules_rng_t r = { t->seed ^ 0xc2b2ae3d27d4eb4full };
    rules_bytes_t bad;
    rules_bytes_t guarded;
    spoil_t p;
    bool ok = !bridge_apply_image(x->s.h.w, b[0].at, (uint64_t)b[0].len);

    if (!ok)
        snprintf(t->why, sizeof(t->why), "the world refuses its own base: "
            "%.300s", rules_last_say());
    for (uint32_t i = 0; ok && i < SPOIL_TRIALS; i++) {
        p = spoil_pick(&r, t->seed * SPOIL_TRIALS + i);
        bad = spoil_make(b[p.image ? 2 : 1], &r, &p);
        guarded = rules_guard(bad.at, bad.len);
        free(bad.at);
        ok = guarded.at && judge(x, &p, b, guarded, t);
        rules_unguard(guarded);
    }
    return (ok);
}

/*
** A delta or an image comes from outside, so no byte of it is trusted:
** docs/extern/bridge.h.md, *bridge_apply_image*. A spoiled one is refused
** with a text and the world keeps its image, or it gives a valid world. After
** all of them, the good delta still gives the image of the server.
*/
bool rules_spoiled(rules_try_t *t)
{
    static refused_t x;
    bool quiet = t->seed % 4 != 2;
    rules_bytes_t b[4] = {};
    bool ok = refused_open(&x, t->seed, REFUSED_WIDE) && load_drift(&x.s, t->seed);

    if (!ok)
        snprintf(t->why, sizeof(t->why), "no world: %.300s",
            rules_last_say());
    for (uint32_t i = 0; ok && i < STEPS; i++)
        advance(&x, i, false);
    if (quiet)
        (void)bridge_unload(x.s.h.w, "sliced:sliced@0.1.0");
    b[0] = rules_take(x.s.h.w, -1);
    x.s.since = (uint32_t)bridge_read_tick(x.s.h.w);
    for (uint32_t i = 0; ok && i < STEPS; i++)
        advance(&x, STEPS + i, quiet);
    b[1] = rules_take(x.s.h.w, x.s.since);
    b[2] = rules_take(x.s.h.w, -1);
    ok = ok && try_each(&x, b, t) && rules_join(&x.s, b[1], t);
    b[3] = rules_take(x.s.h.w, -1);
    ok = ok && rules_same(b[2], b[3], t, "after the good delta");
    refused_close(&x);
    for (uint32_t i = 0; i < 4; i++)
        free(b[i].at);
    return (ok);
}
