/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdlib.h>

#include "rules_kept_doom.h"

constexpr uint32_t DOOM_SECTION = 6;

static const enum bridge_storage KEPTS[3] = { BRIDGE_TABLE,
    BRIDGE_SPARSE_SET, BRIDGE_DIRECT_INDEXED };

static void lay_table(host_t *h, [[maybe_unused]] void *ud)
{
    h->cfg.budget.tables = 1;
    h->cfg.budget.sparse_sets = BRIDGE_NONE;
}

static bool open_one(plan_world_t *w, const uint32_t *kept, rules_try_t *t)
{
    static const char DESC[] = "{ bridge_ref_clear_t a; "
        "bridge_ref_cascade_t b; }";
    const plan_module_t m = { .identity = doom_module, .file = "planned",
        .spawns = DOOM_ENTITIES, .failures = 99 };
    plan_t p = {};

    plan_add(&p, "t 1 %u 16 8 pa:T0 %s", kept[0], DESC);
    plan_add(&p, "t 9 %u 16 8 pa:T1 %s", kept[1], DESC);
    plan_add(&p, "o %u 0.1.1 - - -", (uint32_t)BRIDGE_ON_LEAVE);
    w->wide = true;
    return ((!plan_open(w) && !plan_load(w, &p, &m))
        || kept_fail(t, "no world: %s", plan_heard.error));
}

/* Opens a world and its peer, with random storage layouts of both types. */
bool doom_open(doom_t *s, rules_rng_t *r, rules_try_t *t)
{
    const uint32_t kept[2] = { KEPTS[s->lacks ? 0 : rules_below(r, 3)],
        KEPTS[s->lacks ? 0 : rules_below(r, 3)] };

    s->w.set = s->lacks ? lay_table : nullptr;
    s->peer.set = s->w.set;
    if (!open_one(&s->peer, kept, t) || !open_one(&s->w, kept, t))
        return (false);
    if (bridge_spawn(s->w.h.w, doom_module, s->ids, DOOM_ENTITIES))
        return (kept_fail(t, "no entities: %s", plan_heard.error));
    s->types[0] = plan_find_type(s->w.h.w, "pa:T0");
    s->types[1] = plan_find_type(s->w.h.w, "pa:T1");
    return (true);
}

/* The entries of an image: their count, then 32 bytes for each, from 1. */
static uint32_t *find_entries(rules_bytes_t b)
{
    uint64_t at = 0;

    (void)rules_section(b, DOOM_SECTION, &at);
    return ((uint32_t *)(void *)(b.at + at + 16));
}

/*
** Gives the entry of a holder of 1 type the id of the other type. The ids of
** both types are in the entries.
*/
static bool spoil(const doom_t *s, rules_bytes_t b)
{
    uint32_t *refs = find_entries(b);
    uint32_t *p;
    uint32_t low = UINT32_MAX;
    uint32_t high = 0;
    bool done = false;

    for (uint32_t e = 1; e < refs[0]; e++) {
        p = refs + 4 + 8ull * (e - 1);
        if (p[3] == UINT32_MAX)
            continue;
        low = p[3] < low ? p[3] : low;
        high = p[3] > high ? p[3] : high;
    }
    for (uint32_t i = 0; low < high && i < DOOM_ENTITIES; i++)
        for (uint32_t e = 1; e < refs[0]; e++) {
            p = refs + 4 + 8ull * (e - 1);
            if (p[3] == UINT32_MAX || p[2] != (uint32_t)s->ids[i]
                || s->has[i][0] == s->has[i][1])
                continue;
            p[3] = low + high - p[3];
            done = true;
        }
    return (done);
}

/*
** A peer takes an image with entries of a type that their holder does not
** have. The barrier still ends, and the peer takes the good image again.
*/
bool doom_spoil(doom_t *s, const bridge_edit_t *edits, uint32_t count,
    rules_try_t *t)
{
    rules_bytes_t b = rules_take(s->w.h.w, -1);
    const bool spoilt = b.len > 0 && spoil(s, b);

    if (spoilt && !bridge_apply_image(s->peer.h.w, b.at, (uint64_t)b.len))
        s->spoilt += bridge_write(s->peer.h.w, doom_module, edits, count)
            != 1;
    free(b.at);
    return (!spoilt || kept_carry(&s->w, &s->peer, -1, t));
}
