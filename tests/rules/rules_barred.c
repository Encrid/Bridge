/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "rules_kept.h"

/*
** Each slice of a split system asks to destroy each entity of a type that its
** module may only read. The barrier leaves them, and its record counts the
** calls of all the slices of that frame: docs/extern/bridge_abi.h.md,
** *Messages*. No slice has a record of its own, in this frame or a later one.
** In a second world, the module has a grant of the type, and none is left.
*/
constexpr uint32_t BARRED_FRAMES = 3;
constexpr uint32_t BARRED_MOST = 6;

static const char ME[] = "pa:one@0.1.0";
static const char OTHER[] = "pb:two@0.1.0";
static const char *const READS[1] = { "pb:Seen" };

typedef struct {
    plan_world_t w;
    uint32_t slices;
    uint32_t rows;
    bool may;
    uint64_t ids[BARRED_MOST];
} barred_t;

static bool load(barred_t *s)
{
    const plan_module_t other = { .identity = OTHER, .file = "planned-two" };
    const plan_module_t me = { .identity = ME, .file = "planned",
        .reads = READS, .read_count = 1, .grants = READS,
        .grant_count = s->may, .split = (uint8_t)s->slices,
        .failures = BRIDGE_NO_LIMIT };
    plan_t p[2] = {};

    plan_add(&p[0], "t %u %u 4 4 pb:Seen { uint32_t v; }", BRIDGE_STRUCT,
        BRIDGE_TABLE);
    plan_add(&p[1], "f pb:Seen 4");
    plan_add(&p[1], "n %u", 2 + s->may);
    plan_add(&p[1], "k update %u 0.1.1 - -", BRIDGE_RUN_SPLIT);
    return (!plan_load(&s->w, &p[0], &other) && !plan_load(&s->w, &p[1],
        &me));
}

/* Gives the type to rows entities in all, of which each one lives on. */
static bool add_rows(barred_t *s, uint32_t rows)
{
    static const uint32_t zero;
    bridge_edit_t e = { .kind = BRIDGE_EDIT_ATTACH, .value = &zero,
        .type = plan_find_type(s->w.h.w, READS[0]) };
    bool ok = true;

    while (ok && s->rows < rows) {
        ok = !bridge_spawn(s->w.h.w, OTHER, &e.id, 1)
            && !bridge_write(s->w.h.w, OTHER, &e, 1);
        s->ids[s->rows++] = e.id;
    }
    for (uint32_t i = 0; ok && i < s->rows; i++)
        ok = bridge_read_value(s->w.h.w, s->ids[i], e.type,
            (bridge_buffer_t){}) == 1;
    return (ok);
}

/* The frame has 1 record of the module, with the calls of each slice. */
static bool says_all(const barred_t *s)
{
    char want[PLAN_LINE];
    uint32_t warned = 0;

    snprintf(want, sizeof(want), "module '%s' asked to destroy entities that "
        "carry nothing it may write. Left as they were: %u", ME,
        s->rows * s->slices);
    for (uint32_t i = 0; i < plan_heard.count && i < PLAN_HEARD; i++)
        warned += plan_heard.r[i].level <= BRIDGE_WARN;
    return (warned == 1 && plan_count_said(want, ME) == 1);
}

/* The list of the systems tells the slices of the system that has some. */
static bool lists_slices(const barred_t *s)
{
    bridge_system_row_t rows[2] = {};
    const int n = bridge_list_systems(s->w.h.w, rows, 2);

    return (n == 1 && rows[0].slices == s->slices);
}

/* Each slice may destroy its part of what its module may write. */
static bool destroy_all(uint32_t slices, rules_try_t *t)
{
    static barred_t s;
    uint32_t left = 0;
    uint32_t type = 0;
    bool ok;

    s = (barred_t){ .w = { .gap = BRIDGE_NONE }, .slices = slices,
        .may = true };
    ok = !plan_open(&s.w) && load(&s) && add_rows(&s, BARRED_MOST);
    if (ok)
        type = plan_find_type(s.w.h.w, READS[0]);
    ok = ok && !bridge_run_phase(s.w.h.w, "update");
    for (uint32_t i = 0; ok && i < s.rows; i++)
        left += bridge_read_value(s.w.h.w, s.ids[i], type,
            (bridge_buffer_t){}) != BRIDGE_READ_DEAD;
    plan_close(&s.w);
    return ((ok && !left) || kept_fail(t, "%u entities are left after the "
        "destroys of %u slices: %s", left, slices, plan_heard.error));
}

bool rules_barred(rules_try_t *t)
{
    static barred_t s;
    rules_rng_t r = { t->seed * 0x9e3779b97f4a7c15ull + 79 };
    bool ok;

    s = (barred_t){ .w = { .gap = BRIDGE_NONE },
        .slices = 2 + rules_below(&r, 3) };
    ok = !plan_open(&s.w) && load(&s);
    for (uint32_t f = 0; ok && f < BARRED_FRAMES; f++) {
        ok = add_rows(&s, 1 + rules_below(&r, BARRED_MOST));
        plan_forget();
        ok = ok && !bridge_run_phase(s.w.h.w, "update");
        if (ok && !says_all(&s)) {
            plan_close(&s.w);
            return (kept_fail(t, "frame %u: %u destroys of %u slices, and %u "
                "records say '%s'", f, s.rows, s.slices, plan_heard.count,
                plan_heard.error));
        }
    }
    ok = (ok && lists_slices(&s) && add_rows(&s, 0)) || kept_fail(t, "no "
        "world, or an entity is gone, or the list lacks slices: %s",
        plan_heard.error);
    plan_close(&s.w);
    return (ok && destroy_all(s.slices, t));
}
