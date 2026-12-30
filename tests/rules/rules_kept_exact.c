/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "cut.h"
#include "rules_kept.h"
#include "rules_kept_exact.h"
#include "played.h"

/*
** Worlds that use a budget, or a list of the host, to its last place. The test
** build has no byte after a block, so a walk that goes 1 place too far ends the
** rule: docs/extern/bridge.h.md, *Budgets*. Each world here has the size that
** puts the end of 1 array at the end of its block: KEPT_STEP of rules_kept.h. The
** world of 1 table has 4 places for its tables, of 4 bytes or a multiple of it.
*/
constexpr uint32_t EXACT_PAIRS = 64;
constexpr uint32_t EXACT_SYSTEMS = 64;
constexpr uint32_t EXACT_OWN = 4;
constexpr uint32_t EXACT_IDS = 64;
constexpr uint32_t EXACT_MOST = EXACT_IDS * 8;
constexpr uint32_t EXACT_PAGE = 1 << 16;
constexpr uint32_t EXACT_TYPES = 4;
constexpr uint32_t EXACT_LAYOUT = 4;
constexpr uint32_t EXACT_TEXTS = 64;
constexpr uint32_t EXACT_HEARD = 32;
constexpr uint32_t EXACT_MOST_PAIRS = (1u << 31) - 1;
constexpr uint64_t EXACT_BLOCK = 1ull << 30;
static_assert(EXACT_PAIRS % KEPT_STEP == 0 && EXACT_SYSTEMS % KEPT_STEP == 0
    && EXACT_IDS % KEPT_STEP == 0 && EXACT_PAGE % HOST_TESTS_GRANULE == 0);

static const char ME[] = "pa:one@0.1.0";

typedef struct {
    plan_world_t w;
    uint32_t entities;
    uint32_t direct;
    uint64_t ids[EXACT_MOST];
    bridge_edit_t e[EXACT_MOST];
    uint32_t row;
} exact_ids_t;

static bool refuse(rules_try_t *t, const char *what)
{
    return (kept_fail(t, "%s: %s", what, plan_heard.error));
}

/*
** An order of 64 pairs. Either each name is in 1 pair, and only the last of
** them is a system here, or the second pair ends in the first name.
*/
static bool try_order(bool back, rules_try_t *t)
{
    static char names[2 * EXACT_PAIRS][16];
    bridge_order_t pairs[EXACT_PAIRS];
    bridge_system_row_t rows[2] = {};
    const plan_module_t one = { .identity = ME, .file = "planned" };
    plan_world_t w = { .order = pairs, .order_count = EXACT_PAIRS };
    plan_t p = {};
    bool ok;

    for (uint32_t i = 0; i < 2 * EXACT_PAIRS; i++)
        (void)snprintf(names[i], sizeof(names[i]), "zz:n%u:x", i);
    for (uint32_t i = 0; i < EXACT_PAIRS; i++)
        pairs[i] = (bridge_order_t){ names[2 * i], names[2 * i + 1] };
    if (back)
        pairs[1].after = names[0];
    pairs[back ? 0 : EXACT_PAIRS - 1].after = "pa:one:sa";
    plan_add(&p, "s update - - -");
    plan_add(&p, "s update - - -");
    ok = !plan_open(&w) && !plan_load(&w, &p, &one)
        && !bridge_run_phase(w.h.w, "update")
        && plan_count_text("ran") == 2
        && bridge_list_systems(w.h.w, rows, 2) == 2
        && !rows[0].level && !rows[1].level;
    plan_close(&w);
    return (ok || refuse(t, "a world with 128 names in its order"));
}

static void set_systems(host_t *h, void *)
{
    h->cfg.budget.modules = EXACT_SYSTEMS / EXACT_OWN + 1;
    h->cfg.budget.systems = EXACT_SYSTEMS;
}

/*
** All systems of the budget are in 1 phase, which the host orders again. In
** each module the second one goes before the first.
*/
static bool try_systems(rules_try_t *t)
{
    static const bridge_order_t PAIR = { "m001:one:sa", "m000:one:sa" };
    plan_world_t w = { .set = set_systems };
    char name[24];
    bool ok = !plan_open(&w);

    for (uint32_t i = 0; ok && i < EXACT_SYSTEMS / EXACT_OWN; i++) {
        const plan_module_t m = { .identity = name, .file = "planned" };
        plan_t p = {};

        (void)snprintf(name, sizeof(name), "m%03u:one@0.1.0", i);
        for (uint32_t k = 0; k < EXACT_OWN; k++)
            plan_add(&p, "s update - %s -", k == 1 ? "0" : "-");
        ok = !plan_load(&w, &p, &m);
    }
    ok = ok && !bridge_set_order(w.h.w, &PAIR, 1)
        && !bridge_run_phase(w.h.w, "update")
        && plan_count_text("ran") == EXACT_SYSTEMS;
    plan_close(&w);
    return (ok || refuse(t, "a world with 64 systems in 1 phase"));
}

static bool is_in_order(bridge_world_t *w)
{
    bridge_system_row_t rows[3] = {};

    return (bridge_list_systems(w, rows, 3) == 3 && rows[0].level == 1
        && !rows[1].level && !rows[2].level);
}

/*
** An order of the most pairs that a count can hold is refused for its memory:
** 2 names and 2 places for each pair. With 1 pair more, Bridge refuses the
** count and takes no memory. The old order stays, also for the module that
** comes next: docs/extern/bridge.h.md, *bridge_set_order*. Only the test build
** refuses a block for its size, so no other build gets the first of the 2.
*/
static bool try_most(rules_try_t *t)
{
    bridge_order_t pairs[EXACT_PAIRS];
    const plan_module_t one = { .identity = ME, .file = "planned" };
    const plan_module_t two = { .identity = "pb:two@0.1.0",
        .file = "planned-two" };
    const bool can = cut_limit(EXACT_BLOCK);
    plan_world_t w = {};
    plan_t p[2] = {};
    bool ok;

    for (uint32_t i = 0; i < EXACT_PAIRS; i++)
        pairs[i] = (bridge_order_t){ "pa:one:sb", "pa:one:sa" };
    plan_add(&p[0], "s update - - -");
    plan_add(&p[0], "s update - - -");
    plan_add(&p[1], "s update - - -");
    ok = !plan_open(&w) && !plan_load(&w, &p[0], &one)
        && !bridge_set_order(w.h.w, pairs, 1);
    plan_forget();
    ok = ok && (!can || (bridge_set_order(w.h.w, pairs, EXACT_MOST_PAIRS)
        && plan_said("there was none for the order a deployment states")
        && cut_refused() >= EXACT_MOST_PAIRS * 2ull * (sizeof(char *)
            + sizeof(uint32_t))));
    (void)cut_limit(EXACT_BLOCK);
    plan_forget();
    ok = ok && bridge_set_order(w.h.w, pairs, EXACT_MOST_PAIRS + 1)
        && plan_said("[order] has 2147483648 pairs Bridge cannot read")
        && !cut_refused();
    (void)cut_limit(0);
    ok = ok && !plan_load(&w, &p[1], &two) && is_in_order(w.h.w)
        && !bridge_run_phase(w.h.w, "update")
        && plan_count_text("ran") == 3;
    plan_close(&w);
    return (ok || refuse(t, "an order of the most pairs"));
}

/*
** The host gives a list of texts that ends at the end of its block. It is too
** long for the copy of tests/rules/rules_inputs_copy.c.
*/
static bool try_texts(rules_rng_t *r, rules_try_t *t)
{
    bridge_value_t texts[EXACT_TEXTS + 8];
    const uint32_t count = EXACT_TEXTS + 1 + rules_below(r, 8);
    const plan_module_t one = { .identity = ME, .file = "planned" };
    plan_world_t w = {};
    plan_stated_t s;
    const plan_t p = {};
    rules_bytes_t b;
    bool ok;

    for (uint32_t i = 0; i < count; i++)
        texts[i].s = "";
    b = rules_guard((const uint8_t *)texts, (int64_t)(count
        * sizeof(*texts)));
    plan_state(&s, &w, &p, &one);
    s.list.count = count;
    s.list.items = (const bridge_value_t *)(const void *)b.at;
    s.s.key = "texts";
    ok = b.at && !plan_open(&w) && !bridge_load(w.h.w, &s.a);
    plan_close(&w);
    rules_unguard(b);
    return (ok || refuse(t, "a list of texts with no byte after it"));
}

static void set_tables(host_t *h, void *)
{
    h->cfg.budget.tables = 1;
    h->cfg.budget.sparse_sets = 2;
}

/* A query of the host whose only term ends at the end of its block. */
static bool match_guarded(bridge_world_t *w, uint32_t type, uint64_t want)
{
    const bridge_system_term_t term = { .type = type, .access = BRIDGE_READ,
        .oper = BRIDGE_AND };
    const rules_bytes_t b = rules_guard((const uint8_t *)&term, sizeof(term));
    const bridge_match_t query = { (const void *)b.at, 1, 0 };
    uint64_t id = 0;
    const bool ok = b.at && bridge_match(w, &query, &id, 1) == 1
        && id == want;

    rules_unguard(b);
    return (ok);
}

/*
** All tables that the budget has room for are in use, 2 of them of sparse sets.
** A system walks a sparse set and writes a toggle too, so Bridge marks each
** table of the toggle. The host asks for the table after all of them.
*/
static bool try_tables(rules_try_t *t)
{
    const plan_module_t one = { .identity = ME, .file = "planned" };
    static const uint32_t VALUE = 7;
    plan_world_t w = { .wide = true, .set = set_tables };
    uint64_t ids[2] = {};
    bridge_edit_t e[3];
    uint32_t types[2];
    plan_t p = {};
    bool ok;

    plan_add(&p, "t 1 %u 4 4 pa:On { uint32_t v; }", (uint32_t)BRIDGE_TOGGLE);
    plan_add(&p, "t 1 %u 4 4 pa:A { uint32_t v; }",
        (uint32_t)BRIDGE_SPARSE_SET);
    plan_add(&p, "t 1 %u 4 4 pa:B { uint32_t v; }",
        (uint32_t)BRIDGE_SPARSE_SET);
    plan_add(&p, "s update 0.%u.%u,1.%u.%u - -", (uint32_t)BRIDGE_WRITE,
        (uint32_t)BRIDGE_OPTIONAL, (uint32_t)BRIDGE_READ,
        (uint32_t)BRIDGE_AND);
    ok = !plan_open(&w) && !plan_load(&w, &p, &one)
        && !bridge_spawn(w.h.w, ME, ids, 2);
    for (uint32_t i = 0; ok && i < 3; i++)
        e[i] = (bridge_edit_t){ BRIDGE_EDIT_ATTACH, plan_find_type(w.h.w,
            i ? i == 1 ? "pa:A" : "pa:B" : "pa:On"), ids[i / 2], &VALUE };
    ok = ok && !bridge_write(w.h.w, ME, e, 3)
        && !bridge_run_phase(w.h.w, "update")
        && plan_count_text("ran") == 1
        && bridge_table_types(w.h.w, 4, types, 2) == -1
        && bridge_table_types(w.h.w, 0, types, 2) == -1
        && match_guarded(w.h.w, e[1].type, ids[0]);
    plan_close(&w);
    return (ok || refuse(t, "a world with all of its tables in use"));
}

static void set_table(host_t *h, void *)
{
    h->cfg.budget.tables = 1;
}

/*
** A find in a phase moves the rows of access to bytes that held the ids of a
** list. Each system then reads its row again.
*/
static bool try_access(rules_try_t *t)
{
    static const char *const READS[1] = { "pa:Pos" };
    static const uint32_t VALUE = 7;
    const plan_module_t one = { .identity = ME, .file = "planned" };
    const plan_module_t two = { .identity = "pb:two@0.1.0",
        .file = "planned-two", .reads = READS, .read_count = 1 };
    plan_world_t w = { .set = set_table };
    uint64_t ids[EXACT_HEARD];
    bridge_edit_t e[EXACT_HEARD];
    plan_t p[2] = {};
    bool ok;

    plan_add(&p[0], "t 1 1 4 4 pa:Pos { uint32_t v; }");
    plan_add(&p[1], "t 1 1 4 4 pb:T0 { uint32_t v; }");
    plan_add(&p[1], "t 1 1 4 4 pb:T1 { uint32_t v; }");
    plan_add(&p[1], "h 0 1 0");
    plan_add(&p[1], "s update 0.1.1 - -");
    plan_add(&p[1], "s update 1.1.1 - -");
    plan_add(&p[1], "o %u 0.1.1 - - -", (uint32_t)BRIDGE_ON_ATTACH);
    ok = !plan_open(&w) && !plan_load(&w, &p[0], &one)
        && !plan_load(&w, &p[1], &two)
        && !bridge_spawn(w.h.w, two.identity, ids, EXACT_HEARD);
    for (uint32_t i = 0; ok && i < EXACT_HEARD; i++)
        e[i] = (bridge_edit_t){ BRIDGE_EDIT_ATTACH, plan_find_type(w.h.w,
            "pb:T0"), ids[i], &VALUE };
    ok = ok && !bridge_write(w.h.w, two.identity, e, EXACT_HEARD);
    for (uint32_t i = 0; ok && i < 3; i++)
        ok = !bridge_run_phase(w.h.w, "update");
    ok = ok && plan_count_text("ran") == 6
        && !plan_count_text("strange memory");
    plan_close(&w);
    return (ok || refuse(t, "the rows of access after a find"));
}

static void set_terms(host_t *h, void *)
{
    h->cfg.budget.systems = 1;
    h->cfg.budget.terms = 2;
}

/* The only observer of the budget has all the terms that one can have. */
static bool try_terms(rules_try_t *t)
{
    const plan_module_t one = { .identity = ME, .file = "planned" };
    static const uint32_t VALUE = 7;
    plan_world_t w = { .set = set_terms };
    bridge_edit_t e[2];
    uint64_t id = 0;
    plan_t p = {};
    bool ok;

    plan_add(&p, "t 1 1 4 4 pa:T0 { uint32_t v; }");
    plan_add(&p, "t 1 1 4 4 pa:T1 { uint32_t v; }");
    plan_add(&p, "o %u 0.1.1,1.1.1 - - -", (uint32_t)BRIDGE_ON_LEAVE);
    ok = !plan_open(&w) && !plan_load(&w, &p, &one)
        && !bridge_spawn(w.h.w, ME, &id, 1);
    for (uint32_t i = 0; ok && i < 2; i++)
        e[i] = (bridge_edit_t){ BRIDGE_EDIT_ATTACH, plan_find_type(w.h.w,
            i ? "pa:T1" : "pa:T0"), id, &VALUE };
    ok = ok && !bridge_write(w.h.w, ME, e, 2);
    e[0].kind = BRIDGE_EDIT_DETACH;
    ok = ok && !bridge_write(w.h.w, ME, e, 1)
        && !bridge_run_phase(w.h.w, "update")
        && plan_count_text("removed a") == 1;
    plan_close(&w);
    return (ok || refuse(t, "an observer with all terms of the budget"));
}

static void set_ids(host_t *h, void *ud)
{
    const exact_ids_t *x = ud;

    h->cfg.budget.entities = x->entities;
    h->cfg.budget.direct_indexed = x->direct;
    h->cfg.budget.references = 1;
    h->cfg.track_changes = BRIDGE_TRUE;
}

/*
** Each id of the budget is an entity with a direct-indexed value that has a
** list, and the singleton names the last one. An actor asks for more room in
** the list of the first id after all of them.
*/
static bool open_ids(exact_ids_t *x, uint32_t policy)
{
    const plan_module_t one = { .identity = ME, .file = "planned",
        .spawns = x->entities - 1 };
    static const uint32_t VALUE[5] = {};
    plan_t p = {};
    bool ok;

    plan_add(&p, "p %u", policy);
    plan_add(&p, "t %u %u 20 4 pa:Row %s", 1 + 128 * EXACT_LAYOUT,
        (uint32_t)BRIDGE_DIRECT_INDEXED, PLAYED[EXACT_LAYOUT].desc);
    plan_add(&p, "t 1 %u 8 8 pa:One { bridge_ref_clear_t a; }",
        (uint32_t)BRIDGE_SINGLETON);
    plan_add(&p, "a %u 0", (uint32_t)BRIDGE_RUN_SHARED);
    plan_add(&p, "i 1,%u", x->entities);
    plan_add(&p, "c 0 1 %u,1,0,9", (uint32_t)PLAYED_RESIZE);
    x->w = (plan_world_t){ .set = set_ids, .ud = x };
    ok = !plan_open(&x->w) && !plan_load(&x->w, &p, &one)
        && !bridge_spawn(x->w.h.w, ME, x->ids, x->entities - 1);
    x->row = ok ? plan_find_type(x->w.h.w, "pa:Row") : 0;
    for (uint32_t i = 0; ok && i < x->entities; i++)
        x->e[i] = (bridge_edit_t){ BRIDGE_EDIT_ATTACH, x->row, x->ids[i],
            VALUE };
    if (ok)
        x->e[x->entities - 1] = (bridge_edit_t){ BRIDGE_EDIT_ATTACH,
            plan_find_type(x->w.h.w, "pa:One"), 0,
            &x->ids[x->entities - 2] };
    return (ok && !bridge_write(x->w.h.w, ME, x->e, x->entities));
}

/* The reload gives another layout to the value of each entity, and to both. */
static bool move_all(exact_ids_t *x)
{
    const plan_module_t again = { .identity = ME, .file = "planned",
        .spawns = x->entities - 1, .reload = true };
    plan_t p = {};

    plan_add(&p, "t 1 %u 24 4 pa:Row { struct { bridge_items_t head; "
        "uint16_t items[3]; } l; uint32_t b; uint32_t c; }",
        (uint32_t)BRIDGE_DIRECT_INDEXED);
    plan_add(&p, "t 1 %u 16 8 pa:One { bridge_ref_clear_t a; uint64_t b; }",
        (uint32_t)BRIDGE_SINGLETON);
    return (!plan_load(&x->w, &p, &again));
}

/*
** The entity index is full, and its count is a multiple of 64. Each value goes
** when its module does, or when the reload moves it.
*/
static bool try_ids(rules_rng_t *r, bool moves, rules_try_t *t)
{
    static exact_ids_t x;
    bool ok;

    x.entities = EXACT_IDS * (1 + rules_below(r, 8));
    x.direct = 1 + moves;
    ok = open_ids(&x, moves ? 1 + rules_below(r, 3)
        : (uint32_t)BRIDGE_DELETE)
        && !bridge_run_phase(x.w.h.w, "update") && (!moves || move_all(&x))
        && !bridge_unload(x.w.h.w, ME);
    plan_close(&x.w);
    return (ok || refuse(t, "a world with all of its entities in use"));
}

static void set_page(bridge_module_config_t *cfg, void *ud)
{
    const uint32_t need = *(const uint32_t *)ud;

    cfg->log_ring = 1024;
    cfg->spans = need ? need : 8;
    cfg->scratch = EXACT_PAGE - BRIDGE_HEADER_SPLIT - 1024 - cfg->spans;
}

static int load_spans(uint32_t *need, rules_try_t *)
{
    const plan_module_t one = { .identity = ME, .file = "planned",
        .state = set_page, .ud = need };
    plan_world_t w = {};
    const char *at;
    plan_t p = {};
    int rc = -1;

    for (uint32_t i = 0; i < EXACT_TYPES; i++)
        plan_add(&p, "t 1 1 4 4 pa:T%u { uint32_t v; }", i);
    plan_add(&p, "s update 0.1.%u,1.1.%u - -", (uint32_t)BRIDGE_AND,
        (uint32_t)BRIDGE_NOT);
    if (!plan_open(&w))
        rc = plan_load(&w, &p, &one);
    at = strstr(plan_heard.error, "with its queries is ");
    if (at)
        *need = (uint32_t)strtoul(at + strlen("with its queries is "),
            nullptr, 10);
    plan_close(&w);
    return (rc);
}

/*
** The spans of a module have exactly the bytes that it needs, and they end at
** the end of its private memory. Its last system has a term of BRIDGE_NOT. A
** refusal has the bytes of the slots until its call, so a load with them comes to
** a later call.
*/
static bool try_spans(rules_try_t *t)
{
    uint32_t need = 0;
    uint32_t was;
    int rc;

    do {
        was = need;
        rc = load_spans(&need, t);
    } while (rc == 1 && need > was && need % 8 == 0);
    return ((!rc && was) || refuse(t, "spans with no byte to spare"));
}

bool kept_exact(rules_rng_t *r, rules_try_t *t)
{
    return (try_order(false, t) && try_order(true, t) && try_systems(t)
        && try_most(t) && try_texts(r, t) && try_tables(t) && try_access(t)
        && try_terms(t) && try_ids(r, false, t) && try_ids(r, true, t)
        && try_spans(t));
}
