/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>

#include "played.h"
#include "rules_kept.h"
#include "rules_spoiled.h"

/*
** An entity that has no room for all its rows stays as it was, and the barrier
** takes no room for it: docs/extern/bridge.h.md, *The tables of storage*. So
** its list keeps its items, and the next barrier takes no row for it.
*/
constexpr uint32_t LEFT_WORLDS = 12;
constexpr uint32_t LEFT_LISTS = 6;
constexpr uint32_t LEFT_IDS = 9;

static const char ME[] = "pa:one@0.1.0";
static const char *const NAMES[2] = { "pa:Row", "pa:Far" };

typedef struct {
    plan_world_t w[2];
    uint32_t words[2];
    uint64_t ids[LEFT_IDS + 1];
    int64_t len[LEFT_LISTS];
    uint64_t cells;
} left_t;

static void set_exact(host_t *h, [[maybe_unused]] void *ud)
{
    h->cfg.table_growth = 100;
}

/*
** The first frame makes entities with a list. The second one gives each a type
** more, and cuts its list to 1 item.
*/
static void state_lists(plan_t *p, uint32_t turn)
{
    char line[2][PLAN_LINE];
    size_t len[2] = {};

    plan_add(p, "t %u 1 16 8 %s { uint64_t a; bridge_text_t t; }",
        1 + 128 * 6, NAMES[0]);
    plan_add(p, "t %u 1 16 8 %s { uint64_t a; uint8_t b; }", 1 + 128 * 2,
        NAMES[1]);
    plan_add(p, "a 1 0,1");
    for (uint32_t k = 1; k <= LEFT_LISTS; k++) {
        const char *comma = k > 1 ? "," : "";

        len[0] += (size_t)snprintf(line[0] + len[0], PLAN_LINE - len[0],
            "%s%u,0,0,1,%u,%u,0,%u", comma, (uint32_t)PLAYED_SPAWN,
            (uint32_t)PLAYED_ATTACH, k, turn + k);
        len[1] += (size_t)snprintf(line[1] + len[1], PLAN_LINE - len[1],
            "%s%u,%u,1,1,%u,%u,0,1", comma, (uint32_t)PLAYED_ATTACH, k,
            (uint32_t)PLAYED_RESIZE, k);
    }
    plan_add(p, "c 0 1 %s", line[0]);
    plan_add(p, "c 0 2 %s", line[1]);
}

static int64_t read_len(const left_t *s, uint32_t k)
{
    bridge_world_t *w = s->w[0].h.w;
    const void *at;

    return (bridge_read_list(w, (bridge_list_ref_t){ s->ids[k],
        plan_find_type(w, NAMES[0]), 8 }, &at, nullptr));
}

/* Each list is cut with the new type of its entity, or not at all. */
static bool judge_lists(const left_t *s, uint32_t count, uint32_t *kept,
    rules_try_t *t)
{
    bridge_world_t *w = s->w[0].h.w;
    const uint32_t far = plan_find_type(w, NAMES[1]);

    for (uint32_t k = 0; k < count; k++) {
        const bool has = bridge_read_value(w, s->ids[k], far,
            (bridge_buffer_t){}) == 1;
        const int64_t want = has && s->len[k] > 1 ? 1 : s->len[k];

        *kept += !has && s->len[k] > 1;
        if (read_len(s, k) != want)
            return (kept_fail(t, "a list of %d items has %d, and its entity "
                "%s the type of the same barrier", (int)s->len[k],
                (int)read_len(s, k), has ? "got" : "had no room for"));
    }
    return (true);
}

static bool open_lists(left_t *s, uint64_t columns, uint32_t turn)
{
    const plan_module_t m = { .identity = ME, .file = "planned",
        .failures = BRIDGE_NO_LIMIT };
    plan_t p = {};

    s->w[0] = (plan_world_t){ .columns = columns };
    state_lists(&p, turn);
    return (!plan_open(&s->w[0]) && !plan_load(&s->w[0], &p, &m));
}

/* The least columns that hold the cells of the lists, near enough. */
static uint64_t find_cells(left_t *s)
{
    uint64_t low = 0;
    uint64_t high = 1 << 20;

    while (high - low > 16) {
        const uint64_t mid = low + (high - low) / 2u;

        if (open_lists(s, mid, 0))
            high = mid;
        else
            low = mid;
        plan_close(&s->w[0]);
    }
    return (high);
}

static bool run_lists(left_t *s, rules_rng_t *r, uint32_t *kept,
    rules_try_t *t)
{
    bridge_table_row_t rows[4];
    uint32_t count = 0;
    bool ok;

    ok = open_lists(s, s->cells + 144 + 8 * rules_below(r, 40),
        rules_below(r, 1000));
    if (ok)
        (void)bridge_run_phase(s->w[0].h.w, "update");
    for (int i = ok ? bridge_list_tables(s->w[0].h.w, rows, 4) : 0; i > 0; i--)
        for (uint32_t k = 0; k < rows[i - 1].rows && count < LEFT_LISTS; k++)
            s->ids[count++] = rows[i - 1].ids[k];
    for (uint32_t k = 0; k < count; k++)
        s->len[k] = read_len(s, k);
    if (ok)
        (void)bridge_run_phase(s->w[0].h.w, "update");
    ok = ok ? judge_lists(s, count, kept, t) : kept_fail(t, "no world of "
        "lists: %s", plan_heard.error);
    plan_close(&s->w[0]);
    return (ok);
}

static bool open_pair(left_t *s, rules_rng_t *r)
{
    const uint64_t columns = 256 + 8 * rules_below(r, 64);
    plan_module_t m = { .identity = ME, .failures = BRIDGE_NO_LIMIT };
    plan_t p = {};

    s->words[0] = 1 + rules_below(r, 3);
    s->words[1] = 32 + rules_below(r, 64);
    for (uint32_t k = 0; k < 2; k++)
        plan_add(&p, "t 1 %u %u 4 %s { uint32_t v[%u]; }", k ? BRIDGE_SPARSE_SET
            : BRIDGE_TABLE, 4 * s->words[k], NAMES[k], s->words[k]);
    for (uint32_t i = 0; i < 2; i++) {
        s->w[i] = (plan_world_t){ .columns = columns, .sets = 1,
            .set = set_exact };
        m.file = i ? "planned-two" : "planned";
        if (plan_open(&s->w[i]) || plan_load(&s->w[i], &p, &m))
            return (false);
    }
    return (!bridge_spawn(s->w[0].h.w, ME, s->ids, LEFT_IDS + 1));
}

/* Gives entities from this one a row, and with far a row of the set too. */
static void give(const left_t *s, uint32_t i, uint32_t from, uint32_t count,
    bool far)
{
    static const uint32_t zero[96];
    bridge_world_t *w = s->w[i].h.w;
    bridge_edit_t e[2 * LEFT_IDS];
    uint32_t n = 0;

    for (uint32_t k = from; k < from + count; k++)
        for (uint32_t type = 0; type < 1u + far; type++)
            e[n++] = (bridge_edit_t){ BRIDGE_EDIT_ATTACH, plan_find_type(w,
                NAMES[type]), s->ids[k], zero };
    (void)bridge_write(w, ME, e, n);
}

/*
** Entities get no room for a row of the set, and have some for the other. A
** new world takes the image, which holds no such count. The next entity then
** takes the same room in both.
*/
static bool run_pair(left_t *s, rules_rng_t *r, uint32_t *left,
    rules_try_t *t)
{
    const uint32_t count = 1 + rules_below(r, LEFT_IDS - 1);
    rules_bytes_t b[2];
    bool ok = open_pair(s, r) || kept_fail(t, "no world of 2 rows: %s",
        plan_heard.error);

    if (ok) {
        give(s, 0, 0, 1, false);
        give(s, 0, 1, count, true);
        *left += bridge_read_value(s->w[0].h.w, s->ids[count],
            plan_find_type(s->w[0].h.w, NAMES[0]), (bridge_buffer_t){})
            != 1;
        ok = kept_carry(&s->w[0], &s->w[1], -1, t);
    }
    for (uint32_t i = 0; ok && i < 2; i++) {
        give(s, i, LEFT_IDS, 1, false);
        b[i] = rules_take(s->w[i].h.w, -1);
    }
    if (ok) {
        ok = rules_same(b[0], b[1], t, "the row after one with no room");
        free(b[0].at);
        free(b[1].at);
    }
    for (uint32_t i = 0; i < 2; i++)
        plan_close(&s->w[i]);
    return (ok);
}

bool room_left(rules_try_t *t)
{
    static left_t s;
    static uint32_t kept;
    static uint32_t left;
    rules_rng_t r = { t->seed ^ 0xa54ff53a5f1d36f1ull };
    bool ok = true;

    s.cells = s.cells ? s.cells : find_cells(&s);
    for (uint32_t i = 0; ok && i < LEFT_WORLDS; i++)
        ok = run_lists(&s, &r, &kept, t) && run_pair(&s, &r, &left, t);
    rules_need("a list that stays, as its entity has no room", kept);
    rules_need("a row that stays free, as its entity has no room", left);
    return (ok);
}
