/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "rules_inputs.h"
#include "rules_relisted.h"

constexpr uint32_t BAG_BYTES = 1 << 14;
constexpr uint32_t BAG_HEAP = 1 << 14;
constexpr char BAG_ME[] = "pa:one@0.1.0";

/* What a draw can reach. The storage layouts of a new list come first. */
enum bag_way : uint32_t { W_TABLE, W_SPARSE, W_TOGGLE, W_DIRECT, W_SINGLE,
    W_HUSK, W_FULL, W_OFF, W_COLUMNS, W_LOST, W_OTHER, W_DEEP, W_LOSES,
    W_ACCEPTS, W_ITEM, W_BACK, W_ARRAY, W_BOTH, W_WAYS };

static uint32_t get_size(uint32_t of)
{
    return (of == BAG_WIDE ? 8 : 4);
}

static void state_field(const bag_field_t *f, char *text, size_t room)
{
    static const char *const OF[BAG_ALL] = { "T0", "T1", "T2", "T3",
        "uint32_t", "uint64_t", "E" };

    if (f->form == B_LIST)
        (void)snprintf(text, room, " struct { bridge_items_t head; %s "
            "items[%u]; } f%u;", OF[f->of], f->count, f->name);
    else if (f->form == B_ONE)
        (void)snprintf(text, room, " %s f%u;", OF[f->of], f->name);
    else
        (void)snprintf(text, room, " %s f%u[%u];", f->form == B_TEXTS
            ? "bridge_text_t" : OF[f->of], f->name, f->count);
}

static void state(const bags_t *x, const bag_version_t *v, plan_t *p)
{
    static const char *const MORE[4] = { "", ", B = 2", ", B = 2, C = 4",
        ", B = 2, C = 4, D = 8" };

    plan_add(p, "t %u %u 4 4 pa:E uint32_t { A = 1%s }", BRIDGE_ENUM,
        v->storage[BAG_TYPES], MORE[v->constants - 1]);
    for (uint32_t k = 0; k < BAG_TYPES; k++) {
        char text[PLAN_LINE] = "";
        uint32_t align;
        const uint32_t size = bag_measure(v, k, &align);

        for (uint32_t i = 0; i < v->t[k].count; i++)
            state_field(&v->t[k].f[i], text + strlen(text), sizeof(text)
                - strlen(text));
        plan_add(p, "t %u %u %u %u %s {%s }", x->keeps[k] ? 9 : 1,
            v->storage[k], size, align, BAG_NAMES[k], text);
    }
    plan_add(p, "t 1 1 12 4 pa:Fill { struct { bridge_items_t head; "
        "uint32_t items[1]; } v; }");
    plan_add(p, "s update - - -");
}

static int load(bags_t *x, const bag_version_t *v, bool reload)
{
    static const char *lost[BAG_LOSSES];
    const plan_module_t m = { .identity = BAG_ME, .file = "planned",
        .guarded = true, .reload = reload, .spawns = 32, .failures = 64,
        .losses = lost, .loss_count = reload ? x->loss_count : 0 };
    plan_t p = {};

    for (uint32_t i = 0; i < x->loss_count; i++)
        lost[i] = x->losses[i];
    state(x, v, &p);
    return (plan_load(&x->w, &p, &m));
}

static uint64_t get_id(const bags_t *x, uint32_t k, uint32_t e)
{
    return (x->v[x->now].storage[k] == BRIDGE_SINGLETON ? 0 : x->ids[e]);
}

/*
** Whether a read of row e of type k may answer so. All rows of a singleton are
** the one that is there. An entity with no row at all can be dead.
*/
static bool is_answer(const bags_t *x, uint32_t k, uint32_t e, int answer)
{
    bool there = x->has[k][e];

    for (uint32_t i = 0; i < BAG_IDS && !get_id(x, k, e); i++)
        there |= x->has[k][i];
    if (there)
        return (answer == (x->off[k][e] ? BRIDGE_READ_OFF : 1));
    return (!answer || answer == BRIDGE_READ_DEAD);
}

/* A leaf that 1 version since the write did not have is 0 or empty. */
static bool is_known(const bags_t *x, uint32_t k, uint32_t e,
    const bag_leaf_t *leaf)
{
    static bag_leaves_t l;

    for (uint32_t i = x->since[k][e]; i < x->now; i++) {
        bag_walk(&x->v[i], k, &l);
        if (!bag_find(&l, leaf))
            return (false);
    }
    return (true);
}

/* Writes a word, or the words of 1 item, whose padding stays 0. */
static void put_words(const bags_t *x, const bag_leaf_t *leaf, uint32_t seed,
    uint8_t *out)
{
    static bag_leaves_t l;

    bag_walk(&x->v[x->now], leaf->of, &l);
    for (uint32_t i = 0; i < l.count; i++) {
        const uint64_t word = bag_mix(seed, l.l[i].path ^ leaf->path)
            | (uint64_t)leaf->of << 32;

        memcpy(out + l.l[i].at, l.l[i].of == BAG_ENUM ? (uint64_t[]){ 1 }
            : &word, get_size(l.l[i].of));
    }
}

/* The items of a list leaf of a row, and how many bytes they are. */
static uint32_t put_items(const bags_t *x, const bag_leaf_t *leaf,
    uint32_t seed, uint8_t *out, uint32_t *count)
{
    uint32_t align;
    const uint32_t size = leaf->form == B_TEXTS ? 1 : bag_measure(
        &x->v[x->now], leaf->of, &align);

    *count = bag_mix(seed, leaf->path) % (leaf->form == B_TEXTS ? 12
        : leaf->count + 3);
    memset(out, 0, (size_t)*count * size);
    for (uint32_t i = 0; i < *count; i++)
        if (leaf->form == B_TEXTS)
            out[i] = (uint8_t)('a' + bag_mix(seed + i, leaf->path) % 26);
        else
            put_words(x, leaf, seed + i, out + i * size);
    return (*count * size);
}

/* Writes a whole row of the version of now. */
static bool put_row(bags_t *x, uint32_t k, uint32_t e, rules_rng_t *r)
{
    alignas(8) static uint8_t v[BAG_BYTES];
    static bag_leaves_t l;
    const bridge_edit_t edit = { BRIDGE_EDIT_ATTACH, plan_find_type(x->w.h.w,
        BAG_NAMES[k]), get_id(x, k, e), v };
    const uint32_t seed = rules_below(r, UINT32_MAX);
    uint32_t align;
    uint32_t end = (bag_measure(&x->v[x->now], k, &align) + 7) & ~7u;

    memset(v, 0, end);
    bag_walk(&x->v[x->now], k, &l);
    for (uint32_t i = 0; i < l.count; i++) {
        const bag_leaf_t *leaf = &l.l[i];
        bridge_items_t head = {};
        uint32_t len;

        if (leaf->form < B_LIST) {
            put_words(x, leaf, seed, v + leaf->at);
            continue;
        }
        len = put_items(x, leaf, seed, v + end, &head.count);
        head.at = head.count ? end : 0;
        memcpy(v + leaf->at, &head, sizeof(head));
        end = (end + len + 7) & ~7u;
    }
    x->seeds[k][e] = seed;
    x->since[k][e] = x->now;
    return (!bridge_write(x->w.h.w, BAG_ME, &edit, 1));
}

/*
** The rows of the start. The entity 1 goes, and leaves a husk if a type of it
** stays. The entity 2 can be off. With few columns, a row can find no place.
*/
static bool give(bags_t *x, rules_rng_t *r)
{
    static const uint32_t off;
    bridge_edit_t edit = { BRIDGE_EDIT_DESTROY, 0, 0, &off };
    const bool goes = rules_below(r, 2);
    bool ok = !bridge_spawn(x->w.h.w, BAG_ME, x->ids, BAG_IDS);

    for (uint32_t i = 0; ok && i < BAG_TYPES * BAG_IDS; i++) {
        const uint32_t k = i / BAG_IDS;
        const uint32_t e = i % BAG_IDS;

        x->has[k][e] = !e || (!x->lone[k] && rules_below(r, 4));
        x->off[k][e] = e == 2 && x->has[k][e] && x->v[0].storage[k]
            == BRIDGE_TOGGLE;
        ok = !x->has[k][e] || (put_row(x, k, e, r) && bridge_read_value(
            x->w.h.w, x->ids[e], plan_find_type(x->w.h.w, BAG_NAMES[k]),
            (bridge_buffer_t){}) == 1);
        if (!ok || !x->off[k][e])
            continue;
        edit = (bridge_edit_t){ BRIDGE_EDIT_TOGGLE, plan_find_type(x->w.h.w,
            BAG_NAMES[k]), x->ids[e], &off };
        ok = !bridge_write(x->w.h.w, BAG_ME, &edit, 1);
    }
    edit = (bridge_edit_t){ BRIDGE_EDIT_DESTROY, 0, x->ids[1], nullptr };
    if (ok && goes)
        ok = !bridge_write(x->w.h.w, BAG_ME, &edit, 1);
    for (uint32_t k = 0; ok && goes && k < BAG_TYPES; k++)
        x->has[k][1] = x->has[k][1] && x->keeps[k];

    return (ok);
}

/* Lists of ever fewer items take the heap, until not even 2 items fit. */
static bool fill(bags_t *x)
{
    static uint32_t v[4 + BAG_HEAP / 4];
    bridge_edit_t e = { BRIDGE_EDIT_ATTACH, plan_find_type(x->w.h.w,
        "pa:Fill"), 0, v };
    uint32_t n = BAG_HEAP / 8;
    bool ok = true;

    while (ok && n >= 2) {
        bridge_budget_t was = {};
        bridge_budget_t is = {};

        v[0] = 16;
        v[1] = n;
        ok = !bridge_usage(x->w.h.w, &was, nullptr)
            && !bridge_spawn(x->w.h.w, BAG_ME, &e.id, 1)
            && !bridge_write(x->w.h.w, BAG_ME, &e, 1)
            && !bridge_usage(x->w.h.w, &is, nullptr);
        n = was.heap == is.heap ? n / 2 : n;
    }
    return (ok);
}

/* A list has its items, and room for as many as its field has or as it holds. */
static bool judge_list(const bags_t *x, uint32_t k, uint32_t e,
    const bag_leaf_t *leaf)
{
    alignas(8) static uint8_t want[BAG_BYTES];
    const uint32_t least = leaf->form == B_LIST ? leaf->count : 0;
    const void *got = nullptr;
    uint32_t room = 0;
    uint32_t count = 0;
    uint32_t len = 0;
    int64_t n;

    if (is_known(x, k, e, leaf))
        len = put_items(x, leaf, x->seeds[k][e], want, &count);
    n = bridge_read_list(x->w.h.w, (bridge_list_ref_t){ get_id(x, k, e),
        plan_find_type(x->w.h.w, BAG_NAMES[k]), leaf->at }, &got, &room);
    return (n == count && room == (count > least ? count : least)
        && (!count || !memcmp(got, want, len)));
}

/* No entity but those of the model has a type of a table or of a set. */
static bool judge_count(const bags_t *x, uint32_t k)
{
    const bridge_system_term_t term = { .type = plan_find_type(x->w.h.w,
        BAG_NAMES[k]), .access = BRIDGE_READ, .oper = BRIDGE_AND };
    const bridge_match_t query = { &term, 1, 0 };
    uint64_t ids[BAG_IDS + 1];
    int64_t count = 0;

    if (x->v[x->now].storage[k] > BRIDGE_TOGGLE)
        return (true);
    for (uint32_t e = 0; e < BAG_IDS; e++)
        count += x->has[k][e];
    return (bridge_match(x->w.h.w, &query, ids, BAG_IDS + 1) == count);
}

/* Each leaf of each row has its value at its place of the version of now. */
static bool judge(const bags_t *x, const char *when, rules_try_t *t)
{
    static bag_leaves_t l;
    alignas(8) uint8_t v[BAG_SIZE];

    for (uint32_t i = 0; i < BAG_TYPES * BAG_IDS; i++) {
        const uint32_t k = i / BAG_IDS;
        const uint32_t e = i % BAG_IDS;
        bool ok = is_answer(x, k, e, bridge_read_value(x->w.h.w, get_id(x, k,
            e), plan_find_type(x->w.h.w, BAG_NAMES[k]), (bridge_buffer_t){ v,
            sizeof(v) }));

        ok = ok && judge_count(x, k);
        bag_walk(&x->v[x->now], k, &l);
        for (uint32_t n = 0; ok && x->has[k][e] && n < l.count; n++) {
            const bag_leaf_t *leaf = &l.l[n];
            uint8_t want[8] = {};

            if (leaf->form < B_LIST && is_known(x, k, e, leaf))
                put_words(x, leaf, x->seeds[k][e], want);
            ok = leaf->form < B_LIST ? !memcmp(v + leaf->at, want,
                get_size(leaf->of)) : judge_list(x, k, e, leaf);
        }
        if (!ok)
            return (kept_fail(t, "%s %u, row %u of %s has another leaf", when,
                x->now, e, BAG_NAMES[k]));
    }
    return (true);
}

/* Whether a struct or the enum is another type now, with the same values. */
static bool has_moved(const bag_version_t *was, const bag_version_t *is,
    uint32_t of)
{
    const uint32_t k = of < BAG_TYPES ? of : BAG_TYPES;

    return (was->storage[k] != is->storage[k] || (of == BAG_ENUM
        && was->constants != is->constants));
}

/* The new lists of a reload that is taken, and the lists whose items move. */
static void count_lists(const bags_t *x, uint32_t ways[W_WAYS])
{
    static bag_leaves_t l[2];
    const bag_version_t *was = &x->v[x->now - 1];
    const bag_version_t *is = &x->v[x->now];

    for (uint32_t k = 0; k < BAG_TYPES; k++) {
        bag_walk(was, k, &l[0]);
        bag_walk(is, k, &l[1]);
        for (uint32_t i = 0; i < l[1].count; i++) {
            const bag_leaf_t *leaf = &l[1].l[i];
            const bool fresh = !bag_find(&l[0], leaf);

            if (leaf->form < B_LIST)
                continue;
            ways[W_ITEM] += !fresh && leaf->of != BAG_WORD
                && leaf->of != BAG_WIDE && has_moved(was, is, leaf->of);
            ways[is->storage[k] - 1] += fresh;
            ways[W_HUSK] += fresh && x->has[k][1] && x->keeps[k];
            ways[W_FULL] += fresh && x->full;
            ways[W_OFF] += fresh && x->off[k][2];
        }
    }
}

/* Whether the record gives a cause of the draw, or lacks columns for a list. */
static bool is_said(const bags_t *x, uint32_t ways[W_WAYS])
{
    const char *const WHY[4] = { "a reload keeps each one that a type had",
        "is a list whose items or room are not as they were",
        "holds a list whose items hold a string, a list or a reference",
        x->lacks };
    bool said = false;

    for (uint32_t i = 0; i < 4; i++)
        if (x->why >> i & 1 && plan_said(WHY[i])) {
            ways[W_LOST + i]++;
            ways[W_ARRAY] += i == 1 && x->arrayed;
            ways[W_BOTH] += i == 3 && strstr(x->lacks, "', '");
            said = true;
        }
    if (said || !x->columns || !plan_said("[budget] columns of "))
        return (said);
    ways[W_COLUMNS]++;
    return (true);
}

static bool reload(bags_t *x, bool calm, uint32_t ways[W_WAYS],
    rules_try_t *t)
{
    int got;

    plan_forget();
    inputs_be_calm(calm);
    got = load(x, &x->v[x->now + 1], true);
    inputs_be_calm(false);
    if (got ? !is_said(x, ways) : x->why != 0)
        return (kept_fail(t, "a reload whose causes of a refusal are %u gives "
            "%d: %s", x->why, got, plan_heard.error));
    x->now += !got;
    if (!got)
        count_lists(x, ways);
    ways[W_ACCEPTS] += !got && x->loss_count;
    return (judge(x, got ? "after a refusal at version" : "at version", t)
        && (calm || kept_carry(&x->w, &x->w, -1, t)));
}

/* A new row in the place of each one that is not off and no husk. */
static bool renew(bags_t *x, rules_rng_t *r, rules_try_t *t)
{
    for (uint32_t k = 0; k < BAG_TYPES; k++)
        for (uint32_t e = 0; e < BAG_IDS; e += 2)
            if (x->has[k][e] && !x->off[k][e] && !put_row(x, k, e, r))
                return (kept_fail(t, "no row at version %u: %s", x->now,
                    plan_heard.error));
    return (judge(x, "after a write at version", t));
}

static void set(host_t *h, void *ud)
{
    const bags_t *x = ud;

    h->cfg.budget.heap = BAG_HEAP;
    h->cfg.budget.columns = x->columns ? x->columns : BAG_COLUMNS;
}

static bool run(bags_t *x, rules_rng_t *r, uint32_t ways[W_WAYS],
    rules_try_t *t)
{
    bridge_budget_t used = {};
    const bool roomy = !x->full && !x->columns;
    uint32_t from = 0;

    if (load(x, &x->v[0], false) || !give(x, r) || (x->full && !fill(x)))
        return (!roomy || kept_fail(t, "no rows: %s", plan_heard.error));
    for (uint32_t i = 0; i < BAG_STEPS; i++) {
        const bool calm = x->pairs && i % 4 == 0;
        const bool back = x->pairs && i % 2 && x->now > from;

        from = x->now;
        bag_change(x, back, calm, r);
        ways[W_BACK] += back;
        if (t->flag && !strcmp(t->flag, "lossy"))
            x->why = 0;
        if (!reload(x, calm, ways, t)
            || (roomy && rules_below(r, 2) && !renew(x, r, t)))
            return (false);
    }
    if (bridge_unload(x->w.h.w, BAG_ME))
        return (kept_fail(t, "the unload: %s", plan_heard.error));
    (void)bridge_usage(x->w.h.w, &used, nullptr);
    return ((!used.heap && !used.types) || kept_fail(t, "%u types and %lld "
        "bytes of the heap stay with no module", used.types,
        (long long)used.heap));
}

/* The flag lossy claims that a reload may lose or change each leaf. */
bool rules_relisted(rules_try_t *t)
{
    static const char *const WAYS[W_WAYS] = { "a new list in a table",
        "a new list in a sparse set", "a new list in a toggle",
        "a new list in a direct-indexed type", "a new list in a singleton",
        "a new list in a husk", "a new list with a full heap",
        "a new list in a row that is off", "lists that have no columns",
        "a list that goes", "a list with another room or other items",
        "a list whose items get a list", "a loss that the config lacks",
        "a loss that the config accepts", "a list whose items move",
        "a reload to the version before", "a list that becomes an array",
        "2 fields lost at once" };
    static uint32_t ways[W_WAYS];
    static bags_t x;
    rules_rng_t r = { t->seed * 0x9e3779b97f4a7c15ull + 101 };
    bool ok;

    x = (bags_t){ .w = { .set = set, .ud = &x, .wide = true, .roomy = true },
        .pairs = t->seed % 2, .full = !rules_below(&r, 4) };
    if (!x.full && !rules_below(&r, 3))
        x.columns = (1 << 13) + rules_below(&r, 1 << 12);
    for (uint32_t k = 0; k < BAG_TYPES; k++) {
        x.lone[k] = !rules_below(&r, 3);
        x.keeps[k] = !x.lone[k] && rules_below(&r, 2);
    }
    plan_room.leaves = true;
    bag_start(&x, &r);
    ok = plan_open(&x.w) ? kept_fail(t, "no world: %s", plan_heard.error)
        : run(&x, &r, ways, t);
    plan_close(&x.w);
    for (uint32_t i = 0; i < W_WAYS; i++)
        rules_need(WAYS[i], ways[i]);
    rules_need("a delta over 2 reloads with no take between them",
        inputs_count_calms());
    return (ok);
}
