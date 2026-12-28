/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "played.h"
#include "rules_kept.h"

/*
** The slices of 2 systems attach and detach types of the same entities, and
** some of them make no change. In 1 of 2 worlds the module was reloaded.
** The last change of a type counts, in the order
** of the systems and then of the slices, and [budget]
** tables has no room for some of the entities. Such an entity stays as it
** was, and 1 record counts each of its changes, whatever slice made it:
** docs/extern/bridge.h.md, *Running out*.
*/
constexpr uint32_t SLICED_TYPES = 5;
constexpr uint32_t SLICED_IDS = 7;
constexpr uint32_t SLICED_FRAMES = 2;
constexpr uint32_t SLICED_CALLS = 6;
constexpr uint32_t SLICED_MOST = 8;
constexpr uint32_t SLICED_WORLDS = 16;

static const char ME[] = "pa:one@0.1.0";
static const char OTHER[] = "pb:two@0.1.0";

typedef struct {
    plan_world_t w;
    uint32_t slices;
    uint32_t frames;
    uint32_t entities;
    uint32_t tables;
    bool reloaded;
    bool full;
    uint32_t last;
    uint64_t ids[SLICED_IDS];
    uint32_t types[SLICED_TYPES];
    uint32_t has[SLICED_IDS];
    uint32_t wants[SLICED_FRAMES][SLICED_IDS];
    uint32_t asked[SLICED_FRAMES][SLICED_IDS];
    uint32_t given[SLICED_FRAMES][SLICED_IDS];
} sliced_t;

static uint32_t left;

static void set_tables(host_t *h, void *ud)
{
    const sliced_t *s = ud;

    h->cfg.threads = 1;
    h->cfg.budget.tables = s->tables;
}

/* The calls of 1 slice of a system in 1 frame, or none. */
static void add_slice(sliced_t *s, plan_t *p, rules_rng_t *r,
    const uint32_t at[2])
{
    const uint32_t frame = at[1] / s->slices;
    char line[PLAN_LINE] = "";
    size_t used = 0;

    if (s->full ? !at[0] && rules_below(r, 2) : !rules_below(r, 3))
        return;
    for (uint32_t i = 0; i < (s->full ? 2 : SLICED_CALLS); i++) {
        const uint32_t cell = i ? at[0] * s->slices + at[1] : s->last;
        const uint32_t e = s->full ? cell % SLICED_IDS
            : rules_below(r, s->entities);
        const uint32_t type = s->full ? cell / SLICED_IDS
            : rules_below(r, SLICED_TYPES);
        const bool gives = s->full ? i : rules_below(r, 3) != 0;

        s->last = cell;
        used += (size_t)snprintf(line + used, sizeof(line) - used,
            "%s%u,%u,%u,0", i ? "," : "", (uint32_t)(gives ? PLAYED_ATTACH
            : PLAYED_DETACH), 1 + e, type);
        s->asked[frame][e]++;
        s->wants[frame][e] |= 1u << type;
        s->given[frame][e] &= ~(1u << type);
        s->given[frame][e] |= (uint32_t)gives << type;
    }
    plan_add(p, "c %u %u %s", at[0], at[1] + 1, line);
}

static bool open_world(sliced_t *s, rules_rng_t *r, rules_try_t *t)
{
    const plan_module_t other = { .identity = OTHER, .file = "planned-two" };
    plan_module_t me = { .identity = ME, .file = "planned",
        .failures = BRIDGE_NO_LIMIT, .split = (uint8_t)s->slices };
    char line[PLAN_LINE] = "i ";
    size_t used = 2;
    plan_t p = {};
    bool ok;

    s->w = (plan_world_t){ .wide = true, .set = set_tables, .ud = s };
    ok = !plan_open(&s->w) && !plan_load(&s->w, &p, &other)
        && !bridge_spawn(s->w.h.w, OTHER, s->ids, SLICED_IDS)
        && !bridge_run_phase(s->w.h.w, "update");
    for (uint32_t k = 0; k < SLICED_TYPES; k++)
        plan_add(&p, "t 1 %u 4 4 pa:T%u { uint32_t v; }", k < 4 ? 1 : 2, k);
    for (uint32_t k = 0; k < SLICED_IDS; k++)
        used += (size_t)snprintf(line + used, sizeof(line) - used, "%s%u,%u",
            k ? "," : "", (uint32_t)(s->ids[k] >> 32), (uint32_t)s->ids[k]);
    plan_add(&p, "%s", line);
    for (uint32_t i = 0; i < 2; i++)
        plan_add(&p, "a %u 0,1,2,3,4", (uint32_t)BRIDGE_RUN_SPLIT);
    for (uint32_t i = 0; i < 2 * s->frames * s->slices; i++) {
        const uint32_t frame = i / (2 * s->slices);
        const uint32_t n = i % (2 * s->slices);

        add_slice(s, &p, r, (uint32_t[]){ n / s->slices, frame * s->slices
            + n % s->slices });
    }
    ok = ok && !plan_load(&s->w, &p, &me);
    me.reload = true;
    if (ok && s->reloaded)
        ok = !plan_load(&s->w, &p, &me);
    for (uint32_t k = 0; ok && k < SLICED_TYPES; k++) {
        const char name[] = { 'p', 'a', ':', 'T', (char)('0' + k), 0 };

        s->types[k] = plan_find_type(s->w.h.w, name);
    }
    return (ok || kept_fail(t, "no world: %s", plan_heard.error));
}

/* The changes that the record of this frame says that no barrier applied. */
static uint32_t count_told(uint32_t *records)
{
    static const char KEY[] = "of the changes it asked: ";
    uint32_t sum = 0;

    for (uint32_t i = 0; i < plan_heard.count && i < PLAN_HEARD; i++) {
        const char *at = strstr(plan_heard.r[i].text, KEY);

        *records += at != nullptr;
        sum += at ? (uint32_t)strtoul(at + sizeof(KEY) - 1, nullptr, 10) : 0;
    }
    return (sum);
}

static bool judge(sliced_t *s, uint32_t frame, rules_try_t *t)
{
    uint32_t lost = 0;
    uint32_t records = 0;
    uint32_t told;

    for (uint32_t e = 0; e < SLICED_IDS; e++) {
        const uint32_t next = (s->has[e] & ~s->wants[frame][e])
            | s->given[frame][e];
        uint32_t is = 0;

        for (uint32_t k = 0; k < SLICED_TYPES; k++)
            is |= (uint32_t)(bridge_read_value(s->w.h.w, s->ids[e],
                s->types[k], (bridge_buffer_t){}) % 3 != 0) << k;
        if (is != next && is != s->has[e])
            return (kept_fail(t, "%u slices, frame %u: entity %u has the "
                "types %x, and they make %x of %x", s->slices, frame, e, is,
                next, s->has[e]));
        lost += is != next ? s->asked[frame][e] : 0;
        s->has[e] = is;
    }
    told = count_told(&records);
    left += lost != 0;
    return ((told == lost && records == (lost != 0)) || kept_fail(t, "%u slices, frame %u: %u changes "
        "are not applied, and %u records say %u", s->slices, frame, lost,
        records, told));
}

/*
** In a full world each slice of the second system makes calls, and 1 of 2
** slices of the first one. Each of them detaches what the one before it gave,
** and gives a type of its own. So the state is another one if 2 of them change
** their places.
*/
static bool try_world(sliced_t *s, bool full, rules_rng_t *r, rules_try_t *t)
{
    bool ok;

    *s = (sliced_t){ .slices = 2 + rules_below(r, SLICED_MOST - 1),
        .entities = 2 + rules_below(r, SLICED_IDS - 1),
        .tables = 1 + rules_below(r, 6), .reloaded = rules_below(r, 2),
        .full = full };
    if (full) {
        s->slices = SLICED_MOST;
        s->tables = 1u << (SLICED_TYPES - 1);
    }
    s->frames = s->slices > 5 ? 1 : SLICED_FRAMES;
    ok = open_world(s, r, t);
    for (uint32_t i = 0; ok && i < s->frames; i++) {
        plan_forget();
        ok = (!bridge_run_phase(s->w.h.w, "update") || kept_fail(t, "no "
            "phase: %s", plan_heard.error)) && judge(s, i, t);
    }
    plan_close(&s->w);
    return (ok);
}

bool rules_shares(rules_try_t *t)
{
    static sliced_t s;
    rules_rng_t r = { t->seed ^ 0x5be0cd19137e2179ull };
    bool ok = true;

    for (uint32_t i = 0; ok && i < SLICED_WORLDS; i++)
        ok = try_world(&s, i % 4 == 3, &r, t);
    rules_need("a change of a slice that is not applied", left);
    return (ok);
}
