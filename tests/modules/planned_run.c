/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "planned.h"
#include "reach.h"

static const int ANSWERS[4] = { 0, 3, BRIDGE_END, BRIDGE_AGAIN };

/*
** Destroys the first entities of the spans, and gives the planned answer. With
** drops 2, each slice of the system destroys its part of them. The header then
** has less room for changes, but not of a system that runs alone.
*/
static int finish(const test_api_t *api, uint32_t k)
{
    const bridge_query_t *q = test_get_query(api, planned.systems[k]);
    const bridge_slice_t *s = (const bridge_slice_t *)((const uint8_t *)
        test_get_header(api) + BRIDGE_SLICE_AT);
    const uint32_t *span;
    uint64_t ids[64];
    const uint32_t left = test_get_header(api)->changes_left;
    uint32_t n = 0;
    uint32_t rows;

    for (uint32_t i = 0; planned.drops[k] && i < q->spans && n < 64; i++) {
        span = test_get_span(api, q, i, 1);
        rows = test_get_rows(api, span);
        rows = rows < 64 - n ? rows : 64 - n;
        memcpy(ids + n, api->shared_base + get_blocks(api)[span[0]],
            8ull * rows);
        n += rows;
    }
    if (n && !planned.sliced[k])
        planned_queue(api);
    for (uint32_t i = 0; i < n; i++)
        if (planned.drops[k] != 2 || i % s->slices == s->slice)
            api->destroy(api, ids[i]);
    if (n && !planned.sliced[k] && !planned.alone[k]
        && test_get_header(api)->changes_left >= left)
        planned_say(api, "strange memory", k, 4);
    if (planned.turns[0][k].count)
        return (planned_answer(api, 0, k));
    return (ANSWERS[planned.answers[k] % 4]);
}

/* The types of the plan that have a column in a table, as bits. */
static uint32_t get_held(const test_api_t *api, uint32_t table)
{
    const uint32_t *bases = get_column_bases(api);
    const uint32_t types = test_get_header(api)->types;
    uint32_t held = 0;

    for (uint32_t k = 0; k < 4; k++)
        held |= (uint32_t)(bases[table * types + planned.types[k]] != 0)
            << k;
    return (held);
}

/* Says "ran" with the ids that a target term lists, and the kept types. */
static const bridge_query_t *say_ids(const test_api_t *api,
    const bridge_query_t *q)
{
    const uint32_t *kept = (const uint32_t *)(api->private_base
        + test_get_header(api)->kept);
    uint32_t sum = 0;
    uint32_t held = 0;
    uint64_t id;

    for (uint32_t i = 0; i < q->spans; i++) {
        memcpy(&id, api->private_base + q->at + 8ull * i, sizeof(id));
        sum += (uint32_t)id;
    }
    for (uint32_t i = 0; i < planned.type_count && i < PLANNED_MOST; i++)
        held |= (uint32_t)(kept[planned.types[i]] != 0) << i;
    planned_say(api, "kept", held, 0);
    planned_say(api, "ran", q->spans, sum);
    return (q);
}

/* Says "owned" with the count of the owned ranges and the sum of their bytes. */
static void say_owned(const test_api_t *api)
{
    const uint32_t *owned = (const uint32_t *)(api->private_base
        + test_get_header(api)->owned);
    uint32_t sum = 0;

    for (uint32_t i = 0; i < owned[0]; i++)
        sum += owned[2 + 2 * i];
    planned_say(api, "owned", owned[0], sum);
}

/*
** Says "given" with the 4 bytes at 120 of the header and those at 124, and
** "head" with those at 132 and at 148. Init first says "word" with each of 5
** other places and its 4 bytes. The numbers are those of a module of v0.16.0,
** and not those of the header of now.
*/
void planned_say_head(const test_api_t *api, bool words)
{
    static const uint32_t AT[9] = { 132, 148, 120, 124, 0, 4, 64, 68, 72 };
    const uint8_t *h = (const uint8_t *)test_get_header(api);
    uint32_t v[9];

    for (uint32_t i = 0; i < 9; i++)
        memcpy(&v[i], h + AT[i], sizeof(v[i]));
    for (uint32_t i = 4; words && i < 9; i++)
        planned_say(api, "word", AT[i], v[i]);
    planned_say(api, "given", v[2], v[3]);
    planned_say(api, "head", v[0], v[1]);
}

/* Says "ran" with the rows and the tables that the query of system k walks. */
static const bridge_query_t *say_query(const test_api_t *api, uint32_t k)
{
    const bridge_query_t *q = test_get_query(api, planned.systems[k]);
    uint32_t rows = 0;

    if (!planned_see_scratch(api, k))
        planned_say(api, "strange memory", k, 1);
    if (!k) {
        planned_work(api, planned.sliced[k]);
        planned_write_share(api);
        if (planned.gives != 2)
            planned_seek(api);
        planned_call_late(api, 0);
    }
    if (!planned_see(api, k) || !planned_see_table(api))
        planned_say(api, "strange memory", k, 0);
    if (planned.lists[k])
        return (say_ids(api, q));
    for (uint32_t i = 0; i < q->spans; i++)
        rows += test_get_rows(api, test_get_span(api, q, i, 0));
    planned_say(api, "ran", rows, q->spans);
    if (planned.leads == 5)
        planned_say_living(api);
    else if (planned.leads == 4)
        planned_say_head(api, false);
    else if (planned.leads == 3)
        say_owned(api);
    else if (planned.leads == 2)
        planned_say(api, "carried", planned_count_carriers(api), 0);
    else if (planned.leads && q->spans)
        planned_say(api, "led", get_held(api, test_get_span(api, q, 0,
            0)[0]), 0);
    return (q);
}

/*
** Each slice gives the first type of the plan to a new entity. The header
** then has less room for changes.
*/
static void give_first(const test_api_t *api, uint32_t k)
{
    const uint32_t left = test_get_header(api)->changes_left;

    if (!planned.sliced[k] || planned.gives != 1)
        return;
    planned_queue(api);
    api->attach(api, api->spawn(api), planned.types[0], planned_put_value(api,
        0, 1));
    if (test_get_header(api)->changes_left >= left)
        planned_say(api, "strange memory", k, 3);
}

/* A system that adds a type gives it to its first entity, and says it. */
static int say_rows(const test_api_t *api, uint32_t k)
{
    const bridge_query_t *q = say_query(api, k);
    uint64_t id;

    give_first(api, k);
    if (planned.adds[k] && q->spans) {
        memcpy(&id, api->shared_base + get_blocks(api)[test_get_span(api, q,
            0, 1)[0]], sizeof(id));
        planned_queue(api);
        api->attach(api, id, planned.types[planned.adds[k] - 1],
            planned_put_value(api, planned.adds[k] - 1, 1));
        planned_say(api, "gave", (uint32_t)(id >> 32), (uint32_t)id);
        (void)say_query(api, k);
    }
    return (finish(api, k));
}

/* Each second run gives the first byte of a list the value that it had. */
static void flip_item(const test_api_t *api, uint8_t *head)
{
    bridge_items_t list;

    memcpy(&list, head, sizeof(list));
    if (planned.counted[2] && list.at)
        api->shared_base[list.at] ^= 1;
    else if (planned.counted[2] == 2)
        head[sizeof(list)] ^= 1;
}

/* Writes the count of a list in each row of the first table that sa walks. */
static void write_counts(const test_api_t *api)
{
    const bridge_query_t *q = test_get_query(api, planned.systems[0]);
    const uint32_t *span;
    uint8_t *head;
    uint32_t base;

    if (!planned.counted[0] || !q->spans)
        return;
    span = test_get_span(api, q, 0, 1);
    base = get_column_bases(api)[span[0] * test_get_header(api)->types
        + planned.types[0]];
    for (uint32_t i = 0; i < test_get_rows(api, span); i++) {
        head = api->shared_base + base + i * planned.sizes[0]
            + planned.counted[0] - 1;
        memcpy(head + 4, &planned.counted[1], sizeof(uint32_t));
        if (!i)
            flip_item(api, head);
    }
}

TEST(sa)
{
    int answer;

    write_counts(api);
    answer = say_rows(api, 0);
    planned_put_lines(api);
    return (answer);
}

TEST(sb)
{
    return (say_rows(api, 1));
}

TEST(sc)
{
    return (say_rows(api, 2));
}

TEST(sd)
{
    return (say_rows(api, 3));
}
