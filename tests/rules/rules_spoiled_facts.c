/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdlib.h>
#include <string.h>

#include "rules_spoiled.h"

constexpr uint32_t NONE = UINT32_MAX;
constexpr uint32_t DYING = 1u << 31;
constexpr uint32_t RECORD = 9;

uint32_t *spoil_body(rules_bytes_t b, uint32_t id, uint64_t *len)
{
    uint64_t at = 0;

    *len = rules_section(b, id, &at);
    return ((uint32_t *)(void *)(b.at + at + 16));
}

/*
** Goes from the first region of the space to another one: the columns, the
** arena, and the heap.
*/
uint32_t *spoil_region(uint32_t **space, uint32_t region)
{
    for (uint32_t i = 0; i < region; i++)
        *space += 2u + 2ull * **space + 2u * (i == 1);
    return (*space);
}

/* The first table with 1 of these flags, and with as many rows. */
uint32_t *spoil_find_table(rules_bytes_t b, uint32_t flag, uint32_t rows)
{
    static uint64_t spots[SPOIL_SPOTS];
    uint64_t len;
    uint32_t *tables = spoil_body(b, SPOIL_TABLES, &len);
    uint32_t count = 0;

    (void)spoil_tables((uint8_t *)tables, len, spots, &count);
    for (uint32_t i = 0; i < count; i++)
        if (tables[spots[i] / 4u] & flag && tables[spots[i] / 4u + 1u] >= rows)
            return (tables + spots[i] / 4u);
    return (nullptr);
}

/* The last place of the heap is a block, so its end gives the base. */
spoil_heap_t spoil_heap(rules_bytes_t b)
{
    uint64_t len;
    uint32_t *at = spoil_body(b, SPOIL_SPACE, &len);
    spoil_heap_t h = { .gaps = spoil_region(&at, 2)[0] };
    const uint32_t *block;

    h.used = at + 1;
    h.gap = at + 2;
    at += 2u + 2ull * h.gaps;
    h.count = at[0];
    h.block = at + 2;
    block = h.block;
    for (uint32_t i = 0; i < h.count; i++) {
        h.base = block[0] + block[1] - *h.used;
        block += 6u + block[1] / 4u;
    }
    return (h);
}

static uint32_t *pass_text(uint32_t *at)
{
    return (at + 1u + (at[0] + 3u) / 4u);
}

void spoil_read_kinds(rules_bytes_t b, spoil_kinds_t *k)
{
    uint64_t len;
    uint32_t *at = spoil_body(b, 0, &len);
    uint32_t count = *at++;

    *k = (spoil_kinds_t){};
    for (uint32_t i = 0; i < count; i++)
        at = pass_text(at) + 1;
    count = *at++;
    for (uint32_t i = 0; i < count; i++) {
        if (at[0] < SPOIL_IDS) {
            k->kept[at[0]] = at[2];
            k->size[at[0]] = at[3];
        }
        at = pass_text(at + 6);
    }
    k->systems = at;
}

/* The first entity that is dead, or that a module holds for a spawn. */
static uint32_t find_entity(const uint32_t *index, bool held)
{
    const uint32_t *p;

    for (uint32_t e = 1; e < index[0]; e++) {
        p = index + 2 + 3ull * e;
        if (held ? !p[0] && p[1] == NONE : p[0] == NONE)
            return (e);
    }
    return (0);
}

static uint64_t get_id(const uint32_t *index, uint32_t e)
{
    return ((uint64_t)index[2 + 3ull * e + 2] << 32 | e);
}

/* The index names no table of a sparse set. */
static bool is_named(const uint32_t *index, uint32_t t)
{
    for (uint32_t e = 1; e < index[0]; e++)
        if (index[2 + 3ull * e] == t)
            return (true);
    return (false);
}

/* Finds the record of a table with rows, of a sparse set or not. */
static uint32_t *find_table(rules_bytes_t b, bool sparse, uint32_t *id)
{
    static uint64_t spots[SPOIL_SPOTS];
    uint64_t len;
    const uint32_t *index = spoil_body(b, 2, &len);
    uint32_t *tables = spoil_body(b, SPOIL_TABLES, &len);
    uint32_t *p;
    uint32_t count = 0;

    (void)spoil_tables((uint8_t *)tables, len, spots, &count);
    for (uint32_t i = 0; i < count; i++) {
        p = tables + spots[i] / 4u;
        *id = i + 1u;
        if (p[1] && is_named(index, i + 1u) != sparse)
            return (p);
    }
    return (nullptr);
}

static bool spoil_index(rules_bytes_t *b, const spoil_marks_t *m)
{
    uint64_t len;

    (void)m;
    spoil_body(*b, 2, &len)[0] = 0;
    return (true);
}

/* The place of an entity is in the table of a sparse set. */
static bool spoil_seat(rules_bytes_t *b, const spoil_marks_t *m)
{
    uint64_t len;
    uint32_t *index = spoil_body(*b, 2, &len);
    uint32_t t = 0;
    const uint32_t *p = find_table(*b, true, &t);

    (void)m;
    for (uint32_t e = 1; p && e < index[0]; e++)
        if (index[2 + 3ull * e] && index[2 + 3ull * e] != NONE) {
            index[2 + 3ull * e] = t;
            return (true);
        }
    return (false);
}

/* An entity of the index is a husk, and it cannot be one. */
static bool mark_husk(rules_bytes_t *b, uint32_t e)
{
    uint64_t len;
    uint32_t *index = spoil_body(*b, 2, &len);
    const uint64_t spare = 2 + (3ull * index[0] + 1u) / 2u * 2u;
    const uint64_t husks = spare + (index[0] + 63ull) / 64u * 2u;

    index[husks + e / 32u] |= 1u << e % 32u;
    return (true);
}

static bool spoil_husk(rules_bytes_t *b, const spoil_marks_t *m)
{
    uint64_t len;
    const uint32_t held = find_entity(spoil_body(*b, 2, &len), true);

    (void)m;
    return (held && mark_husk(b, held));
}

static bool spoil_husk_zero(rules_bytes_t *b, const spoil_marks_t *m)
{
    (void)m;
    return (mark_husk(b, 0));
}

static bool give(rules_bytes_t *b, const spoil_marks_t *m, uint32_t e)
{
    uint64_t len;
    uint32_t *cells = spoil_body(*b, SPOIL_CELLS, &len);

    if (m->given != UINT64_MAX)
        cells[m->given + e / 32u] |= 1u << e % 32u;
    return (m->given != UINT64_MAX);
}

static bool spoil_given_zero(rules_bytes_t *b, const spoil_marks_t *m)
{
    return (give(b, m, 0));
}

static bool spoil_given_dead(rules_bytes_t *b, const spoil_marks_t *m)
{
    uint64_t len;
    const uint32_t e = find_entity(spoil_body(*b, 2, &len), false);

    return (e && give(b, m, e));
}

static bool spoil_given_held(rules_bytes_t *b, const spoil_marks_t *m)
{
    uint64_t len;
    const uint32_t e = find_entity(spoil_body(*b, 2, &len), true);

    return (e && give(b, m, e));
}

/* Puts a held id in the first row of the table of a sparse set. */
static bool spoil_row(rules_bytes_t *b, const spoil_marks_t *m)
{
    uint64_t len;
    const uint32_t *index = spoil_body(*b, 2, &len);
    const uint32_t held = find_entity(index, true);
    const uint64_t id = get_id(index, held);
    uint32_t t = 0;
    const uint32_t *p = find_table(*b, true, &t);
    uint32_t *rows = spoil_body(*b, 4, &len);

    (void)m;
    for (uint64_t i = 2; p && held && i + 6 <= len / 4u; i += 2)
        if (rows[i] == t && rows[i + 1] == p[1] && rows[i + 2] == 1
            && !rows[i + 3]) {
            memcpy(rows + i + 4, &id, 8);
            return (true);
        }
    return (false);
}

/* Gives the table of a sparse set the types of another table too. */
static bool spoil_set(rules_bytes_t *b, const spoil_marks_t *m)
{
    uint32_t t;
    uint32_t *p = find_table(*b, true, &t);
    const uint32_t *other = find_table(*b, false, &t);

    (void)m;
    if (!p || !other)
        return (false);
    p[RECORD] |= other[RECORD];
    p[RECORD + 1] |= other[RECORD + 1];
    return (true);
}

/* Takes an empty table out of the kept ones. */
static bool spoil_kept(rules_bytes_t *b, const spoil_marks_t *m)
{
    static uint64_t spots[SPOIL_SPOTS];
    uint64_t len;
    uint32_t *tables = spoil_body(*b, SPOIL_TABLES, &len);
    uint32_t *p;
    uint32_t count = 0;

    (void)m;
    (void)spoil_tables((uint8_t *)tables, len, spots, &count);
    for (uint32_t i = 0; i < count; i++) {
        p = tables + spots[i] / 4u;
        if (!(p[0] & 4u))
            continue;
        p[0] &= ~4u;
        return (true);
    }
    return (false);
}

static uint32_t *find_heap(rules_bytes_t b)
{
    uint64_t len;
    uint32_t *space = spoil_body(b, SPOIL_SPACE, &len);
    uint64_t at = 0;

    for (uint32_t i = 0; i < 3; i++)
        at += 2u + 2ull * space[at] + 2u * (i == 1);
    return (space + at);
}

/* Takes the mark of a dying block away, so no list and no barrier has it. */
static bool spoil_block(rules_bytes_t *b, const spoil_marks_t *m)
{
    uint32_t *head = find_heap(*b);
    uint32_t *block = head + 2;

    (void)m;
    for (uint32_t i = 0; i < head[0]; i++) {
        if (block[4] & DYING) {
            block[4] &= ~DYING;
            head[1]--;
            return (true);
        }
        block += 6u + block[1] / 4u;
    }
    return (false);
}

static bool spoil_blocks(rules_bytes_t *b, const spoil_marks_t *m)
{
    (void)m;
    find_heap(*b)[0] = NONE;
    return (true);
}

/* A section gets the number of the next one. */
static bool spoil_order(rules_bytes_t *b, const spoil_marks_t *m)
{
    uint64_t len;

    (void)m;
    spoil_body(*b, SPOIL_SPACE, &len)[-4]++;
    return (true);
}

static bool spoil_used(rules_bytes_t *b, const spoil_marks_t *m)
{
    uint64_t len;
    uint32_t *refs = spoil_body(*b, SPOIL_REFS, &len);

    (void)m;
    if (!refs[0] || !refs[2])
        return (false);
    refs[2]--;
    return (true);
}

/* Makes room for 1 entry after the last one, and states the new lengths. */
static void add_entry(rules_bytes_t *b, uint32_t *refs)
{
    uint8_t *end = (uint8_t *)(refs + 4 + 8ull * (refs[0] - 1u));
    uint64_t len;

    memmove(end + 32, end, (size_t)(b->at + b->len - end));
    memcpy(&len, refs - 2, 8);
    len += 32;
    memcpy(refs - 2, &len, 8);
    b->len += 32;
    len = (uint64_t)b->len;
    memcpy(b->at + 24, &len, 8);
    refs[0]++;
}

/*
** Gives a holder a second entry for the only field that it has. Both lists
** hold the entry well, and only the count of the fields shows it.
*/
static bool spoil_entry(rules_bytes_t *b, const spoil_marks_t *m)
{
    uint64_t len;
    const uint32_t high = spoil_body(*b, 2, &len)[0];
    uint32_t *refs = spoil_body(*b, SPOIL_REFS, &len);
    const uint32_t made = refs[0];
    uint32_t *entry = refs + 4 - 8;
    uint32_t *heads;
    uint32_t *p;
    uint32_t e = 1;

    (void)m;
    while (e < made && entry[8ull * e + 3] == NONE)
        e++;
    if (e >= made)
        return (false);
    add_entry(b, refs);
    p = entry + 8ull * made;
    heads = p + 8;
    memcpy(p, entry + 8ull * e, 32);
    p[4] = 0;
    p[5] = entry[8ull * heads[p[0]] + 5];
    p[6] = heads[high + p[2]];
    entry[8ull * p[5] + 4] = made;
    entry[8ull * heads[p[0]] + 5] = made;
    heads[high + p[2]] = made;
    return (true);
}

/* An entry that is not the first of its target names itself as the last. */
static bool spoil_prev(rules_bytes_t *b, const spoil_marks_t *m)
{
    uint64_t len;
    uint32_t *refs = spoil_body(*b, SPOIL_REFS, &len);
    uint32_t *entry = refs + 4 - 8;
    const uint32_t *heads = entry + 8ull * refs[0];

    (void)m;
    for (uint32_t e = 1; e < refs[0]; e++)
        if (entry[8ull * e + 3] != NONE && heads[entry[8ull * e]] != e) {
            entry[8ull * e + 5] = e;
            return (true);
        }
    return (false);
}

/* The entries of a holder go to an entity that is dead. */
static bool spoil_holder(rules_bytes_t *b, const spoil_marks_t *m)
{
    uint64_t len;
    uint32_t *index = spoil_body(*b, 2, &len);
    uint32_t *refs = spoil_body(*b, SPOIL_REFS, &len);
    uint32_t *entry = refs + 4 - 8;
    const uint32_t dead = find_entity(index, false);
    const uint32_t *heads = entry + 8ull * refs[0];
    uint32_t e = 1;

    (void)m;
    while (e < refs[0] && (entry[8ull * e + 3] == NONE
        || heads[index[0] + entry[8ull * e + 2]] != e))
        e++;
    if (!dead || e >= refs[0])
        return (false);
    refs = (uint32_t *)(uintptr_t)heads + index[0];
    refs[dead] = e;
    refs[entry[8ull * e + 2]] = 0;
    entry[8ull * e + 2] = dead;
    return (true);
}

/* Ends a section at a word of its body, and states the new lengths. */
void spoil_end(rules_bytes_t *b, uint32_t *at, uint64_t len,
    uint64_t words)
{
    uint8_t *end = (uint8_t *)at + len;
    uint64_t now = 4u * words;

    memmove((uint8_t *)at + now, end, (size_t)(b->at + b->len - end));
    memcpy(at - 2, &now, 8);
    b->len -= (int64_t)(len - now);
    now = (uint64_t)b->len;
    memcpy(b->at + 24, &now, 8);
}

/* Takes the rows of the last table away. Its table still states them. */
static bool spoil_rows(rules_bytes_t *b, const spoil_marks_t *m)
{
    static uint64_t spots[SPOIL_SPOTS];
    uint64_t len;
    const uint32_t *tables = spoil_body(*b, SPOIL_TABLES, &len);
    const uint32_t *p = tables;
    uint32_t count = 0;
    uint32_t *rows;
    uint64_t i;

    (void)m;
    (void)spoil_tables((uint8_t *)(uintptr_t)tables, len, spots, &count);
    while (count && !tables[spots[count - 1u] / 4u + 1u])
        count--;
    if (!count)
        return (false);
    p += spots[count - 1u] / 4u;
    rows = spoil_body(*b, 4, &len);
    i = len / 4u;
    while (i > 2 && (rows[i - 2] != count || rows[i - 1] != p[1]
        || !rows[i] || rows[i] >= SPOIL_IDS || rows[i + 1]))
        i -= 2;
    if (i <= 2)
        return (false);
    rows[0]--;
    spoil_end(b, rows, len, i - 2u);
    return (true);
}

/* A kept table names another one before it. */
static bool spoil_keep(rules_bytes_t *b, const spoil_marks_t *m)
{
    static uint64_t spots[SPOIL_SPOTS];
    uint64_t len;
    uint32_t *tables = spoil_body(*b, SPOIL_TABLES, &len);
    uint32_t count = 0;
    uint32_t *p;

    (void)m;
    (void)spoil_tables((uint8_t *)tables, len, spots, &count);
    for (uint32_t i = 0; i < count; i++) {
        p = tables + spots[i] / 4u;
        if (!(p[0] & 4u))
            continue;
        p[5] = p[5] ? 0 : i + 1u;
        return (true);
    }
    return (false);
}

/* The section ends in the set of the last table that has one. */
static bool spoil_set_end(rules_bytes_t *b, const spoil_marks_t *m)
{
    static uint64_t spots[SPOIL_SPOTS];
    uint64_t len;
    uint32_t *tables = spoil_body(*b, SPOIL_TABLES, &len);
    uint32_t count = 0;

    (void)m;
    (void)spoil_tables((uint8_t *)tables, len, spots, &count);
    while (count && !(tables[spots[count - 1u] / 4u] & 1u))
        count--;
    if (!count)
        return (false);
    spoil_end(b, tables, len, (spots[count - 1u] / 4u + RECORD) / 2u * 2u);
    return (true);
}

static bool spoil_change_type(rules_bytes_t *b, const spoil_marks_t *m)
{
    uint64_t len;
    uint32_t *changes = spoil_body(*b, SPOIL_CHANGES, &len);

    (void)m;
    return (spoil_queued_type((uint8_t *)changes, len, NONE));
}

/* A list with no place holds more items than its row has room for. */
static bool spoil_items_none(rules_bytes_t *b, const spoil_marks_t *m)
{
    uint64_t len;
    uint32_t *changes = spoil_body(*b, SPOIL_CHANGES, &len);

    (void)m;
    return (spoil_queued_items((uint8_t *)changes, len,
        (bridge_items_t){ 0, NONE }));
}

/* A list has its place in the value itself. */
static bool spoil_items_low(rules_bytes_t *b, const spoil_marks_t *m)
{
    uint64_t len;
    uint32_t *changes = spoil_body(*b, SPOIL_CHANGES, &len);

    (void)m;
    return (spoil_queued_items((uint8_t *)changes, len,
        (bridge_items_t){ 8, 1 }));
}

static const spoil_fact_t FACTS[] = {
    { spoil_index, "its entity index is empty or longer than" },
    { spoil_seat, "an entity of the index is not where its table" },
    { spoil_husk, "an entity of the index is not where its table" },
    { spoil_husk_zero, "an entity of the index is not where its table" },
    { spoil_given_zero, "a direct-indexed cell is given to no live" },
    { spoil_given_dead, "a direct-indexed cell is given to no live" },
    { spoil_given_held, "a direct-indexed cell is given to no live" },
    { spoil_row, "a row of a sparse set holds no live entity" },
    { spoil_set, "a table holds a type that no table can hold" },
    { spoil_kept, "a table breaks a rule of the tables" },
    { spoil_block, "a block of the heap belongs to no list" },
    { spoil_used, "its count of references differs from the fields" },
    { spoil_entry, "the references do not form their lists" },
    { spoil_prev, "the references do not form their lists" },
    { spoil_holder, "the references do not form their lists" },
    { spoil_rows, "the rows leave out a table with rows" },
    { spoil_blocks, "its heap has more blocks than the heap holds" },
    { spoil_order, "a section is out of its order" },
    { spoil_keep, "the free or kept tables do not form one list" },
    { spoil_set_end, "it ends inside the section" },
    { spoil_change_type, "a queued change breaks a rule of its op" },
    { spoil_items_none, "a queued change holds a value outside its" },
    { spoil_items_low, "a queued change holds a value outside its" },
};

const char *spoil_fact(uint32_t i, rules_bytes_t good, const spoil_marks_t *m,
    rules_bytes_t *bad)
{
    constexpr uint32_t OWN = sizeof(FACTS) / sizeof(*FACTS);
    const spoil_fact_t *fact = FACTS;
    const uint32_t more = spoil_image_facts(&fact);

    *bad = (rules_bytes_t){};
    *bad = (rules_bytes_t){ calloc(1, (size_t)good.len + 64u), good.len };
    if (!bad->at)
        return (nullptr);
    memcpy(bad->at, good.at, (size_t)good.len);
    if (i >= OWN + more)
        return (spoil_link(i - OWN - more, bad));
    fact = i < OWN ? &FACTS[i] : &fact[i - OWN];
    return (fact->spoil(bad, m) ? fact->text : "");
}

/* The bits of the cells start where a write to entity e changes the first. */
void spoil_mark(rules_bytes_t a, rules_bytes_t b, uint32_t e,
    spoil_marks_t *m)
{
    uint64_t len[2];
    const uint32_t *x = spoil_body(a, SPOIL_CELLS, &len[0]);
    const uint32_t *y = spoil_body(b, SPOIL_CELLS, &len[1]);
    uint64_t i = 0;

    while (i < len[0] / 4u && len[0] == len[1] && x[i] == y[i])
        i++;
    m->given = i < len[0] / 4u && len[0] == len[1]
        && (x[i] ^ y[i]) == 1u << e % 32u ? i - e / 32u : UINT64_MAX;
}
