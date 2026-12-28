/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdlib.h>
#include <string.h>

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
** strip joins the third.
*/
constexpr uint32_t DELETED_SETS = 5;

static const uint32_t SETS[DELETED_SETS] = { 1 << DELETED_R | 1 << DELETED_D,
    1 << DELETED_K | 1 << DELETED_R | 1 << DELETED_D,
    1 << DELETED_K | 1 << DELETED_R, 1 << DELETED_L | 1 << DELETED_R,
    1 << DELETED_K | 1 << DELETED_L | 1 << DELETED_R };

static const char ME[] = "pa:one@0.1.0";
static const char GONE[] = "pb:two@0.1.0";
static const char *const NAMES[DELETED_TYPES] = { "pa:K", "pa:R", "pa:L",
    "pb:D" };

typedef struct {
    plan_world_t w[2];
    uint32_t tables;
    bool full;
    uint32_t kept[DELETED_TYPES];
    uint64_t ids[DELETED_IDS];
    bool has[DELETED_IDS][DELETED_TYPES];
    alignas(8) uint8_t value[DELETED_IDS][DELETED_TYPES][DELETED_BYTES];
    uint32_t left[2];
    bool had[DELETED_IDS];
    plan_heard_t heard;
} deleted_t;

static void set_tables(host_t *h, void *ud)
{
    const deleted_t *s = ud;

    h->cfg.budget.tables = s->tables;
}

static bool open_one(deleted_t *s, uint32_t i, rules_try_t *t)
{
    const plan_module_t me = { .identity = ME, .file = "planned",
        .spawns = DELETED_IDS, .failures = 999,
        .reads = &NAMES[DELETED_D], .read_count = 1 };
    const plan_module_t gone = { .identity = GONE, .file = "planned-two",
        .failures = 999 };
    plan_t p = {};
    plan_t q = {};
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
    plan_add(&q, "p %u", (uint32_t)BRIDGE_DELETE);
    plan_add(&q, "t 1 %u 8 8 pb:D { bridge_ref_clear_t a; }",
        s->kept[DELETED_D]);
    s->w[i] = (plan_world_t){ .wide = true, .set = set_tables, .ud = s };
    ok = !plan_open(&s->w[i]) && !plan_load(&s->w[i], &q, &gone)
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

/* 2 entities of each set. Each one names one of the first set, by R or by D. */
static void draw_full(deleted_t *s, rules_rng_t *r)
{
    for (uint32_t e = 0; e < DELETED_IDS; e++) {
        const uint32_t set = SETS[e % DELETED_SETS];
        const uint64_t names[2] = { s->ids[rules_below(r, DELETED_IDS)],
            s->ids[DELETED_SETS * rules_below(r, DELETED_IDS
                / DELETED_SETS)] };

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
static uint32_t find_carriers(const deleted_t *s, bridge_edit_t *edits)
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
            edits[n++] = (bridge_edit_t){ BRIDGE_EDIT_DESTROY, 0, ids[e],
                nullptr };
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

static bool run(deleted_t *s, rules_try_t *t)
{
    bridge_edit_t edits[DELETED_IDS];
    const uint32_t n = find_carriers(s, edits);

    for (uint32_t i = 0; i < n * DELETED_IDS; i++)
        s->had[i % DELETED_IDS] |= edits[i / DELETED_IDS].id
            == s->ids[i % DELETED_IDS];
    plan_forget();
    if (bridge_unload(s->w[0].h.w, GONE))
        return (kept_fail(t, "no unload: %s", plan_heard.error));
    s->left[0] = read_told();
    s->heard = plan_heard;
    plan_forget();
    if (n && bridge_write(s->w[1].h.w, GONE, edits, n) == 1)
        return (kept_fail(t, "no destroy: %s", plan_heard.error));
    s->left[1] = find_carriers(s, edits);
    return (s->left[0] == s->left[1] || kept_fail(t, "an unload leaves %u "
        "carriers for want of room, and a destroy %u", s->left[0],
        s->left[1]));
}

/* The next place of a record of an observer of K, R or L. */
static uint32_t find_heard(const plan_heard_t *h, uint32_t i)
{
    while (i < h->count && i < PLAN_HEARD && ((strncmp(h->r[i].text, "told", 4)
        && strncmp(h->r[i].text, "removed", 7))
        || !strcmp(h->r[i].text, "told d")
        || !strcmp(h->r[i].text, "removed d")))
        i++;
    return (i);
}

/* How often an observer hears that this entity lost D, and the last name. */
static uint32_t count_lost(const plan_heard_t *h, uint32_t id, uint32_t *name)
{
    uint32_t n = 0;

    for (uint32_t i = 0; i + 1 < h->count && i + 1 < PLAN_HEARD; i++) {
        if (strcmp(h->r[i].text, "told d") || h->r[i].arg[1] != id)
            continue;
        *name = h->r[i + 1].arg[1];
        n++;
    }
    return (n);
}

static bool judge_lost(const deleted_t *s, uint32_t *settled, rules_try_t *t)
{
    const plan_heard_t *h[2] = { &s->heard, &plan_heard };

    for (uint32_t i = 0; i < 2 * DELETED_IDS; i++) {
        const uint32_t e = i / 2;
        const uint32_t was = *(const uint32_t *)(const void *)
            s->value[e][DELETED_D];
        uint64_t now = 0;
        const bool stays = bridge_read_value(s->w[1].h.w, s->ids[e],
            plan_find_type(s->w[1].h.w, NAMES[DELETED_D]),
            (bridge_buffer_t){ &now, sizeof(now) }) == 1;
        const uint32_t due = s->had[e] && !(stays && i % 2);
        const uint32_t want = stays ? (uint32_t)now : was;
        uint32_t name = 0;
        const uint32_t n = count_lost(h[i % 2], (uint32_t)s->ids[e], &name);

        if (n != due || (due && name != want))
            return (kept_fail(t, "world %u tells %u times that entity %u lost "
                "D with the name %u, and the rule %u times with %u", i % 2, n,
                e, name, due, want));
        *settled += due && stays && was != want;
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

bool rules_kept_deleted(uint32_t turn, rules_rng_t *r, uint32_t *left,
    rules_try_t *t)
{
    static const uint32_t KEPT[3] = { BRIDGE_TABLE, BRIDGE_SPARSE_SET,
        BRIDGE_DIRECT_INDEXED };
    static deleted_t s;
    bool ok;

    plan_room.leaves = true;
    s = (deleted_t){ .full = turn % 4 == 0,
        .tables = turn % 2 ? 16 : 2 + rules_below(r, 5) };
    s.tables = s.full ? DELETED_SETS : s.tables;
    for (uint32_t k = 0; k < DELETED_TYPES; k++)
        s.kept[k] = KEPT[turn % 4 < 2 ? 0 : rules_below(r, 3)];
    ok = open_one(&s, 0, t) && open_one(&s, 1, t);
    if (ok)
        draw(&s, r);
    if (ok && s.full)
        draw_full(&s, r);
    ok = ok && fill(&s, 0, t) && fill(&s, 1, t) && run(&s, t);
    left[0] += s.left[0];
    ok = ok && judge_values(&s, t) && judge_heard(&s, t)
        && judge_lost(&s, &left[1], t);
    plan_close(&s.w[0]);
    plan_close(&s.w[1]);
    return (ok);
}
