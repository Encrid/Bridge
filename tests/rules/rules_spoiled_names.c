/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "rules_spoiled.h"

/*
** Pairs of facts of which each alone is right: a field and the index of the
** references, a husk and its components, and an id and the module that holds
** it: docs/intern/storage/storage_check_world.c.md.
*/
constexpr uint32_t NONE = UINT32_MAX;

/* The first type of 8 bytes that has an entry: its value is its field. */
static uint32_t find_link(rules_bytes_t b, const spoil_kinds_t *k)
{
    uint64_t len;
    const uint32_t *refs = spoil_body(b, SPOIL_REFS, &len);

    for (uint32_t e = 1; e < refs[0]; e++) {
        const uint32_t type = refs[4 + 8ull * (e - 1) + 3];

        if (type < SPOIL_IDS && k->size[type] == 8 && (k->kept[type]
            == BRIDGE_TABLE || k->kept[type] == BRIDGE_SPARSE_SET))
            return (type);
    }
    return (NONE);
}

/* A field of clear with no name, or with set one that names an entity. */
static uint64_t *find_field(rules_bytes_t b, bool set, uint32_t *holder)
{
    rules_read_t r = rules_open_section(b, SPOIL_TABLES + 1);
    static spoil_kinds_t k;
    spoil_rows_t x;
    uint32_t link;
    uint32_t n[2];

    spoil_read_kinds(b, &k);
    link = find_link(b, &k);
    (void)rules_read_words(&r, n);
    for (uint32_t i = 0; link != NONE && i < n[0]; i++) {
        uint64_t *field;

        spoil_read_rows(&r, &k, &x);
        if (r.past)
            return (nullptr);
        field = (uint64_t *)(void *)x.column[link];
        for (uint32_t row = 0; field && row < x.at[1]; row++) {
            *holder = x.who[2ull * row];
            if ((field[1 + row] != 0) == set)
                return (&field[1 + row]);
        }
    }
    return (nullptr);
}

/* A field names an entity, and the index of the references has no entry. */
bool spoil_name_new(rules_bytes_t *b, const spoil_marks_t *m)
{
    uint64_t len;
    const uint32_t *index = spoil_body(*b, 2, &len);
    uint32_t holder = 0;
    uint64_t *field = find_field(*b, false, &holder);

    (void)m;
    if (field)
        *field = (uint64_t)index[2 + 3ull * holder + 2] << 32 | holder;
    return (field != nullptr);
}

/* A field of clear names an entity that is gone. */
bool spoil_name_dead(rules_bytes_t *b, const spoil_marks_t *m)
{
    uint32_t holder = 0;
    uint64_t *field = find_field(*b, false, &holder);

    (void)m;
    if (field)
        *field = (uint64_t)(NONE - 1u) << 32 | holder;
    return (field != nullptr);
}

/* A field names nothing, and the index still has its entry. */
bool spoil_name_gone(rules_bytes_t *b, const spoil_marks_t *m)
{
    uint32_t holder = 0;
    uint64_t *field = find_field(*b, true, &holder);

    (void)m;
    if (field)
        *field = 0;
    return (field != nullptr);
}

/*
** A field and its entry, of the same type, name an entity by a generation that
** it never had. So the 2 agree, and only the name is dead.
*/
bool spoil_name_old(rules_bytes_t *b, const spoil_marks_t *m)
{
    uint64_t len;
    uint32_t *refs = spoil_body(*b, SPOIL_REFS, &len);
    uint32_t *entry = refs + 4;
    uint32_t holder = 0;
    uint64_t *field = find_field(*b, true, &holder);
    static spoil_kinds_t k;
    uint64_t *name;

    (void)m;
    spoil_read_kinds(*b, &k);
    for (uint32_t e = 1; field && e < refs[0]; e++, entry += 8) {
        name = (uint64_t *)(void *)entry;
        if (entry[3] != find_link(*b, &k) || entry[2] != holder
            || *name != *field)
            continue;
        *field = (uint64_t)(NONE - 1u) << 32 | (uint32_t)*field;
        *name = *field;
        return (true);
    }
    return (false);
}

/*
** A dead entity takes over the 1 entry of a holder, whose field names nothing.
** So nothing but the entry itself is wrong.
*/
bool spoil_name_left(rules_bytes_t *b, const spoil_marks_t *m)
{
    uint64_t len;
    const uint32_t *index = spoil_body(*b, 2, &len);
    uint32_t *entry = spoil_body(*b, SPOIL_REFS, &len);
    uint32_t *holders = entry + 4 + 8ull * (entry[0] - 1u) + index[0];
    uint32_t holder = 0;
    uint32_t dead = 1;
    uint64_t *field = find_field(*b, true, &holder);

    (void)m;
    entry += 4 - 8;
    while (dead < index[0] && index[2 + 3ull * dead] != NONE)
        dead++;
    if (!field || dead == index[0] || entry[8ull * holders[holder] + 6])
        return (false);
    *field = 0;
    entry[8ull * holders[holder] + 2] = dead;
    holders[dead] = holders[holder];
    holders[holder] = 0;
    return (true);
}

/* Whether a table or a sparse set has a row of an entity. */
static bool has_row(rules_bytes_t b, uint32_t e)
{
    rules_read_t r = rules_open_section(b, SPOIL_TABLES + 1);
    static spoil_kinds_t k;
    spoil_rows_t x;
    uint32_t n[2];
    bool has = false;

    spoil_read_kinds(b, &k);
    (void)rules_read_words(&r, n);
    for (uint32_t i = 0; !has && i < n[0]; i++) {
        spoil_read_rows(&r, &k, &x);
        if (r.past)
            return (true);
        for (uint32_t row = 0; row < x.at[1]; row++)
            has = has || x.who[2ull * row] == e;
    }
    return (has);
}

/* The first living entity with no row, and with no direct-indexed cell. */
static uint32_t find_bare(rules_bytes_t b, const spoil_marks_t *m)
{
    uint64_t len;
    const uint32_t *index = spoil_body(b, 2, &len);
    const uint32_t *given = m->given == UINT64_MAX ? nullptr
        : spoil_body(b, SPOIL_CELLS, &len) + m->given;
    uint32_t e = 1;

    while (e < index[0] && (index[2 + 3ull * e] || index[2 + 3ull * e + 1]
        || (given && given[e / 32u] >> e % 32u & 1) || has_row(b, e)))
        e++;
    return (e < index[0] ? e : 0);
}

bool spoil_mark_husk(rules_bytes_t *b, uint32_t e)
{
    uint64_t len;
    uint32_t *index = spoil_body(*b, 2, &len);

    index += 2 + (3ull * index[0] + 1u) / 2u * 2u
        + (index[0] + 63ull) / 64u * 2u;
    index[e / 32u] |= 1u << e % 32u;
    return (e != 0);
}

/* A husk that carries nothing. */
bool spoil_husk_bare(rules_bytes_t *b, const spoil_marks_t *m)
{
    return (spoil_mark_husk(b, find_bare(*b, m)));
}

/* A husk with a component that no destroy keeps. */
bool spoil_husk_full(rules_bytes_t *b, const spoil_marks_t *m)
{
    uint32_t holder = 0;

    (void)m;
    return (find_field(*b, true, &holder) && spoil_mark_husk(b, holder));
}

/* An id is held for a spawn, and no module has it. */
bool spoil_held_lost(rules_bytes_t *b, const spoil_marks_t *m)
{
    uint64_t len;
    uint32_t *index = spoil_body(*b, 2, &len);
    const uint32_t e = find_bare(*b, m);

    if (e)
        index[2 + 3ull * e + 1] = NONE;
    return (e != 0);
}
