/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "played.h"
#include "rules_kept.h"

/*
** Each slice of a split system asks to destroy each entity of a type that its
** module may only read, and to change an id that no spawn handed out. The
** barrier leaves them, and its 2 records count the calls of all the slices of
** that frame: docs/extern/bridge_abi.h.md, *Messages*. No slice has a record of
** its own, in this frame or a later one.
** In a second world, the module has a grant of the type, and none is left.
** In a third world, each slice has an answer of its own. In a fourth one, the
** changes of the slices take 1 from the failures of their module:
** docs/extern/bridge.h.md, *Failures*. In a fifth one, [budget] tables has no
** room for what the slices ask of 1 entity: docs/extern/bridge.h.md, *Running
** out*. There, the slices until a drawn one change 1 component in 1 frame, also
** after a reload. The last change stays, which can take the component.
*/
constexpr uint32_t BARRED_FRAMES = 3;
constexpr uint32_t BARRED_MOST = 6;
constexpr uint32_t BARRED_TURNS = 16;
constexpr uint32_t BARRED_TYPES = 4;

static const char ME[] = "pa:one@0.1.0";
static const char OTHER[] = "pb:two@0.1.0";
static const char *const READS[1] = { "pb:Seen" };

typedef struct {
    plan_world_t w;
    uint32_t slices;
    uint32_t rows;
    bool may;
    enum bridge_storage seen;
    uint64_t ids[BARRED_MOST];
} barred_t;

/* The last slice that changes a component, and whether it takes it. */
typedef struct {
    uint32_t slice;
    bool takes;
} barred_last_t;

static bool load(barred_t *s)
{
    const plan_module_t other = { .identity = OTHER, .file = "planned-two" };
    const plan_module_t me = { .identity = ME, .file = "planned",
        .reads = READS, .read_count = 1, .grants = READS,
        .grant_count = s->may, .split = (uint8_t)s->slices,
        .failures = BRIDGE_NO_LIMIT };
    plan_t p[2] = {};

    plan_add(&p[0], "t %u %u 4 4 pb:Seen { uint32_t v; }", BRIDGE_STRUCT,
        s->seen);
    plan_add(&p[1], "f pb:Seen 4");
    plan_add(&p[1], "n %u", 2 + s->may);
    plan_add(&p[1], "t 1 %u 4 4 pa:Own { uint32_t v; }", BRIDGE_TABLE);
    plan_add(&p[1], "k update %u 0.1.1 - 1", BRIDGE_RUN_SPLIT);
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

/* The frame has 2 records of the module, with the calls of each slice. */
static bool says_all(const barred_t *s)
{
    char want[PLAN_LINE];
    char held[PLAN_LINE];
    uint32_t warned = 0;

    snprintf(want, sizeof(want), "module '%s' asked to destroy entities that "
        "carry nothing it may write. Left as they were: %u", ME,
        s->rows * s->slices);
    snprintf(held, sizeof(held), "module '%s' asked to attach or detach a "
        "component of an id that spawn never handed it. Left undone: %u", ME,
        s->slices);
    for (uint32_t i = 0; i < plan_heard.count && i < PLAN_HEARD; i++)
        warned += plan_heard.r[i].level <= BRIDGE_WARN;
    return (warned == 2 && plan_count_said(want, ME) == 1
        && plan_count_said(held, ME) == 1);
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
        .seen = BRIDGE_TABLE, .may = true };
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

/*
** Each slice of sa destroys each row, and asks for an id that no spawn gave.
** Each slice of sb destroys its part of the rows. The module before it asks for
** such an id in the same phase.
*/
static bool load_settled(barred_t *s, uint32_t most)
{
    const plan_module_t other = { .identity = OTHER, .file = "planned-two",
        .failures = BRIDGE_NO_LIMIT };
    const plan_module_t me = { .identity = ME, .file = "planned",
        .reads = READS, .read_count = 1, .grants = READS, .grant_count = 1,
        .split = (uint8_t)s->slices, .failures = most };
    plan_t p[2] = {};

    plan_add(&p[0], "t %u %u 4 4 pb:Seen { uint32_t v; }", BRIDGE_STRUCT,
        BRIDGE_TABLE);
    plan_add(&p[0], "t 1 %u 4 4 pb:Bare { uint32_t v; }", BRIDGE_TABLE);
    plan_add(&p[0], "n 2");
    plan_add(&p[0], "k update %u 1.1.1 - 1", BRIDGE_RUN_SPLIT);
    plan_add(&p[1], "f pb:Seen 4");
    plan_add(&p[1], "t 1 %u 4 4 pa:Own { uint32_t v; }", BRIDGE_TABLE);
    plan_add(&p[1], "n 2");
    plan_add(&p[1], "k update %u 0.1.1 - 1", BRIDGE_RUN_SPLIT);
    plan_add(&p[1], "n 3");
    plan_add(&p[1], "k present %u 0.1.1 - 1", BRIDGE_RUN_SPLIT);
    return (!plan_load(&s->w, &p[0], &other) && !plan_load(&s->w, &p[1],
        &me));
}

/* The records of a barrier are in the order of the loads. */
static bool is_ordered(void)
{
    uint32_t first = 0;

    while (first < plan_heard.count && first < PLAN_HEARD
        && !strstr(plan_heard.r[first].text, "never handed"))
        first++;
    return (first + 1 < plan_heard.count && first < PLAN_HEARD
        && !strncmp(plan_heard.r[first].identity, OTHER, strlen(OTHER)));
}

/* The records of 1 phase, after which the module has failed count times. */
static bool judge_settled(const barred_t *s, bool fails, uint32_t count,
    uint32_t most, rules_try_t *t)
{
    char lost[PLAN_LINE];
    char stops[PLAN_LINE];
    const bool some = fails && s->rows;

    snprintf(lost, sizeof(lost), "module '%s' changes nothing with %u of its "
        "edits: their entity is dead, or a husk that they cannot change", ME,
        s->rows * (s->slices - 1));
    snprintf(stops, sizeof(stops), "module '%s' is stopped: it reached its "
        "max_system_failures of %u", ME, most);
    return ((plan_count_text("changes nothing with") == some
        && plan_count_said(lost, ME) == some
        && plan_count_text("is stopped") == (count >= most)
        && plan_count_text(stops) == (count >= most)
        && (!fails || is_ordered()))
        || kept_fail(t, "%u slices %s %u rows, and the module failed %u of %u "
            "times: %u records, the first says '%s'", s->slices, fails
            ? "each destroy" : "destroy their part of", s->rows, count, most,
            plan_heard.count, plan_heard.error));
}

/*
** The first 6 turns: a change, a failure, a change of 1 row that no first slice
** makes, a failure, a run with no row, a failure. So a change of a slice counts,
** and stays no change of a later barrier. With no row, the host takes an id of
** the module: the barrier has work of the module then, and no change.
*/
static bool settle_all(uint32_t slices, rules_rng_t *r, rules_try_t *t)
{
    static barred_t s;
    static const uint8_t FIRST[6] = { 2, 3, 1, 3, 0, 3 };
    const uint32_t most = 2 + rules_below(r, 2);
    uint32_t count = 0;
    uint64_t id;
    bool fails;
    bool ok;

    s = (barred_t){ .w = { .gap = BRIDGE_NONE }, .slices = slices };
    ok = !plan_open(&s.w) && load_settled(&s, most);
    for (uint32_t i = 0; ok && i < BARRED_TURNS && count < most; i++) {
        ok = add_rows(&s, i < 6 && FIRST[i] < 3 ? FIRST[i]
            : rules_below(r, 3));
        fails = i < 6 ? i % 2 : rules_below(r, 5) < 2;
        count = fails ? count + 1 : count - (count && s.rows);
        ok = ok && (s.rows || !bridge_spawn(s.w.h.w, ME, &id, 1));
        plan_forget();
        (void)bridge_run_phase(s.w.h.w, fails ? "update" : "present");
        ok = ok && judge_settled(&s, fails, count, most, t);
        s.rows = 0;
    }
    plan_close(&s.w);
    return (ok || kept_fail(t, "no world: %s", plan_heard.error));
}

static void set_table(host_t *h, [[maybe_unused]] void *ud)
{
    h->cfg.threads = 1;
    h->cfg.budget.tables = 1;
}

/*
** Each slice gives its own type to the first entity, so the only table has all
** of them. Then each one gives all but the first type to the second entity. In
** the third run, each slice until a last one gives a type that needs no table to
** the first entity with its own value, or takes it. The slices after that do
** nothing.
*/
static void add_attaches(plan_t *p, uint32_t slices, const uint64_t *ids,
    const barred_last_t *last, rules_rng_t *r)
{
    for (uint32_t k = 0; k < BARRED_TYPES; k++)
        plan_add(p, "t 129 %u 4 4 pa:T%u { uint32_t a; }", BRIDGE_TABLE, k);
    plan_add(p, "t 129 %u 4 4 pa:Last { uint32_t a; }", BRIDGE_SPARSE_SET);
    plan_add(p, "i %u,%u,%u,%u", (uint32_t)(ids[0] >> 32), (uint32_t)ids[0],
        (uint32_t)(ids[1] >> 32), (uint32_t)ids[1]);
    plan_add(p, "a %u 0,1,2,3,4", BRIDGE_RUN_SPLIT);
    for (uint32_t i = 0; i < slices; i++) {
        char line[PLAN_LINE] = "";
        size_t used = 0;

        plan_add(p, "c 0 %u %u,1,%u,0", i + 1, PLAYED_ATTACH, i);
        for (uint32_t k = 1; k < slices; k++)
            used += (size_t)snprintf(line + used, sizeof(line) - used,
                "%s%u,2,%u,0", k > 1 ? "," : "", PLAYED_ATTACH, k);
        plan_add(p, "c 0 %u %s", slices + i + 1, line);
        if (i <= last->slice)
            plan_add(p, "c 0 %u %u,1,%u,%u", 2 * slices + i + 1,
                (i == last->slice ? last->takes : rules_below(r, 2) != 0)
                ? PLAYED_DETACH : PLAYED_ATTACH, BARRED_TYPES, i + 1);
    }
}

/*
** The type of the third run has the value of the last slice that makes a call, or
** the entity has it not if that one takes it.
*/
static bool judge_last(plan_world_t *w, const barred_last_t *by, uint64_t id,
    rules_try_t *t)
{
    uint8_t want[PLAYED_SIZE];
    uint32_t is = 0;
    uint32_t last = 0;
    int got = -1;

    played_fill(want, &PLAYED[1], by->slice + 1, nullptr, 0);
    if (!by->takes)
        memcpy(&last, want, sizeof(last));
    if (!bridge_run_phase(w->h.w, "update"))
        got = bridge_read_value(w->h.w, id, plan_find_type(w->h.w, "pa:Last"),
            (bridge_buffer_t){ &is, sizeof(is) });
    return ((got == !by->takes && is == last) || kept_fail(t, "the slices "
        "until %u change 1 component, which gives %d with %u, and not %d with "
        "%u: %s", by->slice, got, is, !by->takes, last, plan_heard.error));
}

/*
** The second entity stays bare, and 1 record counts each change of it. In half of
** the worlds, the module reloads and does it all again.
*/
static bool fill_tables(uint32_t slices, rules_rng_t *r, rules_try_t *t)
{
    static const plan_module_t OTHERS = { .identity = OTHER,
        .file = "planned-two" };
    plan_module_t me = { .identity = ME, .file = "planned",
        .split = (uint8_t)slices, .failures = BRIDGE_NO_LIMIT };
    char want[] = "Not applied, of the changes it asked: 00";
    plan_world_t w = { .wide = true, .set = set_table };
    const uint32_t lost = slices * (slices - 1);
    const barred_last_t last = { 1 + rules_below(r, slices - 1),
        rules_below(r, 2) != 0 };
    uint64_t ids[2] = {};
    uint32_t has[2] = {};
    plan_t p = {};
    bool ok = !plan_open(&w) && !plan_load(&w, &p, &OTHERS)
        && !bridge_spawn(w.h.w, OTHER, ids, 2);

    add_attaches(&p, slices, ids, &last, r);
    ok = ok && !plan_load(&w, &p, &me) && !bridge_run_phase(w.h.w, "update");
    me.reload = rules_below(r, 2);
    me.file = "planned-three";
    ok = ok && (!me.reload || (!plan_load(&w, &p, &me)
        && !bridge_run_phase(w.h.w, "update")));
    if (ok)
        plan_forget();
    ok = ok && !bridge_run_phase(w.h.w, "update");
    for (uint32_t i = 0; ok && i < 2 * slices; i++)
        has[i % 2] += bridge_read_value(w.h.w, ids[i % 2], plan_find_type(
            w.h.w, (char[]){ 'p', 'a', ':', 'T', (char)('0' + i / 2), 0 }),
            (bridge_buffer_t){}) == 1;
    snprintf(want + sizeof(want) - 3, 3, "%u", lost);
    ok = ok && has[0] == slices && !has[1] && plan_heard.count == 1
        && plan_count_text(want) == 1;
    if (ok && !judge_last(&w, &last, ids[0], t)) {
        plan_close(&w);
        return (false);
    }
    plan_close(&w);
    return (ok || kept_fail(t, "%u slices: the entities have %u and %u types, "
        "%u changes are lost, and %u records say '%s'", slices, has[0],
        has[1], lost, plan_heard.count, plan_heard.error));
}

bool rules_barred(rules_try_t *t)
{
    static barred_t s;
    rules_rng_t r = { t->seed * 0x9e3779b97f4a7c15ull + 79 };
    bool ok;

    s = (barred_t){ .w = { .gap = BRIDGE_NONE, .wide = true },
        .slices = 2 + rules_below(&r, 3),
        .seen = rules_below(&r, 2) ? BRIDGE_SPARSE_SET : BRIDGE_TABLE };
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
    return (ok && destroy_all(s.slices, t) && settle_all(s.slices, &r, t)
        && fill_tables(s.slices, &r, t) && kept_answer_slices(s.slices, &r, t)
        && kept_count_slices(s.slices, &r, t));
}
