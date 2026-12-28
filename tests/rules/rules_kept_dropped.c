/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdlib.h>
#include <string.h>

#include "rules_kept.h"

/*
** A write gives entities more sets of types than [budget] tables has room
** for, so it leaves some of the entities. Another world gets the same write
** without the edits of those. The images are the same, so an entity that a
** barrier leaves takes no room: docs/extern/bridge.h.md, *Running out*.
*/
constexpr uint32_t DROPPED_TYPES = 6;
constexpr uint32_t DROPPED_TABLES = 4;
constexpr uint32_t DROPPED_IDS = 24;
constexpr uint32_t DROPPED_FAILURES = 8;

static const char ME[] = "pa:one@0.1.0";

typedef struct {
    plan_world_t w[2];
    uint32_t tables;
    uint64_t ids[DROPPED_IDS];
    uint32_t wants[DROPPED_IDS];
    uint32_t types[DROPPED_TYPES];
} dropped_t;

static void set_tables(host_t *h, void *ud)
{
    const dropped_t *s = ud;

    h->cfg.budget.tables = s->tables;
}

static bool open_worlds(dropped_t *s, rules_try_t *t)
{
    bool ok = true;

    for (uint32_t i = 0; ok && i < 2; i++) {
        const plan_module_t m = { .identity = ME, .file = i ? "planned-two"
            : "planned" };
        plan_t p = {};

        s->w[i] = (plan_world_t){ .wide = true, .set = set_tables,
            .ud = s };
        for (uint32_t k = 0; k < DROPPED_TYPES; k++)
            plan_add(&p, "t 1 %u 4 4 pa:T%u { uint32_t v; }",
                k < DROPPED_TABLES ? 1 : 2, k);
        ok = !plan_open(&s->w[i]) && !plan_load(&s->w[i], &p, &m)
            && !bridge_spawn(s->w[i].h.w, ME, s->ids, DROPPED_IDS);
    }
    for (uint32_t k = 0; ok && k < DROPPED_TYPES; k++) {
        const char name[] = { 'p', 'a', ':', 'T', (char)('0' + k), 0 };

        s->types[k] = plan_find_type(s->w[0].h.w, name);
    }
    return (ok || kept_fail(t, "no world: %s", plan_heard.error));
}

/* The write of a world, in 1 barrier. The second one leaves those with none. */
static bool write_all(dropped_t *s, uint32_t i, uint32_t *left)
{
    bridge_edit_t e[DROPPED_IDS * DROPPED_TYPES];
    bridge_world_t *w = s->w[i].h.w;
    uint32_t n = 0;

    for (uint32_t k = 0; k < DROPPED_IDS * DROPPED_TYPES; k++)
        if (s->wants[k / DROPPED_TYPES] >> k % DROPPED_TYPES & 1)
            e[n++] = (bridge_edit_t){ BRIDGE_EDIT_ATTACH,
                s->types[k % DROPPED_TYPES], s->ids[k / DROPPED_TYPES], &s->
                wants[k / DROPPED_TYPES] };
    if (n && bridge_write(w, ME, e, n))
        return (false);
    for (uint32_t k = 0; k < DROPPED_IDS; k++) {
        uint32_t has = 0;

        for (uint32_t f = 0; f < DROPPED_TYPES; f++)
            has += bridge_read_value(w, s->ids[k], s->types[f],
                (bridge_buffer_t){}) % 3 != 0;
        *left += s->wants[k] && !has;
        s->wants[k] = has ? s->wants[k] : 0;
    }
    return (true);
}

/* The image without the failures of the module: a change left is one. */
static rules_bytes_t take(const dropped_t *s, uint32_t i)
{
    rules_bytes_t b = rules_take(s->w[i].h.w, -1);
    uint64_t at = 0;

    if (rules_section(b, DROPPED_FAILURES, &at) >= 24)
        memset(b.at + at + 32, 0, 8);
    return (b);
}

bool rules_dropped(rules_try_t *t)
{
    static dropped_t s;
    static uint32_t dropped;
    static uint32_t kept[2];
    rules_rng_t r = { t->seed ^ 0x1f83d9abfb41bd6bull };
    rules_bytes_t b[2] = {};
    uint32_t left[2] = {};
    bool ok;

    plan_room.leaves = true;
    s = (dropped_t){ .tables = 1 + rules_below(&r, 6) };
    for (uint32_t k = 0; k < DROPPED_IDS; k++)
        s.wants[k] = rules_below(&r, 1u << DROPPED_TYPES);
    ok = open_worlds(&s, t);
    for (uint32_t i = 0; ok && i < 2; i++) {
        ok = write_all(&s, i, &left[i]) || kept_fail(t, "no write: %s",
            plan_heard.error);
        b[i] = take(&s, i);
    }
    ok = ok && (!left[1] || kept_fail(t, "%u entities find no room with "
        "%u fewer", left[1], left[0]))
        && rules_same(b[0], b[1], t, "a world with no edit that is left");
    for (uint32_t i = 0; i < 2; i++) {
        free(b[i].at);
        plan_close(&s.w[i]);
    }
    dropped += left[0];
    for (uint32_t i = 0; ok && i < 16; i++)
        ok = rules_kept_deleted(i, &r, kept, t);
    rules_need("an entity that is left for want of a table", dropped);
    rules_need("a carrier that an unload leaves for want of a table", kept[0]);
    rules_need("such a carrier whose name goes before its strip", kept[1]);
    return (ok);
}
