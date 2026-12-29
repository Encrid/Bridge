/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "rules_kept.h"

/*
** Between 2 takes of a world, a reload leaves out a type and the next reload
** declares another one, which gets its id. The entities get the new type with
** the same first bytes. A peer then has the same after an image, and after a
** delta of what changed later. The 2 types are each pair of 4: 16 bytes, 4
** bytes, a toggle, a tag. A read of an old mark with the new size ends past the
** old marks.
*/
constexpr uint32_t REUSED_FORMS = 4;
constexpr uint32_t REUSED_IDS = 4;
constexpr uint32_t REUSED_STEPS = 3;
constexpr uint32_t REUSED_FIRST = 16;
constexpr uint32_t REUSED_TICKS = 32;

static const char ME[] = "pb:one@0.1.0";
static const char *const NAMES[2] = { "pb:Old", "pb:New" };

/* The form REUSED_FORMS is no type. */
static bool load(plan_world_t w[2], uint32_t turn, uint32_t form, bool again)
{
    static const char *const FORMS[REUSED_FORMS] = {
        "t 1 1 16 4 %s { uint32_t a[4]; }",
        "t 1 1 4 4 %s { uint32_t a; }", "t 1 3 4 4 %s { uint32_t a; }",
        "t 4 1 0 1 %s " };
    static const char *const FILES[2] = { "planned", "planned-two" };
    plan_module_t m = { .identity = ME, .reload = again };
    plan_t p = {};
    bool ok = true;

    plan_add(&p, "t 1 1 4 4 pb:Kept { uint32_t v; }");
    if (form < REUSED_FORMS)
        plan_add(&p, FORMS[form], NAMES[turn]);
    plan_add(&p, "s update - - -");
    for (uint32_t i = 0; ok && i < 2; i++) {
        m.file = FILES[i];
        ok = !plan_load(&w[i], &p, &m);
    }
    return (ok);
}

/* All entities but the last get the type, so they are in a table of its own. */
static bool give(plan_world_t *w, const uint64_t *ids, uint32_t turn,
    bool tag)
{
    static const uint32_t value[4] = { 7, 7, 7, 7 };
    bridge_edit_t e[REUSED_IDS - 1];

    for (uint32_t i = 0; i < REUSED_IDS - 1; i++)
        e[i] = (bridge_edit_t){ BRIDGE_EDIT_ATTACH, plan_find_type(w->h.w,
            NAMES[turn]), ids[i], tag ? nullptr : value };
    return (!bridge_write(w->h.w, ME, e, REUSED_IDS - 1));
}

/*
** Each world has the values that the host wrote: 7 in all but the last entity,
** and after the change 8 in the second and the last, and none in the first.
*/
static bool judge(plan_world_t w[2], const uint64_t *ids, uint32_t step,
    uint32_t form, rules_try_t *t)
{
    static const uint32_t DUE[REUSED_STEPS][REUSED_IDS] = { { 7, 7, 7, 0 },
        { 7, 7, 7, 0 }, { 0, 8, 7, 8 } };
    static const uint32_t SIZES[REUSED_FORMS] = { 16, 4, 4, 0 };
    const char *name = NAMES[step != 0];

    for (uint32_t i = 0; i < 2 * REUSED_IDS; i++) {
        const uint32_t v = DUE[step][i / 2];
        const uint32_t want[4] = { v, v == 8 ? 9 : v, v == 8 ? 0 : v,
            v == 8 ? 0 : v };
        uint32_t got[4] = {};
        const int has = bridge_read_value(w[i % 2].h.w, ids[i / 2],
            plan_find_type(w[i % 2].h.w, name), (bridge_buffer_t){ got,
            sizeof(got) });

        if (has != (v != 0) || (v && memcmp(got, want, SIZES[form])))
            return (kept_fail(t, "world %u, entity %u: %d, value %u, not %u",
                i % 2, i / 2, has, got[0], v));
    }
    return (true);
}

/* Gives the id that the type has, or UINT32_MAX if a step failed. */
static uint32_t take(plan_world_t w[2], uint32_t turn, uint32_t form,
    const uint64_t *ids)
{
    const bool ok = load(w, turn, form, true) && give(&w[0], ids, turn,
        form == REUSED_FORMS - 1) && !bridge_run_phase(w[0].h.w, "update");

    return (ok ? plan_find_type(w[0].h.w, NAMES[turn]) : UINT32_MAX);
}

/* The last entity takes the place of the first, and another gets a value. */
static bool change(plan_world_t w[2], const uint64_t *ids, bool tag,
    rules_try_t *t)
{
    static const uint32_t value[4] = { 8, 9 };
    const uint32_t tick = bridge_read_tick(w[0].h.w);
    const uint32_t type = plan_find_type(w[0].h.w, NAMES[1]);
    const void *at = tag ? nullptr : value;
    const bridge_edit_t e[3] = { { BRIDGE_EDIT_DETACH, type, ids[0], nullptr },
        { BRIDGE_EDIT_ATTACH, type, ids[REUSED_IDS - 1], at },
        { BRIDGE_EDIT_ATTACH, type, ids[1], at } };

    return (!bridge_write(w[0].h.w, ME, e, 3)
        && kept_carry(&w[0], &w[1], tick, t));
}

static void set_range(host_t *h, void *ud)
{
    h->cfg.ranges = ud;
    h->cfg.range_count = 1;
}

/*
** The marks of a table hold the ids of its rows, and then the tick of each. An
** entity comes after the last row, and its id is the 2 ticks that the marks
** have there: the first is its index, and the second its generation. The delta
** tells of it. No call lets a host read the marks. So nothing here can count
** that the 2 ticks are there: only a delta that leaves the entity out shows it.
*/
static bool try_ticks(uint32_t draw, rules_try_t *t)
{
    static bridge_range_t range = { nullptr, REUSED_FIRST - 1,
        2 * REUSED_TICKS };
    plan_world_t w[2] = { { .wide = true, .set = set_range, .ud = &range },
        { .wide = true, .set = set_range, .ud = &range } };
    static const uint32_t value[1] = { 7 };
    uint32_t last = 0;
    bridge_edit_t e[REUSED_IDS + 1] = {};
    uint64_t ids[REUSED_IDS + 1] = {};
    bool ok = !plan_open(&w[0]) && !plan_open(&w[1]) && load(w, 0, 1, false)
        && !bridge_spawn(w[0].h.w, ME, ids, REUSED_IDS);

    for (uint32_t i = 0; i <= REUSED_IDS; i++)
        e[i] = (bridge_edit_t){ BRIDGE_EDIT_ATTACH, plan_find_type(w[0].h.w,
            NAMES[0]), ids[i], value };
    ok = ok && !bridge_write(w[0].h.w, ME, e, REUSED_IDS);
    while (ok && last < REUSED_FIRST + draw % REUSED_TICKS) {
        ok = !bridge_run_phase(w[0].h.w, "update");
        last = bridge_read_tick(w[0].h.w);
    }
    ok = ok && kept_carry(&w[0], &w[1], -1, t);
    e[REUSED_IDS].id = (uint64_t)(last - 1) << 32 | (last - 1);
    ok = ok && !bridge_spawn_at(w[0].h.w, &e[REUSED_IDS].id, 1)
        && !bridge_write(w[0].h.w, ME, &e[REUSED_IDS], 1)
        && kept_carry(&w[0], &w[1], last, t);
    plan_close(&w[1]);
    plan_close(&w[0]);
    return ((ok && !t->why[0]) || (!t->why[0] && kept_fail(t, "no entity has the id of 2 ticks: "
        "%s", plan_heard.error)));
}

bool rules_kept_reused(uint32_t draw, rules_try_t *t)
{
    const uint32_t was = draw % REUSED_FORMS;
    const uint32_t now = (was + 1 + draw / REUSED_FORMS % 3) % REUSED_FORMS;
    plan_world_t w[2] = { { .wide = true }, { .wide = true } };
    uint64_t ids[REUSED_IDS] = {};
    uint32_t slot;
    bool ok = !plan_open(&w[0]) && !plan_open(&w[1])
        && load(w, 0, REUSED_FORMS, false)
        && !bridge_spawn(w[0].h.w, ME, ids, REUSED_IDS);

    slot = ok ? take(w, 0, was, ids) : UINT32_MAX;
    ok = slot != UINT32_MAX && kept_carry(&w[0], &w[1], -1, t)
        && judge(w, ids, 0, was, t)
        && load(w, 0, REUSED_FORMS, true) && take(w, 1, now, ids) == slot
        && kept_carry(&w[0], &w[1], -1, t) && judge(w, ids, 1, now, t)
        && change(w, ids, now == REUSED_FORMS - 1, t)
        && judge(w, ids, 2, now, t);
    if (!ok && !t->why[0])
        (void)kept_fail(t, "no type takes the id of another: %s",
            plan_heard.error);
    plan_close(&w[1]);
    plan_close(&w[0]);
    return (ok && (draw % 6 || try_ticks(draw / 6, t)));
}
