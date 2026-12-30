/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdlib.h>
#include <string.h>

#include "rules_spoiled.h"

/*
** Wrong facts of an image, 1 for each count that the world holds it against.
** Each keeps all the other counts right, so only 1 check can find it.
*/
constexpr uint32_t NONE = UINT32_MAX;
constexpr uint32_t STEP = 16;
constexpr uint32_t DYING = 1u << 31;

/* The list of the free entities begins at an entity that is not free. */
static bool spoil_free_head(rules_bytes_t *b, const spoil_marks_t *m)
{
    uint64_t len;
    uint32_t *index = spoil_body(*b, 2, &len);

    (void)m;
    for (uint32_t e = 1; e < index[0]; e++) {
        if (index[2 + 3ull * e] != NONE) {
            index[1] = e;
            return (true);
        }
    }
    return (false);
}

/* The first free entity names an entity outside the index, or itself. */
static bool spoil_free_next(rules_bytes_t *b, uint32_t next)
{
    uint64_t len;
    uint32_t *index = spoil_body(*b, 2, &len);

    if (index[1])
        index[3 + 3ull * index[1]] = next ? next : index[1];
    return (index[1] != 0);
}

static bool spoil_free_out(rules_bytes_t *b, const spoil_marks_t *m)
{
    (void)m;
    return (spoil_free_next(b, NONE - 1u));
}

static bool spoil_free_loop(rules_bytes_t *b, const spoil_marks_t *m)
{
    (void)m;
    return (spoil_free_next(b, 0));
}

/* A bit after the last entity of the index is set. */
static bool spoil_past(rules_bytes_t *b, const spoil_marks_t *m)
{
    uint64_t len;
    uint32_t *index = spoil_body(*b, 2, &len);

    (void)m;
    if (index[0] % 64u)
        index[len / 4u - 1u] |= 1u << 31;
    return (index[0] % 64u != 0);
}

/*
** Moves the last blocks of the heap by a step, from the last one that a list
** has. The heap holds them well, and the cells of the lists miss them.
*/
static bool spoil_moved(rules_bytes_t *b, const spoil_marks_t *m)
{
    spoil_heap_t h = spoil_heap(*b);
    uint32_t *block = h.block;
    uint32_t *from = nullptr;

    (void)m;
    for (uint32_t i = 0; i < h.count; i++) {
        if (!(block[4] & DYING))
            from = block;
        block += 6u + block[1] / 4u;
    }
    if (!from)
        return (false);
    for (uint32_t i = 0; i < h.gaps; i++)
        h.gap[2ull * i] += h.gap[2ull * i] >= from[0] - h.base ? STEP : 0;
    while (from < block) {
        from[0] += STEP;
        from += 6u + from[1] / 4u;
    }
    *h.used += STEP;
    return (true);
}

/* A block of a list has another owner. */
static bool spoil_owner(rules_bytes_t *b, const spoil_marks_t *m)
{
    spoil_heap_t h = spoil_heap(*b);
    uint32_t *block = h.block;

    (void)m;
    for (uint32_t i = 0; i < h.count; i++) {
        if (!(block[4] & DYING)) {
            block[3]++;
            return (true);
        }
        block += 6u + block[1] / 4u;
    }
    return (false);
}

/*
** The last free entry of the references goes away, and the list of the free
** ones ends in an entry that a holder has.
*/
static bool spoil_free(rules_bytes_t *b, const spoil_marks_t *m)
{
    uint64_t len;
    uint32_t *refs = spoil_body(*b, SPOIL_REFS, &len);
    uint32_t *entry = refs + 4 - 8;
    uint32_t *at = refs + 1;
    uint32_t used = 1;

    (void)m;
    while (used < refs[0] && (entry[8ull * used + 3] == NONE
        || entry[8ull * used + 6]))
        used++;
    if (used >= refs[0] || !refs[1])
        return (false);
    while (entry[8ull * *at + 6])
        at = entry + 8ull * *at + 6;
    *at = used;
    return (true);
}

/* A free entry of the references is in no list. */
static bool spoil_lost(rules_bytes_t *b, const spoil_marks_t *m)
{
    uint64_t len;
    uint32_t *refs = spoil_body(*b, SPOIL_REFS, &len);

    (void)m;
    if (!refs[1])
        return (false);
    refs[1] = refs[4 - 8 + 8ull * refs[1] + 6];
    return (true);
}

/* An entity that has 1 reference to it is in no list of the targets. */
static bool spoil_target(rules_bytes_t *b, const spoil_marks_t *m)
{
    uint64_t len;
    const uint32_t high = spoil_body(*b, 2, &len)[0];
    uint32_t *refs = spoil_body(*b, SPOIL_REFS, &len);
    const uint32_t *entry = refs + 4 - 8;
    uint32_t *heads = refs + 4 + 8ull * (refs[0] - 1u);

    (void)m;
    for (uint32_t e = 1; refs[0] && e < high; e++)
        if (heads[e] && !entry[8ull * heads[e] + 4]) {
            heads[e] = 0;
            return (true);
        }
    return (false);
}

/* An entity that holds nothing has the list of an entity that does. */
static bool spoil_holder(rules_bytes_t *b, const spoil_marks_t *m)
{
    uint64_t len;
    const uint32_t high = spoil_body(*b, 2, &len)[0];
    uint32_t *refs = spoil_body(*b, SPOIL_REFS, &len);
    uint32_t *heads = refs + 4 + 8ull * (refs[0] - 1u) + high;
    uint32_t none = 0;
    uint32_t some = 0;

    (void)m;
    for (uint32_t e = 1; refs[0] && e < high; e++)
        *(heads[e] ? &some : &none) = e;
    if (!some || !none)
        return (false);
    heads[none] = heads[some];
    return (true);
}

/* An entry names the first one after the pool. */
static bool spoil_next(rules_bytes_t *b, const spoil_marks_t *m)
{
    uint64_t len;
    uint32_t *refs = spoil_body(*b, SPOIL_REFS, &len);

    (void)m;
    if (refs[0] < 2)
        return (false);
    refs[4 + 4] = refs[0];
    return (true);
}

/* An entry names an entity that its index does not hold any more. */
static bool spoil_stale(rules_bytes_t *b, const spoil_marks_t *m)
{
    uint64_t len;
    uint32_t *refs = spoil_body(*b, SPOIL_REFS, &len);
    uint32_t *entry = refs + 4 - 8;
    uint32_t used = 1;

    (void)m;
    while (used < refs[0] && entry[8ull * used + 3] == NONE)
        used++;
    if (used < refs[0])
        entry[8ull * used + 1]++;
    return (used < refs[0]);
}

/* The entry before it is the first one after the pool. */
static bool spoil_before(rules_bytes_t *b, const spoil_marks_t *m)
{
    uint64_t len;
    uint32_t *refs = spoil_body(*b, SPOIL_REFS, &len);

    (void)m;
    if (refs[0] < 2)
        return (false);
    refs[4 + 5] = refs[0];
    return (true);
}

/* The list of the free entries goes on into 1 that a holder has. */
static bool spoil_free_more(rules_bytes_t *b, const spoil_marks_t *m)
{
    uint64_t len;
    uint32_t *refs = spoil_body(*b, SPOIL_REFS, &len);
    uint32_t *entry = refs + 4 - 8;
    uint32_t *at = refs + 1;
    uint32_t used = 1;

    (void)m;
    while (used < refs[0] && (entry[8ull * used + 3] == NONE
        || entry[8ull * used + 6]))
        used++;
    while (*at)
        at = entry + 8ull * *at + 6;
    if (used < refs[0])
        *at = used;
    return (used < refs[0]);
}

/*
** A gap of the free space reaches into the place after it. That place is
** longer than the step, else the gap touches the next one, or the end.
*/
static bool spoil_gap(rules_bytes_t *b, uint32_t region)
{
    uint64_t len;
    uint32_t *space = spoil_body(*b, SPOIL_SPACE, &len);
    const uint32_t count = spoil_region(&space, region)[0];
    uint32_t i = 0;

    while (i < count && space[2 + 2 * i] + space[3 + 2 * i] + STEP
        >= (i + 1 < count ? space[4 + 2 * i] : space[1]))
        i++;
    if (i < count)
        space[3 + 2 * i] += STEP;
    return (i < count);
}

static bool spoil_gap_columns(rules_bytes_t *b, const spoil_marks_t *m)
{
    (void)m;
    return (spoil_gap(b, 0));
}

static bool spoil_gap_arena(rules_bytes_t *b, const spoil_marks_t *m)
{
    (void)m;
    return (spoil_gap(b, 1));
}

static bool spoil_gap_heap(rules_bytes_t *b, const spoil_marks_t *m)
{
    (void)m;
    return (spoil_gap(b, 2));
}

/* A gap of the free space ends before the place after it, or the end. */
static bool spoil_loss(rules_bytes_t *b, uint32_t region)
{
    uint64_t len;
    uint32_t *space = spoil_body(*b, SPOIL_SPACE, &len);
    const uint32_t count = spoil_region(&space, region)[0];
    uint32_t i = 0;

    while (i < count && space[3 + 2 * i] <= STEP)
        i++;
    if (i < count)
        space[3 + 2 * i] -= STEP;
    return (i < count);
}

static bool spoil_loss_columns(rules_bytes_t *b, const spoil_marks_t *m)
{
    (void)m;
    return (spoil_loss(b, 0));
}

static bool spoil_loss_arena(rules_bytes_t *b, const spoil_marks_t *m)
{
    (void)m;
    return (spoil_loss(b, 1));
}

static bool spoil_loss_heap(rules_bytes_t *b, const spoil_marks_t *m)
{
    (void)m;
    return (spoil_loss(b, 2));
}

/* A gap of the columns starts between 2 places where a column can start. */
static bool spoil_gap_step(rules_bytes_t *b, const spoil_marks_t *m)
{
    uint64_t len;
    uint32_t *p = spoil_body(*b, SPOIL_SPACE, &len);

    (void)m;
    if (!p[0])
        return (false);
    p[2] += 4;
    p[3] -= 4;
    return (true);
}

/* The free space ends between 2 places where a column can start. */
static bool spoil_used_step(rules_bytes_t *b, const spoil_marks_t *m)
{
    uint64_t len;

    (void)m;
    spoil_body(*b, SPOIL_SPACE, &len)[1] += 4;
    return (true);
}

/* The free space of the arena ends between 2 of its steps. */
static bool spoil_used_arena(rules_bytes_t *b, const spoil_marks_t *m)
{
    uint64_t len;
    uint32_t *at = spoil_body(*b, SPOIL_SPACE, &len);

    (void)m;
    spoil_region(&at, 1)[1] -= 4;
    return (true);
}

static bool spoil_used_heap(rules_bytes_t *b, const spoil_marks_t *m)
{
    (void)m;
    *spoil_heap(*b).used += STEP / 2u;
    return (true);
}

/* The last block of the heap starts between 2 steps, and ends in the heap. */
static bool spoil_block_step(rules_bytes_t *b, const spoil_marks_t *m)
{
    const spoil_heap_t h = spoil_heap(*b);
    uint32_t *block = h.block;

    (void)m;
    for (uint32_t i = 1; i < h.count; i++)
        block += 6u + block[1] / 4u;
    if (!h.count)
        return (false);
    block[0] += STEP / 2u;
    *h.used += STEP;
    return (true);
}

/* The free space uses more than its region has. */
static bool spoil_region_used(rules_bytes_t *b, const spoil_marks_t *m)
{
    uint64_t len;

    (void)m;
    spoil_body(*b, SPOIL_SPACE, &len)[1] = NONE;
    return (true);
}

/* The cells of shown:Cell are in the block of a table. */
static bool spoil_cells_place(rules_bytes_t *b, const spoil_marks_t *m)
{
    uint64_t len;
    const uint32_t *p = spoil_find_table(*b, 1u, 1u);

    if (!p || m->given == UINT64_MAX)
        return (false);
    spoil_body(*b, SPOIL_CELLS, &len)[m->given - 2u] = p[3];
    return (true);
}

/* These cells are before the columns, or not at a step of them. */
static bool spoil_cells_low(rules_bytes_t *b, const spoil_marks_t *m)
{
    uint64_t len;

    if (m->given == UINT64_MAX)
        return (false);
    spoil_body(*b, SPOIL_CELLS, &len)[m->given - 2u] = STEP;
    return (true);
}

static bool spoil_cells_step(rules_bytes_t *b, const spoil_marks_t *m)
{
    uint64_t len;

    if (m->given == UINT64_MAX)
        return (false);
    spoil_body(*b, SPOIL_CELLS, &len)[m->given - 2u] += STEP / 2u;
    return (true);
}

/* A system does not list the last of 2 tables that it matches. */
static bool spoil_unlisted(rules_bytes_t *b, const spoil_marks_t *m)
{
    uint64_t len;
    uint32_t *at = spoil_body(*b, SPOIL_SYSTEMS, &len);
    const uint32_t *end = at + len / 4u;

    (void)m;
    while (at < end && (!at[4] || at[4] % 2u))
        at += 6u + (at[4] + 1u) / 2u * 2u;
    if (at >= end)
        return (false);
    at[4]--;
    at[6 + at[4]] = 0;
    return (true);
}

/* A kept table has no name, so no edit can find it again. */
static bool spoil_unnamed(rules_bytes_t *b, const spoil_marks_t *m)
{
    uint32_t *p = spoil_find_table(*b, 4u, 0);

    (void)m;
    if (p)
        p[0] &= ~2u;
    return (p != nullptr);
}

/* A table holds a direct-indexed type too. */
static bool spoil_set_type(rules_bytes_t *b, const spoil_marks_t *m)
{
    uint32_t *p = spoil_find_table(*b, 1u, 1u);
    spoil_kinds_t k;

    (void)m;
    spoil_read_kinds(*b, &k);
    for (uint32_t id = 0; p && id < SPOIL_IDS; id++)
        if (k.kept[id] == BRIDGE_DIRECT_INDEXED) {
            p[9u + id / 32u] |= 1u << id % 32u;
            return (true);
        }
    return (false);
}

/* The order names a system 2 times, and leaves another one out. */
static bool spoil_named(rules_bytes_t *b, const spoil_marks_t *m)
{
    spoil_kinds_t k;
    uint32_t *a;
    uint32_t *c;

    (void)m;
    spoil_read_kinds(*b, &k);
    a = k.systems + 1;
    for (uint32_t i = 0; i + 1u < k.systems[0]; i++) {
        c = spoil_pass_text(a);
        for (uint32_t j = i + 1u; j < k.systems[0]; j++) {
            if (c[0] == a[0]) {
                memcpy(c + 1, a + 1, a[0]);
                return (true);
            }
            c = spoil_pass_text(c);
        }
        a = spoil_pass_text(a);
    }
    return (false);
}

/* The same, and the name that is left out comes after the end of the order. */
static bool spoil_named_past(rules_bytes_t *b, const spoil_marks_t *m)
{
    const uint32_t *was;
    uint32_t name[64];
    spoil_kinds_t k;
    uint32_t *is;
    uint32_t size;
    rules_bytes_t good = { malloc((size_t)b->len), b->len };
    bool ok;

    if (good.at)
        memcpy(good.at, b->at, (size_t)b->len);
    ok = good.at && spoil_named(b, m);
    spoil_read_kinds(*b, &k);
    is = k.systems + 1;
    was = (const uint32_t *)(void *)(good.at + ((uint8_t *)is - b->at));
    for (uint32_t i = 0; ok && i < k.systems[0]; i++) {
        size = (uint32_t)(spoil_pass_text(is) - is);
        if (memcmp(is, was, 4ull * size))
            memcpy(name, was, 4ull * size);
        is += size;
        was += size;
    }
    if (ok)
        memcpy(is, name, 4 + (name[0] + 3ull) / 4u * 4u);
    free(good.at);
    return (ok);
}

/* The first 2 systems of the module drift change their places. */
static bool spoil_turned(rules_bytes_t *b, const spoil_marks_t *m)
{
    static const char DRIFT[] = "drift:drift:";
    spoil_kinds_t k;
    uint8_t name[256];
    uint32_t size[2] = {};
    uint32_t i = 0;
    uint8_t *a;

    (void)m;
    spoil_read_kinds(*b, &k);
    a = (uint8_t *)(k.systems + 1);
    while (i++ < k.systems[0] && memcmp(a + 4, DRIFT, sizeof(DRIFT) - 1))
        a += 4 + (*(uint32_t *)(void *)a + 3u) / 4u * 4u;
    size[0] = 4 + (*(uint32_t *)(void *)a + 3u) / 4u * 4u;
    if (i >= k.systems[0] || size[0] > sizeof(name))
        return (false);
    size[1] = 4 + (*(uint32_t *)(void *)(a + size[0]) + 3u) / 4u * 4u;
    memcpy(name, a, size[0]);
    memmove(a, a + size[0], size[1]);
    memcpy(a + size[1], name, size[0]);
    return (true);
}

/* The first system comes last, after the systems of another module. */
static bool spoil_apart(rules_bytes_t *b, const spoil_marks_t *m)
{
    spoil_kinds_t k;
    uint8_t name[512];
    uint8_t *a;
    uint8_t *c;
    size_t size;
    size_t stem;

    (void)m;
    spoil_read_kinds(*b, &k);
    a = (uint8_t *)(k.systems + 1);
    c = a;
    for (uint32_t i = 1; i < k.systems[0]; i++)
        c += 4 + (*(uint32_t *)(void *)c + 3u) / 4u * 4u;
    size = 4 + (*(uint32_t *)(void *)a + 3u) / 4u * 4u;
    stem = *(uint32_t *)(void *)a;
    while (a[3 + stem] != ':')
        stem--;
    if (k.systems[0] < 3 || size > sizeof(name) || memcmp(a + 4, a + size + 4,
        stem) || !memcmp(a + 4, c + 4, stem))
        return (false);
    memcpy(name, a, size);
    c += 4 + (*(uint32_t *)(void *)c + 3u) / 4u * 4u;
    memmove(a, a + size, (size_t)(c - a) - size);
    memcpy(c - size, name, size);
    return (true);
}

/* The first module states more failures, or more ids, than it can have. */
static bool spoil_failures(rules_bytes_t *b, const spoil_marks_t *m)
{
    uint64_t len;

    (void)m;
    spoil_body(*b, SPOIL_CHANGES, &len)[5] = 1u << 31;
    return (true);
}

static bool spoil_ids_next(rules_bytes_t *b, const spoil_marks_t *m)
{
    uint64_t len;
    uint32_t *module = spoil_body(*b, SPOIL_CHANGES, &len);

    (void)m;
    module[7] = module[6] + 1u;
    return (true);
}

/* Only a phase takes an id from the block of a slice, and its barrier fills it. */
static bool spoil_slice_next(rules_bytes_t *b, const spoil_marks_t *m)
{
    return (m->sliced && spoil_give_slice(*b, m->sliced));
}

/* The last id that a module holds for its spawns is that of a live entity. */
static bool spoil_ids_live(rules_bytes_t *b, const spoil_marks_t *m)
{
    uint64_t len;
    uint32_t *module = spoil_body(*b, SPOIL_CHANGES, &len);
    const uint32_t *index = spoil_body(*b, 2, &len);

    (void)m;
    for (uint32_t e = 1; module[6] && e < index[0]; e++) {
        if (!index[2 + 3ull * e])
            continue;
        module[6 + 2 * module[6]] = e;
        module[7 + 2 * module[6]] = index[4 + 3ull * e];
        return (true);
    }
    return (false);
}

/* The next id of a range is before it. */
static bool spoil_range_low(rules_bytes_t *b, const spoil_marks_t *m)
{
    uint64_t len;
    uint32_t *world = spoil_body(*b, 1, &len);

    (void)m;
    world[6] = 0;
    return (true);
}

/* The next id of a range that ends at 64 ids is past it. */
static bool spoil_range_high(rules_bytes_t *b, const spoil_marks_t *m)
{
    uint64_t len;
    uint32_t *world = spoil_body(*b, 1, &len);

    (void)m;
    world[6 + REFUSED_WHOLE] = REFUSED_END / 64 + 1;
    return (true);
}

/* A queued attach of a component names no entity. */
static bool spoil_change_id(rules_bytes_t *b, const spoil_marks_t *m)
{
    uint64_t len;
    uint8_t *changes = (uint8_t *)spoil_body(*b, SPOIL_CHANGES, &len);

    (void)m;
    return (spoil_queued_id(changes, len));
}

/* A list has its place between 2 steps of 8 bytes. */
static bool spoil_clone_made(rules_bytes_t *b, const spoil_marks_t *m)
{
    uint64_t len;
    uint8_t *changes = (uint8_t *)spoil_body(*b, SPOIL_CHANGES, &len);

    (void)m;
    return (spoil_queued_clone(changes, len));
}

static bool spoil_items_step(rules_bytes_t *b, const spoil_marks_t *m)
{
    uint64_t len;
    uint8_t *changes = (uint8_t *)spoil_body(*b, SPOIL_CHANGES, &len);

    (void)m;
    return (spoil_queued_step(changes, len));
}

/* A share takes from a range after its last one. */
static bool spoil_share(rules_bytes_t *b, const spoil_marks_t *m)
{
    uint32_t *share = spoil_heap(*b).end;

    (void)m;
    share[1] = share[0] + 1u;
    return (true);
}

/* The index states more entities than a world can have. */
static bool spoil_high(rules_bytes_t *b, const spoil_marks_t *m)
{
    uint64_t len;

    (void)m;
    spoil_body(*b, 2, &len)[0] = 1u << 30;
    return (true);
}

static bool spoil_flags(rules_bytes_t *b, const spoil_marks_t *m)
{
    uint32_t *p = spoil_find_table(*b, 1u, 0);

    (void)m;
    if (p)
        p[0] |= 8u;
    return (p != nullptr);
}

/* The first table with rows has more of them, or more types, than fit. */
static bool spoil_rows(rules_bytes_t *b, uint32_t word)
{
    uint64_t len;
    uint32_t *rows = spoil_body(*b, 4, &len);

    rows[2u + word] = 1u << 30;
    return (rows[0] != 0);
}

static bool spoil_rows_most(rules_bytes_t *b, const spoil_marks_t *m)
{
    (void)m;
    return (spoil_rows(b, 1));
}

static bool spoil_rows_types(rules_bytes_t *b, const spoil_marks_t *m)
{
    (void)m;
    return (spoil_rows(b, 2));
}

/* The share after this one. A range holds its bytes up to its use. */
static uint32_t *skip_share(uint32_t *share)
{
    uint32_t *at = share + 4;

    for (uint32_t i = 1; i <= share[0]; i++) {
        const uint32_t used = i < share[1] ? at[1]
            : i == share[1] ? share[2] - at[0] : 0;

        at += 2u + (used + 7u) / 8u * 2u;
    }
    return (at);
}

/* The first share that has a range, or null. */
uint32_t *spoil_find_share(rules_bytes_t b)
{
    uint64_t len;
    const uint32_t *end = spoil_body(b, SPOIL_SPACE, &len) + len / 4u;
    uint32_t *share = spoil_heap(b).end;

    while (share + 6 <= end && !share[0])
        share += 4;
    return (share + 6 > end ? nullptr : share);
}

/* A share with no range has bytes left. */
static bool spoil_share_none(rules_bytes_t *b, const spoil_marks_t *m)
{
    uint64_t len;
    const uint32_t *end = spoil_body(*b, SPOIL_SPACE, &len) + len / 4u;
    uint32_t *share = spoil_heap(*b).end;

    (void)m;
    while (share + 4 <= end && share[0])
        share = skip_share(share);
    if (share + 4 > end)
        return (false);
    share[3] = STEP;
    return (true);
}

/*
** A share has a range of 0 bytes after its last one, where its first one ends.
** So no place overlaps and no byte is lost, and the count of ranges is right.
** No change of 1 word gives it, since the image gets longer.
*/
static bool spoil_share_empty(rules_bytes_t *b, const spoil_marks_t *m)
{
    uint64_t len;
    uint32_t *space = spoil_body(*b, SPOIL_SPACE, &len);
    uint32_t *share = spoil_find_share(*b);
    uint32_t *end;
    uint64_t rest;

    (void)m;
    if (!share)
        return (false);
    end = skip_share(share);
    rest = len - 4u * (uint64_t)(end - space);
    spoil_end(b, space, len, len / 4u + 2);
    memmove(end + 2, end, (size_t)rest);
    end[0] = share[4] + share[5];
    end[1] = 0;
    share[0]++;
    spoil_region(&space, 2)[-2]++;
    return (true);
}

/* The first range of a share is before the arena. */
static bool spoil_share_low(rules_bytes_t *b, const spoil_marks_t *m)
{
    uint32_t *share = spoil_find_share(*b);

    (void)m;
    if (share)
        share[4] = STEP;
    return (share != nullptr);
}

/* A share starts between 2 steps of the arena, and ends where it did. */
static bool spoil_share_step(rules_bytes_t *b, const spoil_marks_t *m)
{
    uint32_t *share = spoil_find_share(*b);

    (void)m;
    if (!share)
        return (false);
    share[4] += 4;
    share[5] -= 4;
    return (true);
}

/* The next place in a share is between 2 steps of the arena. */
static bool spoil_share_next(rules_bytes_t *b, const spoil_marks_t *m)
{
    uint32_t *share = spoil_find_share(*b);

    (void)m;
    if (!share || share[3] < 4u)
        return (false);
    share[2] += 4;
    share[3] -= 4;
    return (true);
}

/* A system lists the table. */
static bool is_listed(rules_bytes_t b, uint32_t t)
{
    uint64_t len;
    const uint32_t *at = spoil_body(b, SPOIL_SYSTEMS, &len);
    const uint32_t *end = at + len / 4u;

    while (at < end) {
        for (uint32_t k = 0; k < at[4]; k++)
            if (at[6 + k] == t)
                return (true);
        at += 6u + (at[4] + 1u) / 2u * 2u;
    }
    return (false);
}

/*
** An empty table with 1 type gets the type of a sparse set, and the name of
** the table of it. No system walks the empty one, so only the check of the
** sets shows that a set has 2 tables.
*/
static bool spoil_two_sets(rules_bytes_t *b, const spoil_marks_t *m)
{
    const spoil_list_t *x = spoil_list_tables(*b);
    uint32_t *empty = nullptr;
    uint32_t *sparse = nullptr;
    spoil_kinds_t k;

    (void)m;
    spoil_read_kinds(*b, &k);
    for (uint32_t i = 0; i < x->count; i++) {
        uint32_t *p = x->at[i];
        const uint64_t set = p[10] * (1ull << 32) + p[9];

        if (!(p[0] & 1u) || !set || (set & (set - 1u)))
            continue;
        if (!p[1] && !is_listed(*b, i + 1u))
            empty = p;
        if (p[1] && k.kept[__builtin_ctzll(set)] == BRIDGE_SPARSE_SET)
            sparse = p;
    }
    if (!empty || !sparse)
        return (false);
    memcpy(empty + 9, sparse + 9, 8);
    sparse[0] &= ~2u;
    return (true);
}

/* A table that is gone has room for rows. */
static bool spoil_dead_room(rules_bytes_t *b, const spoil_marks_t *m)
{
    const spoil_list_t *x = spoil_list_tables(*b);
    uint32_t i = 0;

    (void)m;
    while (i < x->count && x->at[i][0] & 1u)
        i++;
    if (i < x->count)
        x->at[i][2] = 64;
    return (i < x->count);
}

static bool spoil_messages(rules_bytes_t *b, const spoil_marks_t *m)
{
    uint64_t len;

    (void)m;
    spoil_body(*b, SPOIL_MESSAGES, &len)[0] = NONE - 7u;
    return (true);
}

/* The end of the manifest moves by some words, and the sections after it. */
static uint32_t *move_end(rules_bytes_t *b, int64_t words)
{
    uint64_t len;
    uint8_t *body = (uint8_t *)spoil_body(*b, 0, &len);
    const uint64_t now = len + (uint64_t)(4 * words);
    uint8_t *from = body + (len + 7u) / 8u * 8u;
    uint8_t *to = body + (now + 7u) / 8u * 8u;

    memmove(to, from, (size_t)(b->at + b->len - from));
    if (now % 8u)
        memset(body + now, 0, 4);
    b->len += to - from;
    memcpy(b->at + 24, &b->len, 8);
    memcpy(body - 8, &now, 8);
    return ((uint32_t *)(void *)(body + len));
}

/* An image of v0.20.0 ends its manifest before the types that modules found. */
static bool spoil_unsought(rules_bytes_t *b, const spoil_marks_t *m)
{
    uint64_t len;

    (void)m;
    (void)move_end(b, -2 * (int64_t)spoil_body(*b, 0, &len)[0]);
    return (true);
}

/* The last module found a type that the world does not have. */
static bool spoil_sought(rules_bytes_t *b, const spoil_marks_t *m)
{
    uint32_t *end = move_end(b, 1);

    (void)m;
    end[-2] = 1;
    end[0] = NONE - 7u;
    return (true);
}

/* The last module asks for a type that the world does not have. */
static bool spoil_asked(rules_bytes_t *b, const spoil_marks_t *m)
{
    uint32_t *end = move_end(b, 1);

    (void)m;
    end[-1] = 1;
    end[0] = NONE - 7u;
    return (true);
}

/* The last module found more types than the section has bytes for. */
static bool spoil_sought_most(rules_bytes_t *b, const spoil_marks_t *m)
{
    (void)m;
    move_end(b, 0)[-2] = 1u << 30;
    return (true);
}

/* The name of the first type is longer than the section. */
static bool spoil_long(rules_bytes_t *b, const spoil_marks_t *m)
{
    uint32_t *w = spoil_find_types(*b);

    (void)m;
    w[1 + 6] = 1u << 30;
    return (true);
}

/* The list of the kept tables has no first one. */
static bool spoil_unkept(rules_bytes_t *b, const spoil_marks_t *m)
{
    const spoil_list_t *x = spoil_list_tables(*b);

    (void)m;
    if (!x->count || !x->head[2])
        return (false);
    x->head[2] = 0;
    return (true);
}

/* The flag of the singleton after the type of the cells is 2. */
static bool spoil_set_flag(rules_bytes_t *b, const spoil_marks_t *m)
{
    uint64_t len;
    const uint32_t high = spoil_body(*b, 2, &len)[0];
    uint32_t *at = spoil_body(*b, SPOIL_CELLS, &len) + m->given;

    if (!m->given)
        return (false);
    at += (high + 63u) / 64u * 2u + (high + 1u) / 2u * 2u;
    at[2] = 2;
    return (true);
}

/* The first free entry of the references is before itself in their list. */
static bool spoil_free_ring(rules_bytes_t *b, const spoil_marks_t *m)
{
    uint64_t len;
    uint32_t *refs = spoil_body(*b, SPOIL_REFS, &len);

    (void)m;
    if (refs[1])
        refs[4 - 8 + 8ull * refs[1] + 6] = refs[1];
    return (refs[1] != 0);
}

/* The first message has other bytes than its type. */
static bool spoil_message_size(rules_bytes_t *b, const spoil_marks_t *m)
{
    uint64_t len;
    uint32_t *at = spoil_body(*b, SPOIL_MESSAGES, &len);

    (void)m;
    if (!at[0] || at[2] == NONE)
        return (false);
    at[3]--;
    return (true);
}

/* The messages are neither new nor old. */
static bool spoil_fresh(rules_bytes_t *b, const spoil_marks_t *m)
{
    uint64_t len;

    (void)m;
    spoil_body(*b, SPOIL_MESSAGES, &len)[1] = 2;
    return (true);
}

/* The head tells a kind that no take gives. */
static bool spoil_kind(rules_bytes_t *b, const spoil_marks_t *m)
{
    static const uint32_t OTHER = 3;

    (void)m;
    memcpy(b->at + 12, &OTHER, sizeof(OTHER));
    return (true);
}

/* The messages are of the call before, but each take ends their time. */
static bool spoil_heard(rules_bytes_t *b, const spoil_marks_t *m)
{
    uint64_t len;

    (void)m;
    spoil_body(*b, SPOIL_MESSAGES, &len)[1] = 0;
    return (true);
}

/*
** The first type has another word: its id at 0, its place among the types of
** its storage at 1, its size at 3 or the sum of its fields at 4.
*/
static bool spoil_type(rules_bytes_t *b, uint32_t word)
{
    spoil_find_types(*b)[1 + word]++;
    return (true);
}

static bool spoil_type_id(rules_bytes_t *b, const spoil_marks_t *m)
{
    (void)m;
    return (spoil_type(b, 0));
}

static bool spoil_type_place(rules_bytes_t *b, const spoil_marks_t *m)
{
    (void)m;
    return (spoil_type(b, 1));
}

static bool spoil_type_size(rules_bytes_t *b, const spoil_marks_t *m)
{
    (void)m;
    return (spoil_type(b, 3));
}

static bool spoil_type_fields(rules_bytes_t *b, const spoil_marks_t *m)
{
    (void)m;
    return (spoil_type(b, 4));
}

/* The second type of the image is the first one again. */
static bool spoil_twice(rules_bytes_t *b, const spoil_marks_t *m)
{
    uint32_t *w = spoil_find_types(*b) + 1;
    uint32_t words;
    uint32_t more;

    (void)m;
    words = 7 + (w[6] + 3) / 4;
    more = 7 + (w[words + 6] + 3) / 4;
    if (words != more)
        return (false);
    memcpy(w + words, w, 4ull * words);
    return (true);
}

/* The first type comes 2 times, and the section ends in the name of the next. */
static bool spoil_twice_long(rules_bytes_t *b, const spoil_marks_t *m)
{
    uint64_t len;
    uint32_t *body = spoil_body(*b, 0, &len);
    uint32_t *w = spoil_find_types(*b);

    if (!spoil_twice(b, m))
        return (false);
    w += 1 + 2 * (7 + (w[1 + 6] + 3) / 4) + 7;
    spoil_end(b, body, len, (uint64_t)(w - body + 1) / 2 * 2);
    return (true);
}

/* The first type has a longer name than a type can have, with no 0 in it. */
static bool spoil_long_name(rules_bytes_t *b, const spoil_marks_t *m)
{
    uint64_t len;
    const uint8_t *end = (const uint8_t *)spoil_body(*b, 0, &len) + len;
    uint32_t *w = spoil_find_types(*b);

    (void)m;
    w[1 + 6] = 256;
    if ((const uint8_t *)(w + 8) + 256 > end)
        return (false);
    memset(w + 8, 'x', 256);
    return (true);
}

/* The last message ends past the use of the messages. */
static bool spoil_message_end(rules_bytes_t *b, const spoil_marks_t *m)
{
    uint64_t len;
    uint32_t *at = spoil_body(*b, SPOIL_MESSAGES, &len);

    (void)m;
    if (!at[0])
        return (false);
    at[0] -= 8;
    return (true);
}

/* The section ends in the bytes of its last message. */
static bool spoil_message_cut(rules_bytes_t *b, const spoil_marks_t *m)
{
    uint64_t len;
    uint32_t *at = spoil_body(*b, SPOIL_MESSAGES, &len);

    (void)m;
    if (!at[0] || at[2] == NONE)
        return (false);
    spoil_end(b, at, len, 4);
    return (true);
}

static const spoil_fact_t FACTS[] = {
    { spoil_unsought, "it does not tell which types its modules found" },
    { spoil_sought, "a module found a type that it cannot find here" },
    { spoil_asked, "a module found a type that it cannot find here" },
    { spoil_sought_most, "it ends inside the section" },
    { spoil_long, "it ends inside the section" },
    { spoil_unkept, "the free or kept tables do not form one list" },
    { spoil_set_flag, "a flag is neither 0 nor 1" },
    { spoil_free_ring, "the references do not form their lists" },
    { spoil_message_size, "a message breaks a rule of the messages" },
    { spoil_message_end, "a message breaks a rule of the messages" },
    { spoil_message_cut, "it ends inside the section" },
    { spoil_twice_long, "it ends inside the section" },
    { spoil_long_name, "is not in this world" },
    { spoil_fresh, "its messages are more than [budget] messages" },
    { spoil_kind, "it is another kind of image" },
    { spoil_heard, "its messages are more than [budget] messages" },
    { spoil_type_id, "' is at id " },
    { spoil_type_place, "' has another place among the types of its storage" },
    { spoil_type_size, " bytes in this world" },
    { spoil_type_fields, "' has other fields or another storage" },
    { spoil_twice, "its types differ from the types of this world" },
    { spoil_dead_room, "a table breaks a rule of the tables" },
    { spoil_messages, "its messages are more than [budget] messages" },
    { spoil_free_head, "the free entities do not form one list" },
    { spoil_free_out, "the free entities do not form one list" },
    { spoil_free_loop, "the free entities do not form one list" },
    { spoil_past, "a bit is set past its count" },
    { spoil_moved, "a list of a value names no block of its own" },
    { spoil_owner, "a list of a value names no block of its own" },
    { spoil_free, "the references do not form their lists" },
    { spoil_lost, "the references do not form their lists" },
    { spoil_target, "the references do not form their lists" },
    { spoil_stale, "the references do not form their lists" },
    { spoil_holder, "the references do not form their lists" },
    { spoil_next, "a reference points outside its pool" },
    { spoil_loss_columns, "a part of the shared memory is no gap" },
    { spoil_loss_arena, "a part of the shared memory is no gap" },
    { spoil_loss_heap, "a part of the shared memory is no gap" },
    { spoil_gap_columns, "two places of the shared memory overlap" },
    { spoil_gap_arena, "two places of the shared memory overlap" },
    { spoil_gap_heap, "two places of the shared memory overlap" },
    { spoil_gap_step, "a gap of free space breaks the order of the gaps" },
    { spoil_used_step, "its free space has more gaps than the region" },
    { spoil_used_arena, "its free space has more gaps than the region" },
    { spoil_used_heap, "its free space has more gaps than the region" },
    { spoil_block_step, "a block of the heap is outside the heap or out" },
    { spoil_region_used, "its free space has more gaps than the region" },
    { spoil_cells_place, "two places of the shared memory overlap" },
    { spoil_cells_low, "the cells of a type are outside" },
    { spoil_cells_step, "the cells of a type are outside" },
    { spoil_unlisted, "two tables hold one set, or a system does not" },
    { spoil_unnamed, "a table breaks a rule of the tables" },
    { spoil_set_type, "a table holds a type that no table can hold" },
    { spoil_named, "it leaves out a system of this world" },
    { spoil_named_past, "it leaves out a system of this world" },
    { spoil_apart, "the systems of a module do not follow each other" },
    { spoil_turned, "the systems of a module do not follow each other" },
    { spoil_failures, "a module breaks a rule of the modules" },
    { spoil_ids_next, "a module breaks a rule of the modules" },
    { spoil_slice_next, "a module breaks a rule of the modules" },
    { spoil_ids_live, "a spawn block or a clone holds an id that its module" },
    { spoil_range_low, "an id range takes from outside its range" },
    { spoil_range_high, "an id range takes from outside its range" },
    { spoil_change_id, "a queued change breaks a rule of its op" },
    { spoil_clone_made, "a queued change holds a value outside its" },
    { spoil_items_step, "a queued change holds a value outside its" },
    { spoil_share, "a share has more ranges than the image holds" },
    { spoil_before, "a reference points outside its pool" },
    { spoil_free_more, "the references do not form their lists" },
    { spoil_high, "its entity index is empty or longer than" },
    { spoil_flags, "a table breaks a rule of the tables" },
    { spoil_rows_most, "a table of the rows differs from its table" },
    { spoil_rows_types, "a table of the rows differs from its table" },
    { spoil_share_low, "a share is outside the persistent arena" },
    { spoil_share_empty, "a share is outside the persistent arena" },
    { spoil_share_step, "a share is outside the persistent arena" },
    { spoil_share_none, "the use of a share is outside the share" },
    { spoil_share_next, "the use of a share is outside the share" },
    { spoil_two_sets, "a row of a sparse set holds no live entity" },
};

uint32_t spoil_image_facts(const spoil_fact_t **facts)
{
    *facts = FACTS;
    return (sizeof(FACTS) / sizeof(*FACTS));
}
