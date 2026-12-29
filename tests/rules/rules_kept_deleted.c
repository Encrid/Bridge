/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdlib.h>
#include <string.h>

#include "played.h"
#include "rules_kept.h"

/*
** An unload deletes each carrier of a type as a destroy does, also in a world
** whose tables are all in use: docs/extern/bridge_abi.h.md,
** *bridge_on_unload*. So 2 worlds with the same entities are the same after
** it, if the host of the second one destroys the carriers in 1 barrier before
** the unload: the values, the entities that live, and what the observers hear.
** A carrier with no room for its husk loses the type alone, after all that. The
** world tells how many do, and as many still have the type in the second world.
**
** That strip is a step of its own: docs/extern/bridge_abi.h.md, *Removed
** values*. So the observer of the type hears the value that such a carrier has
** in the second world, with 0 for a name that the destroys took. It hears each
** other carrier with the name from before.
*/
constexpr uint32_t DELETED_IDS = 10;

/* The actor of a plan that makes its calls in shutdown. */
constexpr uint32_t DELETED_ENDS = 7;

/*
** K and L stay at a destroy, L has a list, R names 2 entities, and D names 1 and
** goes. So 1 barrier can need 3 more tables for its husks, and the strip gives 1
** back.
*/
enum deleted_type { DELETED_K, DELETED_R, DELETED_L, DELETED_D,
    DELETED_TYPES };

constexpr uint32_t DELETED_BYTES = 24;

/*
** A full world has as many tables as these sets of types. The first set dies,
** and each entity without D names one of it: 3 more sets need a table for their
** husks then, and 1 is free. The second set stays for want of one, and its
** strip joins the third. In a chain, the second set dies by a cascade of the
** first, and each later set by one of the second. The first husks take the table
** that is free, and the next ones that of the second set.
*/
constexpr uint32_t DELETED_SETS = 5;

static const uint32_t SETS[2][DELETED_SETS] = {
    { 1 << DELETED_R | 1 << DELETED_D,
        1 << DELETED_K | 1 << DELETED_R | 1 << DELETED_D,
        1 << DELETED_K | 1 << DELETED_R, 1 << DELETED_L | 1 << DELETED_R,
        1 << DELETED_K | 1 << DELETED_L | 1 << DELETED_R },
    { 1 << DELETED_R | 1 << DELETED_D, 1 << DELETED_R,
        1 << DELETED_K | 1 << DELETED_R, 1 << DELETED_L | 1 << DELETED_R,
        1 << DELETED_K | 1 << DELETED_L | 1 << DELETED_R } };

static const char ME[] = "pa:one@0.1.0";
static const char GONE[] = "pb:two@0.1.0";
static const char *const NAMES[DELETED_TYPES] = { "pa:K", "pa:R", "pa:L",
    "pb:D" };

typedef struct {
    plan_world_t w[3];
    uint32_t tables;
    bool full;
    bool chain;
    uint32_t kept[DELETED_TYPES];
    uint64_t ids[DELETED_IDS];
    bool has[DELETED_IDS][DELETED_TYPES];
    alignas(8) uint8_t value[DELETED_IDS][DELETED_TYPES][DELETED_BYTES];
    uint32_t left[2];
    bool had[DELETED_IDS];
    uint64_t last[DELETED_IDS];
    plan_heard_t heard;
} deleted_t;

static void set_tables(host_t *h, void *ud)
{
    const deleted_t *s = ud;

    h->cfg.budget.tables = s->tables;
}

/*
** The module that goes. The second time, its shutdown destroys count entities,
** and its unload strips.
*/
static int load_gone(deleted_t *s, uint32_t i, const uint64_t *ids,
    uint32_t count)
{
    const plan_module_t gone = { .identity = GONE, .file = "planned-two",
        .failures = 999, .reload = ids != nullptr };
    plan_t q = {};

    plan_add(&q, "p %u", (uint32_t)(ids ? BRIDGE_STRIP : BRIDGE_DELETE));
    plan_add(&q, "t 1 %u 8 8 pb:D { bridge_ref_clear_t a; }",
        s->kept[DELETED_D]);
    for (uint32_t k = 0; k < count; k++) {
        plan_add(&q, "i 1,%u", (uint32_t)ids[k]);
        plan_add(&q, "c %u 1 %u,%u,0,0", DELETED_ENDS,
            (uint32_t)PLAYED_DESTROY, k + 1);
    }
    return (plan_load(&s->w[i], &q, &gone));
}

static bool open_one(deleted_t *s, uint32_t i, rules_try_t *t)
{
    const plan_module_t me = { .identity = ME, .file = "planned",
        .spawns = DELETED_IDS, .failures = 999,
        .reads = &NAMES[DELETED_D], .read_count = 1 };
    plan_t p = {};
    bool ok;

    plan_add(&p, "t 9 %u 4 4 pa:K { uint32_t v; }", s->kept[DELETED_K]);
    plan_add(&p, "t 1 %u 16 8 pa:R { bridge_ref_clear_t a; "
        "bridge_ref_cascade_t b; }", s->kept[DELETED_R]);
    plan_add(&p, "t 9 %u 8 4 pa:L { bridge_text_t s; }", s->kept[DELETED_L]);
    for (uint32_t k = DELETED_K; k < DELETED_D; k++)
        plan_add(&p, "o %u %u.1.1 - - -", (uint32_t)BRIDGE_ON_LEAVE, k);
    plan_add(&p, "f %s 8", NAMES[DELETED_D]);
    plan_add(&p, "o %u %u.1.1 - - -", (uint32_t)BRIDGE_ON_LEAVE,
        (uint32_t)DELETED_D);
    s->w[i] = (plan_world_t){ .wide = true, .set = set_tables, .ud = s };
    ok = !plan_open(&s->w[i]) && !load_gone(s, i, nullptr, 0)
        && !plan_load(&s->w[i], &p, &me)
        && !bridge_spawn(s->w[i].h.w, ME, s->ids, DELETED_IDS);
    return (ok || kept_fail(t, "no world: %s", plan_heard.error));
}

/* The values: a number, 2 names or none, and a text. */
static void draw(deleted_t *s, rules_rng_t *r)
{
    for (uint32_t i = 0; i < DELETED_IDS * DELETED_TYPES; i++) {
        const uint32_t k = i % DELETED_TYPES;
        uint8_t *to = s->value[i / DELETED_TYPES][k];
        uint64_t names[2] = {};
        uint32_t text[4] = { 8, rules_below(r, 9), 0x61626364, 0x65666768 };

        s->has[i / DELETED_TYPES][k] = rules_below(r, 2);
        for (uint32_t f = 0; f < 2; f++)
            if (rules_below(r, 3))
                names[f] = s->ids[rules_below(r, DELETED_IDS)];
        memcpy(to, k == DELETED_R || k == DELETED_D ? (const void *)names
            : text, 16);
    }
}

/*
** 2 entities of each set. Each one names one of the first set, by R or by D. A
** later one of a chain names one of the second set in place of that, and one of
** the first set in its field of clear.
*/
static void draw_full(deleted_t *s, rules_rng_t *r)
{
    for (uint32_t e = 0; e < DELETED_IDS; e++) {
        const uint32_t set = SETS[s->chain][e % DELETED_SETS];
        const uint32_t to = rules_below(r, DELETED_IDS);
        const uint64_t names[2] = { s->ids[s->chain ? to / DELETED_SETS
            * DELETED_SETS : to], s->ids[DELETED_SETS * rules_below(r,
            DELETED_IDS / DELETED_SETS) + (s->chain && e % DELETED_SETS
            > 1)] };

        for (uint32_t k = 0; k < DELETED_TYPES; k++)
            s->has[e][k] = set >> k & 1;
        if (!s->has[e][DELETED_D])
            memcpy(s->value[e][DELETED_R], names, sizeof(names));
        memcpy(s->value[e][DELETED_D], &names[1], sizeof(names[1]));
    }
}

/* Each entity takes the types of a module in 1 write, if there are tables. */
static bool fill(const deleted_t *s, uint32_t i, rules_try_t *t)
{
    bridge_world_t *w = s->w[i].h.w;
    bool ok = true;

    for (uint32_t e = 0; ok && e < DELETED_IDS; e++) {
        bridge_edit_t edits[DELETED_TYPES];
        uint32_t n = 0;

        for (uint32_t k = 0; k < DELETED_TYPES; k++) {
            if (s->has[e][k])
                edits[n++] = (bridge_edit_t){ BRIDGE_EDIT_ATTACH,
                    plan_find_type(w, NAMES[k]), s->ids[e], s->value[e][k] };
            if (k < DELETED_L || !n)
                continue;
            ok = ok && !bridge_write(w, k == DELETED_D ? GONE : ME, edits, n);
            n = 0;
        }
    }
    return (ok || kept_fail(t, "no values: %s", plan_heard.error));
}

/*
** The destroys of the carriers, in the order in which an unload walks them: as
** a query walks them, or by index if no query can.
*/
static uint32_t find_carriers(const deleted_t *s, uint64_t *found)
{
    const uint32_t type = plan_find_type(s->w[1].h.w, NAMES[DELETED_D]);
    const bridge_system_term_t term = { .type = type,
        .access = BRIDGE_READ, .oper = BRIDGE_AND };
    const bridge_match_t query = { &term, 1, 0 };
    const bool walks = s->kept[DELETED_D] != BRIDGE_DIRECT_INDEXED;
    uint64_t ids[DELETED_IDS];
    int count = DELETED_IDS;
    uint32_t n = 0;

    memcpy(ids, s->ids, sizeof(ids));
    if (walks)
        count = (int)bridge_match(s->w[1].h.w, &query, ids, DELETED_IDS);
    for (int e = 0; e < count; e++)
        if (bridge_read_value(s->w[1].h.w, ids[e], type, (bridge_buffer_t){})
            == 1)
            found[n++] = ids[e];
    return (n);
}

/* The number that the record of the unload tells. */
static uint32_t read_told(void)
{
    static const char MORE[] = "is deleted, and ";
    uint32_t told = 0;

    for (uint32_t i = 0; i < plan_heard.count && i < PLAN_HEARD; i++) {
        const char *at = strstr(plan_heard.r[i].text, MORE);

        told += at ? (uint32_t)strtoul(at + strlen(MORE), nullptr, 10) : 0;
    }
    return (told);
}

static bool judge_values(const deleted_t *s, rules_try_t *t)
{
    for (uint32_t i = 0; i < DELETED_IDS * DELETED_D; i++) {
        uint64_t is[2][2] = {};
        int got[2];
        const uint32_t e = i % DELETED_IDS;
        const uint32_t k = i / DELETED_IDS;

        for (uint32_t j = 0; j < 2; j++)
            got[j] = bridge_read_value(s->w[j].h.w, s->ids[e],
                plan_find_type(s->w[j].h.w, NAMES[k]), (bridge_buffer_t){
                is[j], sizeof(is[j]) });
        if (got[0] != got[1] || memcmp(is[0], is[1], sizeof(is[0])))
            return (kept_fail(t, "%s of entity %u gives %d and %llx after "
                "an unload, and %d and %llx after a destroy", NAMES[k], e,
                got[0], (unsigned long long)is[0][1], got[1],
                (unsigned long long)is[1][1]));
    }
    return (true);
}

static bool has_names(const deleted_t *s, uint32_t e)
{
    bridge_world_t *w = s->w[2].h.w;

    return (bridge_read_value(w, s->ids[e], plan_find_type(w,
        NAMES[DELETED_R]), (bridge_buffer_t){}) == 1);
}

/*
** An entity that lost R in 1 barrier is told once, with the first name that it
** had before the barrier. The entity of that name can go first.
*/
static bool judge_name(const deleted_t *s, uint32_t e, bool had,
    rules_try_t *t)
{
    const bool gone = had && !has_names(s, e);
    const uint32_t want = gone ? *(const uint32_t *)(const void *)
        s->value[e][DELETED_R] : 0;
    uint32_t name = 0;
    const uint32_t n = plan_find_told(&plan_heard, "told b", s->ids[e],
        &name);

    return ((n == gone && name == want) || kept_fail(t, "an observer hears %u "
        "times that entity %u lost R with the name %u, and the rule %u times "
        "with %u", n, e, name, gone, want));
}

/*
** The host of the third world destroys the carriers. What each one has in D
** then is what a strip after the destroys takes: a new name for those left.
*/
static bool leave(deleted_t *s, const uint64_t *found, uint32_t n,
    rules_try_t *t)
{
    bridge_world_t *w = s->w[2].h.w;
    bridge_edit_t edits[DELETED_IDS];
    bool had[DELETED_IDS];

    for (uint32_t e = 0; e < DELETED_IDS; e++)
        had[e] = has_names(s, e);
    for (uint32_t i = 0; i < n; i++)
        edits[i] = (bridge_edit_t){ BRIDGE_EDIT_DESTROY, 0, found[i],
            nullptr };
    plan_forget();
    if (n && bridge_write(w, GONE, edits, n) == 1)
        return (kept_fail(t, "no destroy: %s", plan_heard.error));
    for (uint32_t e = 0; e < DELETED_IDS; e++) {
        if (!judge_name(s, e, had[e], t))
            return (false);
        memcpy(&s->last[e], s->value[e][DELETED_D], sizeof(s->last[e]));
        s->left[1] += bridge_read_value(w, s->ids[e], plan_find_type(w,
            NAMES[DELETED_D]), (bridge_buffer_t){ &s->last[e],
            sizeof(s->last[e]) }) == 1;
    }
    return (true);
}

/* How many entities stay in the third world with a dead name that cascades. */
static uint32_t count_late(const deleted_t *s)
{
    bridge_world_t *w = s->w[2].h.w;
    const uint32_t type = plan_find_type(w, NAMES[DELETED_R]);
    uint32_t count = 0;

    for (uint32_t e = 0; e < DELETED_IDS; e++) {
        uint64_t names[2] = {};

        count += bridge_read_value(w, s->ids[e], type, (bridge_buffer_t){
            names, sizeof(names) }) == 1 && names[1] && bridge_read_value(w,
            names[1], type, (bridge_buffer_t){}) == 3;
    }
    return (count);
}

/*
** The third world goes back to its image, and takes the same destroys again,
** each time in 3 barriers.
** An entity that stays goes at a barrier that has room for its husk. Which ones
** go first depends on the state alone, so both times give the same bytes.
*/
static bool go_back(const deleted_t *s, rules_rng_t r, rules_try_t *t)
{
    bridge_world_t *w = s->w[2].h.w;
    const rules_bytes_t was = rules_take(w, -1);
    rules_bytes_t is[2] = {};
    const uint32_t first = rules_below(&r, DELETED_IDS);
    bridge_edit_t edits[DELETED_IDS];
    uint32_t n = 0;
    bool ok = true;

    for (uint32_t e = 0; e < DELETED_IDS; e++)
        if (e == first || rules_below(&r, 4) == 0)
            edits[n++] = (bridge_edit_t){ BRIDGE_EDIT_DESTROY, 0, s->ids[e],
                nullptr };
    for (uint32_t i = 0; ok && i < 2; i++) {
        ok = !i || !bridge_apply_image(w, was.at, (uint64_t)was.len);
        for (uint32_t k = 0; ok && k < 3; k++)
            ok = bridge_write(w, ME, edits, n) != 1;
        is[i] = rules_take(w, -1);
    }
    ok = (ok || kept_fail(t, "no way back: %s", plan_heard.error))
        && rules_same(is[0], is[1], t, "a world that went back while an "
            "entity stays");
    free(was.at);
    free(is[0].at);
    free(is[1].at);
    return (ok);
}

static bool run(deleted_t *s, rules_try_t *t)
{
    uint64_t found[DELETED_IDS];
    const uint32_t n = find_carriers(s, found);

    for (uint32_t i = 0; i < n * DELETED_IDS; i++)
        s->had[i % DELETED_IDS] |= found[i / DELETED_IDS]
            == s->ids[i % DELETED_IDS];
    if (!leave(s, found, n, t))
        return (false);
    for (uint32_t i = 0; i < 2; i++) {
        s->heard = plan_heard;
        if (i && load_gone(s, 1, found, n))
            return (kept_fail(t, "no reload: %s", plan_heard.error));
        plan_forget();
        if (bridge_unload(s->w[i].h.w, GONE))
            return (kept_fail(t, "no unload: %s", plan_heard.error));
        s->left[0] += read_told();
    }
    return (s->left[0] == s->left[1] || kept_fail(t, "an unload leaves %u "
        "carriers for want of room, and a destroy %u", s->left[0],
        s->left[1]));
}

/* The next place of a record of an observer. */
static uint32_t find_heard(const plan_heard_t *h, uint32_t i)
{
    while (i < h->count && i < PLAN_HEARD && ((strncmp(h->r[i].text, "told", 4)
        && strncmp(h->r[i].text, "removed", 7))))
        i++;
    return (i);
}

/* Each carrier is told once, with the name that it has as it loses D. */
static bool judge_lost(const deleted_t *s, uint32_t *settled, rules_try_t *t)
{
    for (uint32_t e = 0; e < DELETED_IDS; e++) {
        const uint32_t want = s->had[e] ? (uint32_t)s->last[e] : 0;
        uint32_t name = 0;
        const uint32_t n = plan_find_told(&s->heard, "told d", s->ids[e],
            &name);

        if (n != s->had[e] || name != want)
            return (kept_fail(t, "an observer hears %u times that entity %u "
                "lost D with the name %u, and the rule %u times with %u", n,
                e, name, s->had[e], want));
        *settled += n && memcmp(&s->last[e], s->value[e][DELETED_D],
            sizeof(s->last[e]));
    }
    return (true);
}

static bool judge_heard(const deleted_t *s, rules_try_t *t)
{
    const plan_heard_t *h[2] = { &s->heard, &plan_heard };
    uint32_t at[2] = { find_heard(h[0], 0), find_heard(h[1], 0) };

    while (at[0] < h[0]->count && at[1] < h[1]->count) {
        const plan_record_t *a = &h[0]->r[at[0]];
        const plan_record_t *b = &h[1]->r[at[1]];

        if (strcmp(a->text, b->text) || memcmp(a->arg, b->arg,
            sizeof(a->arg)))
            return (kept_fail(t, "an observer hears %s %u %u at an unload, "
                "and %s %u %u at a destroy", a->text, a->arg[0], a->arg[1],
                b->text, b->arg[0], b->arg[1]));
        for (uint32_t i = 0; i < 2; i++)
            at[i] = find_heard(h[i], at[i] + 1);
    }
    return ((at[0] >= h[0]->count && at[1] >= h[1]->count) || kept_fail(t,
        "the observers hear more of an unload or of a destroy"));
}

/*
** left counts the carriers that stay, those of them whose name goes before their
** strip, and the worlds with 2 entities that stay with a dead name.
*/
bool rules_kept_deleted(uint32_t turn, rules_rng_t *r, uint32_t *left,
    rules_try_t *t)
{
    static const uint32_t KEPT[3] = { BRIDGE_TABLE, BRIDGE_SPARSE_SET,
        BRIDGE_DIRECT_INDEXED };
    static deleted_t s;
    bool ok = true;

    plan_room.leaves = true;
    s = (deleted_t){ .full = turn % 4 == 0,
        .chain = turn % 8 == 4,
        .tables = turn % 2 ? 16 : 2 + rules_below(r, 5) };
    s.tables = s.full ? DELETED_SETS : s.tables;
    for (uint32_t k = 0; k < DELETED_TYPES; k++)
        s.kept[k] = KEPT[turn % 4 < 2 ? 0 : rules_below(r, 3)];
    for (uint32_t i = 0; ok && i < 3; i++)
        ok = open_one(&s, i, t);
    if (ok)
        draw(&s, r);
    if (ok && s.full)
        draw_full(&s, r);
    ok = ok && fill(&s, 0, t) && fill(&s, 1, t) && fill(&s, 2, t)
        && run(&s, t);
    left[0] += s.left[0];
    ok = ok && judge_values(&s, t) && judge_heard(&s, t)
        && judge_lost(&s, &left[1], t);
    left[2] += ok && count_late(&s) > 1;
    ok = ok && go_back(&s, *r, t);
    plan_close(&s.w[0]);
    plan_close(&s.w[1]);
    plan_close(&s.w[2]);
    return (ok);
}
