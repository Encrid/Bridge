/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdlib.h>
#include <string.h>

#include "rules_spoiled.h"

constexpr uint32_t NEAR = 16;
constexpr uint32_t FAR = 128;
constexpr uint32_t LOOKS = 16;
constexpr uint32_t SMALL = 4096;
/* The bytes at the end of a section that the cuts go through in order. */
constexpr uint32_t LAST = 256;
constexpr uint32_t REST = 1u << 28;

static const char *const NAMES[SPOIL_KINDS] = { "1 changed word",
    "2 changed words", "words taken out", "words put in",
    "1 changed record", "1 changed word of a head" };

const char *spoil_name(const spoil_t *p)
{
    return (NAMES[p->how]);
}

static uint32_t change_word(uint32_t x, rules_rng_t *r)
{
    static const uint32_t FIXED[7] = { 0, 1, 2, 3, 8, 64, UINT32_MAX };
    static const uint32_t ADDED[6] = { 1, UINT32_MAX, 8, UINT32_MAX - 7,
        64, 0x8000'0000u };
    uint32_t k = rules_below(r, 14);

    if (k < 7u)
        return (FIXED[k] == x ? x + 1u : FIXED[k]);
    return (k < 13u ? x + ADDED[k - 7u] : (uint32_t)rules_next(r));
}

/*
** Picks a word of a section: 1 of its first ones, 1 of its last ones, one
** with a small value, as a count or an index is one, or any.
*/
static uint32_t pick_word(const uint8_t *at, rules_rng_t *r, uint64_t len)
{
    const uint32_t words = (uint32_t)(len / 4u);
    const uint32_t kind = rules_below(r, 4);
    uint32_t most = kind == 0 && words > NEAR ? NEAR : words;
    uint32_t word = most ? rules_below(r, most) : 0;
    uint32_t v = 0;

    if (kind == 2 && words > FAR)
        word = words - 1u - rules_below(r, FAR);
    for (uint32_t i = 0; most && kind == 1 && i < LOOKS; i++) {
        memcpy(&v, at + 4ull * word, 4);
        if (v && v < SMALL)
            break;
        word = rules_below(r, most);
    }
    return (word);
}

/* Picks a section, mostly 1 of those that a delta holds in parts. */
static uint32_t pick_section(rules_rng_t *r, const spoil_t *p)
{
    static const uint32_t RECORDS[12] = { SPOIL_CHANGES, SPOIL_CHANGES,
        SPOIL_CHANGES, SPOIL_CHANGES, SPOIL_CHANGES, SPOIL_TABLES,
        SPOIL_TABLES, SPOIL_CELLS, SPOIL_CELLS, SPOIL_REFS, SPOIL_SYSTEMS,
        SPOIL_MESSAGES };

    if (p->how == SPOIL_RECORD)
        return (p->image ? RECORDS[p->turn % 12] : SPOIL_CELLS
            + p->turn % 3);
    if (!rules_below(r, 4))
        return (SPOIL_SPACE);
    if (rules_below(r, 4))
        return (2 + rules_below(r, 7));
    return (rules_below(r, RULES_SECTIONS + 1));
}

static void spoil_word(rules_bytes_t b, rules_rng_t *r, uint64_t at,
    enum spoil_value value)
{
    const uint64_t from = value == SPOIL_NEXT ? at + 4u : value == SPOIL_LAST
        ? at - 4u : at;
    uint32_t x;

    if (at + 4 > (uint64_t)b.len || from + 4 > (uint64_t)b.len)
        return;
    memcpy(&x, b.at + from, 4);
    if (value == SPOIL_ANY)
        x = change_word(x, r);
    if (value == SPOIL_ZERO || value == SPOIL_MOST)
        x = value == SPOIL_ZERO ? 0 : UINT32_MAX;
    memcpy(b.at + at, &x, 4);
}

static void add_length(rules_bytes_t b, uint64_t at, int64_t more)
{
    uint64_t len;

    memcpy(&len, b.at + at, 8);
    len += (uint64_t)more;
    memcpy(b.at + at, &len, 8);
}

/*
** Takes words out of a section, 1 to 8 or all the rest, or repeats them, and states the new lengths
** of the section and of the delta. So only the content of it is wrong.
*/
static void move_words(rules_bytes_t *b, const spoil_t *p, uint64_t head,
    uint64_t len, uint32_t n)
{
    uint64_t at = head + 16u + p->word / 2u * 8ull;
    uint64_t left = head + 16u + len - at;
    uint64_t bytes = 8ull * n < left ? 8ull * n : left / 8u * 8u;
    uint8_t *from = b->at + at;
    size_t rest = (size_t)((uint64_t)b->len - at);
    int64_t more = p->how == SPOIL_LONG ? (int64_t)bytes : -(int64_t)bytes;

    if (p->how == SPOIL_LONG)
        memmove(from + bytes, from, rest);
    else
        memmove(from, from + bytes, rest - (size_t)bytes);
    b->len += more;
    add_length(*b, head + 8u, more);
    add_length(*b, 24, more);
}

spoil_t spoil_pick(rules_rng_t *r, uint64_t trial)
{
    const uint32_t turn = (uint32_t)(trial / 2u);

    if (trial % 2)
        return ((spoil_t){ .how = SPOIL_RECORD, .image = turn % 3 > 0,
            .turn = turn % 3 ? turn / 3 * 2 + turn % 3 - 1 : turn / 3 });
    return ((spoil_t){ .how = (enum spoil_how)rules_below(r, SPOIL_RECORD),
        .image = !rules_below(r, 4) });
}

/* Gives a copy of the good delta with 1 fault, in 1 section of it. */
rules_bytes_t spoil_make(rules_bytes_t good, rules_rng_t *r, spoil_t *p)
{
    rules_bytes_t b = { calloc(1, (size_t)good.len + 64u), good.len };
    uint64_t head = 0;
    uint64_t len;
    bool rest;

    if (!b.at)
        return (b);
    memcpy(b.at, good.at, (size_t)good.len);
    p->section = p->how == SPOIL_HEAD ? p->section : pick_section(r, p);
    len = rules_section(good, p->section, &head);
    if (p->how == SPOIL_HEAD) {
        spoil_word(b, r, head + 16u + 4ull * p->word, p->value);
        return (b);
    }
    p->word = pick_word(good.at + (head ? head + 16u : 0), r, head
        ? len : 56);
    if (head && p->how == SPOIL_RECORD
        && spoil_record(b.at + head + 16u, len, p, r))
        return (b);
    rest = p->how == SPOIL_RECORD || !rules_below(r, 3);
    if (head && p->how == SPOIL_RECORD && p->image)
        p->word = 2 * (p->turn % 2 && len >= LAST ? (uint32_t)(len / 8u)
            - 1u - p->turn / 12u % (LAST / 8u) : rules_below(r,
            (uint32_t)(len / 8u) + 1u));
    if (head && p->how >= SPOIL_SHORT) {
        move_words(&b, p, head, len, p->how != SPOIL_LONG && rest ? REST
            : 1 + rules_below(r, 8));
        return (b);
    }
    head = head ? head + 16u : 0;
    spoil_word(b, r, head + 4ull * p->word, p->value);
    if (p->how == SPOIL_TWO)
        spoil_word(b, r, head + 4ull * (p->word + 1u + rules_below(r, 4)),
            SPOIL_ANY);
    return (b);
}
