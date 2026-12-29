/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "rules_spoiled.h"

/*
** More wrong facts: a word of the header, a section with more bytes than its
** content, and a value that is the first one past its room. Each row of a table
** gives the section, the word and what the word gets.
*/
constexpr uint32_t HEADER = 10;
constexpr uint32_t NONE = UINT32_MAX;
constexpr uint32_t DYING = 1u << 31;
constexpr uint32_t CLONE = 4;
constexpr uint32_t PAGE = 64;

typedef struct {
    bool (*spoil)(rules_bytes_t *b, uint32_t where, uint32_t word,
        uint32_t more);
    uint32_t where;
    uint32_t word;
    uint32_t more;
    const char *text;
} byte_t;

static bool spoil_header(rules_bytes_t *b, uint32_t where, uint32_t word,
    uint32_t more)
{
    (void)where;
    ((uint32_t *)(void *)b->at)[word] += more;
    return (true);
}

/* The bytes are the header only, and it states so. */
static bool spoil_header_end(rules_bytes_t *b, uint32_t where, uint32_t word,
    uint32_t more)
{
    (void)where;
    (void)more;
    b->len = 4 * (int64_t)word;
    memcpy(b->at + 24, &b->len, 8);
    return (true);
}

/* The last table of the rows has as many rows as there can be entities. */
static bool spoil_rows_most(rules_bytes_t *b, uint32_t where, uint32_t word,
    uint32_t more)
{
    const spoil_list_t *x = spoil_list_rows(*b);

    (void)where;
    if (x->count)
        x->at[x->count - 1u][word] = more;
    return (x->count != 0);
}

/* The first system failed as often as a count can hold. */
static bool spoil_failed_most(rules_bytes_t *b, uint32_t where, uint32_t word,
    uint32_t more)
{
    uint64_t len;
    uint32_t *at = spoil_body(*b, where, &len);

    at[word] = NONE;
    at[word + 1u] = more;
    return (len != 0);
}

/* A module holds its first id 2 times. */
static bool spoil_ids_twice(rules_bytes_t *b, uint32_t where, uint32_t word,
    uint32_t more)
{
    uint64_t len;
    uint32_t *module = spoil_body(*b, where, &len);

    (void)more;
    if (module[6] < 2)
        return (false);
    memcpy(module + word + 2ull * (module[6] - 1u), module + word, 8);
    return (true);
}

/* A clone makes the first id after the entity index. */
static bool spoil_clone_high(rules_bytes_t *b, uint32_t where, uint32_t word,
    uint32_t more)
{
    uint64_t len;
    const uint32_t high = spoil_body(*b, 2, &len)[0];
    uint8_t *body = (uint8_t *)spoil_body(*b, where, &len);
    uint32_t *at = spoil_queued(body, len, more);

    if (at)
        at[word] = high;
    return (at != nullptr);
}

/*
** The cell of a list has a room and no block. It is the last cell with nothing
** before one that has the first block of the heap. The entity 0 has no value,
** so there is one.
*/
static bool spoil_cell_room(rules_bytes_t *b, uint32_t where, uint32_t word,
    uint32_t more)
{
    const spoil_heap_t h = spoil_heap(*b);
    uint32_t *block = h.block;
    uint64_t len;
    uint32_t *cells = spoil_body(*b, where, &len);
    uint64_t i = 0;
    uint32_t left = h.count;

    while (left && block[4] & DYING) {
        block += 6u + block[1] / 4u;
        left--;
    }
    while (left && i < len / 4u && cells[i] != block[0])
        i += 2;
    if (!left || i >= len / 4u)
        return (false);
    while (i && (cells[i] | cells[i + 1]))
        i -= 2;
    cells[i + word] = more;
    return (true);
}

static const byte_t BYTES[] = {
    { spoil_header, 0, 5, 1, "it holds another count of sections" },
    { spoil_header_end, 0, HEADER, 0, "it ends inside the section" },
    { spoil_rows_most, 4, 1, REFUSED_ENTITIES, "it ends inside the section" },
    { spoil_failed_most, SPOIL_SYSTEMS, 2, INT32_MAX, SPOIL_TAKEN },
    { spoil_ids_twice, SPOIL_CHANGES, 8, 0, "a spawn block or a clone holds" },
    { spoil_clone_high, SPOIL_CHANGES, 8, CLONE, "a queued change holds a "
        "value outside" },
    { spoil_cell_room, SPOIL_CELLS, 1, 1, "a list of a value names no block" },
};

/* A section has 8 bytes of 0 after its content. */
static bool spoil_longer(rules_bytes_t *b, uint32_t where, uint32_t word,
    uint32_t more)
{
    uint64_t len;
    uint32_t *at = spoil_body(*b, where, &len);
    const uint64_t words = (len + 7u) / 8u * 2u;

    if (more && (at[3] || len % 8u))
        return (false);
    spoil_end(b, at, 4u * words, words + word);
    memset(at + words, 0, 4ull * word);
    return (true);
}

/* A section states fewer bytes than it has. */
static bool spoil_shorter(rules_bytes_t *b, uint32_t where, uint32_t word,
    uint32_t more)
{
    uint64_t len;
    uint32_t *at = spoil_body(*b, where, &len);

    (void)word;
    at[-2] = more;
    return (true);
}

/*
** The references are in parts, and a page with no entity comes after the
** last one. The index ends at the end of a page.
*/
static bool spoil_page_more(rules_bytes_t *b, uint32_t where, uint32_t word,
    uint32_t more)
{
    uint64_t len;
    const uint32_t high = spoil_body(*b, 2, &len)[0];
    uint32_t *refs = spoil_body(*b, where, &len);

    if (refs[3] != 1 || high % PAGE || !spoil_longer(b, where, 2, 0))
        return (false);
    refs = spoil_body(*b, where, &len);
    refs[word] += more;
    refs[len / 4u - 2u] = high / PAGE;
    return (true);
}

static const byte_t DELTA_BYTES[] = {
    { spoil_header, 0, 5, 1, "it holds another count of sections" },
    { spoil_header_end, 0, HEADER + 4, 0, "it ends inside the section" },
    { spoil_shorter, 0, 0, 8, "it ends inside the section" },
    { spoil_longer, 2, 2, 1, "a section holds bytes past its content" },
    { spoil_longer, SPOIL_CHANGES, 2, 0, "a section holds bytes past its" },
    { spoil_page_more, SPOIL_REFS, 5, 1, "a page of the references of the" },
};

static const char *spoil_with(const byte_t *x, rules_bytes_t *b)
{
    return (x->spoil(b, x->where, x->word, x->more) ? x->text : "");
}

const char *spoil_byte(uint32_t i, rules_bytes_t *b)
{
    if (i >= sizeof(BYTES) / sizeof(*BYTES))
        return (nullptr);
    return (spoil_with(&BYTES[i], b));
}

const char *spoil_delta_byte(uint32_t i, rules_bytes_t *b)
{
    if (i >= sizeof(DELTA_BYTES) / sizeof(*DELTA_BYTES))
        return (nullptr);
    return (spoil_with(&DELTA_BYTES[i], b));
}
