/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef TEST_STRAYED_H
    #define TEST_STRAYED_H

    #include <stdint.h>

/*
** What the module strayed and the rule of it draw from 1 seed: the terms of
** each system, and the bytes that each run of it changes with raw memory.
*/
enum strayed_type : uint32_t {
    STRAYED_ROW,
    STRAYED_BIT,
    STRAYED_NEAR,
    STRAYED_CELL,
    STRAYED_WORLD,
    STRAYED_TYPES
};

enum strayed_access : uint32_t {
    STRAYED_NONE,
    STRAYED_READS,
    STRAYED_WRITES
};

constexpr uint32_t STRAYED_SYSTEMS = 3;
constexpr uint32_t STRAYED_ENTITIES = 6;
constexpr uint32_t STRAYED_BYTES = 20;
constexpr uint32_t STRAYED_TEXT = 16;

typedef struct {
    bool made;
    bool flips;
    bool twice;
    uint32_t entity;
    uint32_t byte;
    uint8_t mask;
} strayed_poke_t;

static inline uint32_t strayed_draw(uint32_t seed, uint32_t at, uint32_t k)
{
    uint64_t x = ((uint64_t)seed << 32 | (at << 8 | k)) * 0x9e3779b97f4a7c15u;

    x = (x ^ x >> 31) * 0xbf58476d1ce4e5b9u;
    return ((uint32_t)(x >> 32));
}

static inline uint32_t strayed_access(uint32_t seed, uint32_t system,
    uint32_t type)
{
    return (strayed_draw(seed, system, 200 + type) % 3);
}

/*
** The change of a type by a run, from 1: of the first or the last byte. Or it
** is of the first bit of 2 words in a row, as a system that turns the sign of 2
** numbers does.
*/
static inline strayed_poke_t strayed_poke(uint32_t seed, uint32_t run,
    uint32_t system, uint32_t type)
{
    const uint32_t x = strayed_draw(seed, run * STRAYED_SYSTEMS + system,
        type);
    const bool twice = x >> 13 & 1;

    return ((strayed_poke_t){ .made = x % 3 == 0,
        .flips = type == STRAYED_BIT && x >> 4 & 1, .twice = twice,
        .entity = (x >> 5) % STRAYED_ENTITIES,
        .byte = twice ? 3 + (x >> 12 & 1) * 4 : x >> 12 & 1 ? STRAYED_BYTES
            - 1 : 0,
        .mask = twice ? 0x80 : (uint8_t)(1u + (x >> 16) % 255) });
}

static inline void strayed_change(uint8_t *value, const strayed_poke_t *p)
{
    value[p->byte] ^= p->mask;
    if (p->twice)
        value[p->byte + 8] ^= p->mask;
}

/* The change of a text by a run of the first system: a byte of the heap. */
static inline strayed_poke_t strayed_poke_text(uint32_t seed, uint32_t run)
{
    const uint32_t x = strayed_draw(seed, run, 100);

    return ((strayed_poke_t){ .made = x % 4 == 0,
        .entity = (x >> 5) % STRAYED_ENTITIES,
        .byte = (x >> 12) % STRAYED_TEXT, .mask = 1 });
}

/*
** Half of the seeds have a system late that runs alone. It changes a value of
** the sparse set before its attach, which is a barrier of its own.
*/
static inline bool strayed_alone(uint32_t seed)
{
    return (strayed_draw(seed, 0, 101) & 1);
}

static inline strayed_poke_t strayed_poke_late(uint32_t seed, uint32_t run)
{
    strayed_poke_t p = strayed_poke(seed, run, 0, 102);

    p.made = p.made && strayed_alone(seed);
    return (p);
}

/* An odd entity has no toggle, so the rows of the types are of 2 tables. */
static inline bool strayed_has(uint32_t entity, uint32_t type)
{
    return (type != STRAYED_BIT || entity % 2 == 0);
}

#endif
