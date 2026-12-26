/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>
#include <stdlib.h>
#include <string.h>

#include "rules_kept.h"

/*
** A module holds a component with a number, a list and a string, and rows of
** it whose items lie in the row or in a block. A reload then changes 1 thing
** of the component. It is refused if a list or a string would go or change,
** and the rows are as they were. Else each row keeps its number, its items
** and its string: docs/extern/bridge_schema.h.md. The unload after it leaves
** no block in the heap.
*/
constexpr uint32_t RELISTED_TRIES = 8;
constexpr uint32_t RELISTED_IDS = 3;
constexpr uint32_t RELISTED_ITEMS = 5;
constexpr uint32_t RELISTED_FIELDS = 5;
constexpr uint32_t RELISTED_BYTES = 256;
constexpr char RELISTED_ME[] = "pa:one@0.1.0";
constexpr char RELISTED_TYPE[] = "pa:Bag";

enum relisted_field : uint32_t { R_NUMBER, R_ITEMS, R_NAME, R_PLAIN,
    R_ADDED, R_NONE };
enum relisted_change : uint32_t { C_SAME, C_ADD, C_ORDER, C_ROOM, C_ITEM,
    C_NO_ITEMS, C_NO_NAME, C_FLAT, C_CHANGES };

typedef struct {
    const char *name;
    uint32_t size;
} relisted_item_t;

static const relisted_item_t ITEMS[RELISTED_ITEMS] = { { "uint32_t", 4 },
    { "int32_t", 4 }, { "double", 8 }, { "P", 4 }, { "Q", 4 } };

typedef struct {
    enum relisted_field f[RELISTED_FIELDS];
    uint32_t n;
    uint32_t item;
    uint32_t room;
    uint32_t at[R_NONE];
    uint32_t size;
    uint32_t align;
    char desc[200];
} relisted_bag_t;

typedef struct {
    relisted_bag_t old;
    relisted_bag_t now;
    enum relisted_change change;
    uint64_t ids[RELISTED_IDS];
    uint32_t number[RELISTED_IDS];
    uint32_t count[RELISTED_IDS];
    uint8_t items[RELISTED_IDS][RELISTED_BYTES];
    uint32_t len[RELISTED_IDS];
    char name[RELISTED_IDS][16];
    char refusal[160];
} relisted_t;

static void lay_field(relisted_bag_t *b, enum relisted_field f, char *text,
    size_t room)
{
    static const char *const NAMES[R_NONE] = { "n", "items", "name", "items",
        "z" };
    const relisted_item_t *i = &ITEMS[b->item];
    uint32_t size = f == R_NAME ? 8 : 4;
    uint32_t align = 4;

    if (f == R_ITEMS) {
        size = (8 + b->room * i->size + i->size - 1) / i->size * i->size;
        align = i->size;
        snprintf(text, room, "struct { bridge_items_t head; %s items[%u]; } "
            "items; ", i->name, b->room);
    } else
        snprintf(text, room, "%s %s; ", f == R_NAME ? "bridge_text_t"
            : "uint32_t", NAMES[f]);
    b->size = (b->size + align - 1) / align * align;
    b->at[f] = b->size;
    b->size += size;
    b->align = align > b->align ? align : b->align;
}

static void lay(relisted_bag_t *b)
{
    size_t used = (size_t)snprintf(b->desc, sizeof(b->desc), "{ ");

    b->size = 0;
    b->align = 1;
    for (uint32_t i = 0; i < b->n; i++) {
        lay_field(b, b->f[i], b->desc + used, sizeof(b->desc) - used);
        used += strlen(b->desc + used);
    }
    snprintf(b->desc + used, sizeof(b->desc) - used, "}");
    b->size = (b->size + b->align - 1) / b->align * b->align;
}

static void shuffle(relisted_bag_t *b, rules_rng_t *r)
{
    enum relisted_field keep;
    uint32_t k;

    for (uint32_t i = b->n; i > 1; i--) {
        k = rules_below(r, i);
        keep = b->f[i - 1];
        b->f[i - 1] = b->f[k];
        b->f[k] = keep;
    }
}

/* Takes the field f away, or puts another one in its place. */
static void replace(relisted_bag_t *b, enum relisted_field f,
    enum relisted_field with)
{
    uint32_t n = 0;

    for (uint32_t i = 0; i < b->n; i++) {
        if (b->f[i] == f && with == R_NONE)
            continue;
        b->f[n++] = b->f[i] == f ? with : b->f[i];
    }
    b->n = n;
}

static void change(relisted_t *x, rules_rng_t *r)
{
    relisted_bag_t *b = &x->now;
    const char *lost = "is a list or a string, and a reload keeps each one "
        "that a type had";
    const char *other = "is a list whose items or room are not as they were";

    *b = x->old;
    x->refusal[0] = '\0';
    if (x->change == C_ADD)
        b->f[b->n++] = R_ADDED;
    if (x->change == C_ADD || x->change == C_ORDER)
        shuffle(b, r);
    if (x->change == C_ROOM)
        b->room = 1 + (b->room + rules_below(r, 3)) % 4;
    if (x->change == C_ITEM)
        b->item = (b->item + 1 + rules_below(r, RELISTED_ITEMS - 1))
            % RELISTED_ITEMS;
    if (x->change == C_NO_ITEMS || x->change == C_FLAT)
        replace(b, R_ITEMS, x->change == C_FLAT ? R_PLAIN : R_NONE);
    if (x->change == C_NO_NAME)
        replace(b, R_NAME, R_NONE);
    lay(b);
    if (x->change >= C_ROOM)
        snprintf(x->refusal, sizeof(x->refusal), "field '%s.%s' %s",
            RELISTED_TYPE, x->change == C_NO_NAME ? "name" : "items",
            x->change == C_NO_ITEMS || x->change == C_NO_NAME ? lost
            : other);
}

static void draw(relisted_t *x, rules_rng_t *r)
{
    relisted_bag_t *b = &x->old;

    *x = (relisted_t){ .old = { .f = { R_NUMBER, R_ITEMS, R_NAME }, .n = 3 },
        .change = rules_below(r, C_CHANGES) };
    b->item = rules_below(r, RELISTED_ITEMS);
    b->room = 1 + rules_below(r, 4);
    shuffle(b, r);
    lay(b);
    change(x, r);
    for (uint32_t i = 0; i < RELISTED_IDS; i++) {
        x->number[i] = rules_below(r, UINT32_MAX);
        x->count[i] = rules_below(r, b->room + 4);
        x->len[i] = x->count[i] * ITEMS[b->item].size;
        for (uint32_t k = 0; k < x->len[i]; k++)
            x->items[i][k] = (uint8_t)rules_below(r, 256);
        snprintf(x->name[i], sizeof(x->name[i]), "%.*s", (int)rules_below(r,
            15), "abcdefghijklmno");
    }
}

static bool put(plan_world_t *w, relisted_t *x)
{
    alignas(8) uint8_t v[RELISTED_IDS][RELISTED_BYTES] = {};
    const relisted_bag_t *b = &x->old;
    const uint32_t end = (b->size + 7u) & ~7u;
    const uint32_t type = plan_find_type(w->h.w, RELISTED_TYPE);
    bridge_edit_t e[RELISTED_IDS];
    bridge_items_t head;

    if (bridge_spawn(w->h.w, RELISTED_ME, x->ids, RELISTED_IDS))
        return (false);
    for (uint32_t i = 0; i < RELISTED_IDS; i++) {
        memcpy(v[i] + b->at[R_NUMBER], &x->number[i], 4);
        head = (bridge_items_t){ x->count[i] ? end : 0, x->count[i] };
        memcpy(v[i] + b->at[R_ITEMS], &head, sizeof(head));
        memcpy(v[i] + end, x->items[i], x->len[i]);
        head.at = x->name[i][0] ? end + ((x->len[i] + 7u) & ~7u) : 0;
        head.count = (uint32_t)strlen(x->name[i]);
        memcpy(v[i] + b->at[R_NAME], &head, sizeof(head));
        memcpy(v[i] + end + ((x->len[i] + 7u) & ~7u), x->name[i],
            head.count);
        e[i] = (bridge_edit_t){ BRIDGE_EDIT_ATTACH, type, x->ids[i], v[i] };
    }
    return (!bridge_write(w->h.w, RELISTED_ME, e, RELISTED_IDS));
}

static bool has_list(plan_world_t *w, uint64_t id, uint32_t at,
    const void *is, uint32_t len, uint32_t count)
{
    const void *got = nullptr;
    const int64_t n = bridge_read_list(w->h.w, (bridge_list_ref_t){ id,
        plan_find_type(w->h.w, RELISTED_TYPE), at }, &got, nullptr);

    return ((n > 0 ? n : 0) == (int64_t)count && (!count || !memcmp(got, is,
        len)));
}

/* Each row has its number, its items and its string at the places of b. */
static bool judge_rows(plan_world_t *w, const relisted_t *x,
    const relisted_bag_t *b, rules_try_t *t)
{
    alignas(8) uint8_t row[RELISTED_BYTES];
    const uint32_t type = plan_find_type(w->h.w, RELISTED_TYPE);

    for (uint32_t i = 0; i < RELISTED_IDS; i++) {
        if (bridge_read_value(w->h.w, x->ids[i], type, (bridge_buffer_t){
            row, sizeof(row) }) != 1 || memcmp(row + b->at[R_NUMBER],
                &x->number[i], 4))
            return (kept_fail(t, "'%s' to '%s': row %u lost its number",
                x->old.desc, x->now.desc, i));
        if (!has_list(w, x->ids[i], b->at[R_ITEMS], x->items[i], x->len[i],
            x->count[i]))
            return (kept_fail(t, "'%s' to '%s': row %u lost its %u items",
                x->old.desc, x->now.desc, i, x->count[i]));
        if (!has_list(w, x->ids[i], b->at[R_NAME], x->name[i], (uint32_t)
            strlen(x->name[i]), (uint32_t)strlen(x->name[i])))
            return (kept_fail(t, "'%s' to '%s': row %u lost its string '%s'",
                x->old.desc, x->now.desc, i, x->name[i]));
    }
    return (true);
}

static int load(plan_world_t *w, const relisted_bag_t *b, bool reload)
{
    const plan_module_t m = { .identity = RELISTED_ME, .file = "planned",
        .guarded = true, .reload = reload };
    plan_t p = {};

    plan_add(&p, "t 1 1 4 4 pa:P { uint32_t x; }");
    plan_add(&p, "t 1 1 4 4 pa:Q { uint32_t x; }");
    plan_add(&p, "t 1 1 %u %u %s %s", b->size, b->align, RELISTED_TYPE,
        b->desc);
    plan_add(&p, "y pa:P");
    return (plan_load(w, &p, &m));
}

/* Each block is one of the type that the rows have now, or an apply fails. */
static bool retake(const plan_world_t *w, rules_try_t *t)
{
    const rules_bytes_t b = rules_take(w->h.w, -1);
    const bool ok = b.len > 0 && !bridge_apply_image(w->h.w, b.at,
        (uint64_t)b.len);

    free(b.at);
    return (ok || kept_fail(t, "after a reload, the world does not take its "
        "own image: %s", plan_heard.error));
}

/* An entity comes with a row of pa:P and goes, so its table is empty. */
static bool leave_empty(const plan_world_t *w)
{
    static const uint32_t zero;
    bridge_edit_t e = { BRIDGE_EDIT_ATTACH, plan_find_type(w->h.w, "pa:P"),
        0, &zero };

    if (bridge_spawn(w->h.w, RELISTED_ME, &e.id, 1)
        || bridge_write(w->h.w, RELISTED_ME, &e, 1))
        return (false);
    e = (bridge_edit_t){ BRIDGE_EDIT_DESTROY, 0, e.id, nullptr };
    return (!bridge_write(w->h.w, RELISTED_ME, &e, 1));
}

/*
** A reload that removes a type frees each empty table, and a refused one
** frees none: docs/extern/bridge.h.md, *The empty tables*.
*/
static bool judge_empty(const plan_world_t *w, const relisted_t *x,
    rules_try_t *t)
{
    bridge_table_row_t rows[8];
    const int n = bridge_list_tables(w->h.w, rows, 8);
    int empty = 0;

    for (int i = 0; i < n && i < 8; i++)
        empty += !rows[i].rows;
    if (x->change == C_SAME || x->change == C_ORDER)
        return (true);
    return (empty == (x->change != C_ADD) || kept_fail(t, "'%s' to '%s': %d "
        "empty tables after the reload", x->old.desc, x->now.desc, empty));
}

static bool run_trial(plan_world_t *w, relisted_t *x, rules_try_t *t)
{
    bridge_budget_t now = {};
    int refused;

    if (load(w, &x->old, false) || !put(w, x) || !leave_empty(w))
        return (kept_fail(t, "'%s': no rows: %s", x->old.desc,
            plan_heard.error));
    if (!judge_rows(w, x, &x->old, t))
        return (false);
    plan_forget();
    refused = load(w, &x->now, true);
    if (!refused != !x->refusal[0] || (refused && !plan_said(x->refusal)))
        return (kept_fail(t, "'%s' to '%s': the reload gives %d and says "
            "'%s', and the rule says '%s'", x->old.desc, x->now.desc,
            refused, plan_heard.error, x->refusal));
    if (plan_count_said("acts", RELISTED_ME) != !refused)
        return (kept_fail(t, "'%s' to '%s': the reload gives %d, and the "
            "module acts %u times after the type", x->old.desc, x->now.desc,
            refused, plan_count_said("acts", RELISTED_ME)));
    if (!judge_rows(w, x, refused ? &x->old : &x->now, t) || !judge_empty(w, x, t)
        || !retake(w, t))
        return (false);
    if (bridge_unload(w->h.w, RELISTED_ME))
        return (kept_fail(t, "the unload: %s", plan_heard.error));
    bridge_usage(w->h.w, &now, nullptr);
    return (!now.heap || kept_fail(t, "'%s' to '%s': the heap ends at %lld "
        "after the unload", x->old.desc, x->now.desc, (long long)now.heap));
}

static void keep_empty(host_t *h, void *ud)
{
    (void)ud;
    h->cfg.table_keep = 1000;
}

/* The flag lossy claims that a reload may lose or change a list. */
bool rules_relisted(rules_try_t *t)
{
    static relisted_t x;
    static plan_world_t w;
    rules_rng_t r = { t->seed * 0x9e3779b97f4a7c15ull + 101 };
    bool ok;

    w = (plan_world_t){ .set = keep_empty, .wide = true };
    ok = !plan_open(&w) || kept_fail(t, "no world: %s", plan_heard.error);
    for (uint32_t i = 0; ok && i < RELISTED_TRIES; i++) {
        draw(&x, &r);
        if (t->flag && !strcmp(t->flag, "lossy"))
            x.refusal[0] = '\0';
        ok = run_trial(&w, &x, t);
    }
    plan_close(&w);
    printf("relisted: seed %llu: %u reloads\n", (unsigned long long)t->seed,
        RELISTED_TRIES);
    return (ok);
}
