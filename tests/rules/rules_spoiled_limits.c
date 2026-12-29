/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdlib.h>
#include <string.h>

#include "rules_spoiled.h"

/*
** Numbers of an image that are exactly at a limit. The first number that is
** too large gets the text of its own check, and not the one of a check after
** it, which reads what the number names. The last number that fits is taken.
*/
constexpr uint32_t NONE = UINT32_MAX;
constexpr uint32_t ATTACH = 2;
constexpr uint32_t DYING = 1u << 31;
constexpr uint32_t STEP = 16;
constexpr uint32_t PLACES = 2048;

/* The first id that a module holds is the first one after the entities. */
static bool limit_id(rules_bytes_t *b, const spoil_marks_t *m)
{
    uint64_t len;
    uint32_t *module = spoil_body(*b, SPOIL_CHANGES, &len);

    (void)m;
    if (module[6])
        module[8] = REFUSED_ENTITIES;
    return (module[6] != 0);
}

/* The first module has as many failures as a module can state. */
static bool limit_failures(rules_bytes_t *b, const spoil_marks_t *m)
{
    uint64_t len;
    uint32_t *module = spoil_body(*b, SPOIL_CHANGES, &len);

    (void)m;
    module[4] = NONE;
    module[5] = NONE / 2;
    return (true);
}

/* A word of the first reference in use is the first id after the entities. */
static bool limit_ref(rules_bytes_t *b, uint32_t word)
{
    uint64_t len;
    uint32_t *refs = spoil_body(*b, SPOIL_REFS, &len);
    uint32_t *entry = refs + 4 - 8;
    uint32_t used = 1;

    while (used < refs[0] && entry[8ull * used + 3] == NONE)
        used++;
    if (used < refs[0])
        entry[8ull * used + word] = REFUSED_ENTITIES;
    return (used < refs[0]);
}

static bool limit_target(rules_bytes_t *b, const spoil_marks_t *m)
{
    (void)m;
    return (limit_ref(b, 0));
}

static bool limit_holder(rules_bytes_t *b, const spoil_marks_t *m)
{
    (void)m;
    return (limit_ref(b, 2));
}

/* The last gap of a region ends where the use of the region ends. */
static bool limit_gap(rules_bytes_t *b, const spoil_marks_t *m)
{
    uint64_t len;
    uint32_t *first = spoil_body(*b, SPOIL_SPACE, &len);

    (void)m;
    for (uint32_t region = 0; region < 3; region++) {
        uint32_t *at = first;
        const uint32_t count = spoil_region(&at, region)[0];

        if (!count)
            continue;
        at[2 * count + 1] = at[1] - at[2 * count];
        return (true);
    }
    return (false);
}

/* The section ends in the last gap of the columns. */
static bool limit_gaps(rules_bytes_t *b, const spoil_marks_t *m)
{
    uint64_t len;
    uint32_t *space = spoil_body(*b, SPOIL_SPACE, &len);

    (void)m;
    spoil_end(b, space, len, 2 + 2ull * space[0]);
    return (true);
}

/* The columns are in use up to their last byte, which holds nothing. */
static bool limit_columns(rules_bytes_t *b, const spoil_marks_t *m)
{
    uint64_t len;

    spoil_body(*b, SPOIL_SPACE, &len)[1] = m->columns;
    return (true);
}

/*
** The columns have more gaps than a world has room for: each second step after
** the last place is one. The apply writes them before it counts the space.
*/
static bool limit_places(rules_bytes_t *b, const spoil_marks_t *m)
{
    uint64_t len;
    uint32_t *space = spoil_body(*b, SPOIL_SPACE, &len);
    const uint32_t used = space[1];
    const uint64_t more = 8ull * PLACES;
    const uint64_t past = (uint64_t)(b->at + b->len - (uint8_t *)space);
    const bool fits = used + 2ull * PLACES * STEP + STEP <= m->columns;
    uint8_t *at = fits ? realloc(b->at, (uint64_t)b->len + more) : nullptr;
    uint32_t *gap;

    if (!at)
        return (false);
    space = (uint32_t *)(void *)(at + b->len - past);
    b->at = at;
    b->len += (int64_t)more;
    gap = space + 2 + 2ull * space[0];
    memmove(gap + 2ull * PLACES, gap, past - 4u * (2 + 2ull * space[0]));
    for (uint32_t i = 0; i < PLACES; i++) {
        gap[2ull * i] = used + (2 * i + 1) * STEP;
        gap[2ull * i + 1] = STEP;
    }
    space[0] += PLACES;
    space[1] = used + (2 * PLACES + 1) * STEP;
    len += more;
    memcpy(space - 2, &len, 8);
    len = (uint64_t)b->len;
    memcpy(b->at + 24, &len, 8);
    return (true);
}

/* The first block of the heap has the first type after the last one. */
static bool limit_type(rules_bytes_t *b, const spoil_marks_t *m)
{
    const spoil_heap_t h = spoil_heap(*b);

    if (h.count)
        h.block[4] = (h.block[4] & DYING) | m->types;
    return (h.count != 0);
}

/* A queued attach has no type and no bytes, so no value follows it. */
static bool limit_change(rules_bytes_t *b, const spoil_marks_t *m)
{
    uint64_t len;
    uint8_t *changes = (uint8_t *)spoil_body(*b, SPOIL_CHANGES, &len);
    uint32_t *at = spoil_queued(changes, len, ATTACH);

    (void)m;
    if (!at)
        return (false);
    at[2] = NONE;
    at[4] = 0;
    return (true);
}

static const spoil_fact_t FACTS[] = {
    { limit_id, "a spawn block holds an id outside the entities" },
    { limit_failures, SPOIL_TAKEN },
    { limit_target, "a reference points outside its pool" },
    { limit_holder, "a reference points outside its pool" },
    { limit_gap, "a gap of free space breaks the order of the gaps" },
    { limit_gaps, "it ends inside the section" },
    { limit_columns, "a part of the shared memory is no gap" },
    { limit_places, "a part of the shared memory is no gap" },
    { limit_type, "a block of the heap is outside the heap or out" },
    { limit_change, "a queued change breaks a rule of its op" },
};

const char *spoil_limit(uint32_t i, rules_bytes_t *b, const spoil_marks_t *m)
{
    constexpr uint32_t COUNT = sizeof(FACTS) / sizeof(*FACTS);

    if (i >= COUNT)
        return (spoil_link(i - COUNT, b));
    return (FACTS[i].spoil(b, m) ? FACTS[i].text : "");
}
