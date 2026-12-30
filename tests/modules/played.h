/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef TEST_PLAYED_H
    #define TEST_PLAYED_H

    #include <stdint.h>
    #include <string.h>

/*
** What a rule and the module planned share: the calls of a plan, and the
** layouts of its types with the value that a seed gives. Both sides make a
** value with this code, so the rule knows each byte that the module handed
** over. An entity is named by its turn: 0 is the id 0, and n is the n-th
** entity that the module made.
*/
enum played_call : uint32_t {
    PLAYED_SPAWN,
    PLAYED_DESTROY,
    PLAYED_ATTACH,
    PLAYED_DETACH,
    PLAYED_CLONE,
    PLAYED_RESIZE,
    PLAYED_SEND,
    PLAYED_HOLDERS,
    PLAYED_CALLS,
    PLAYED_FIND
};

constexpr uint32_t PLAYED_WORDS = 4;
constexpr uint32_t PLAYED_MADE = 320;
constexpr uint32_t PLAYED_SIZE = 32;
constexpr uint32_t PLAYED_ITEMS = 32;
constexpr uint32_t PLAYED_LAYOUTS = 8;
constexpr uint32_t PLAYED_OLD = 1000;
constexpr uint32_t PLAYED_PAST = 1001;
constexpr uint32_t PLAYED_NEXT = 1010;
constexpr uint32_t PLAYED_BACK = 1020;

enum played_ref : uint8_t {
    PLAYED_KEEP = 1,
    PLAYED_CLEAR = 2,
    PLAYED_CASCADE = 3
};

/* A list has room items in the row, and its head is at list - 1. */
typedef struct {
    const char *desc;
    uint8_t size;
    uint8_t align;
    uint8_t plain[3];
    uint8_t ref_at[3];
    enum played_ref ref[3];
    uint8_t list;
    uint8_t room;
    uint8_t item;
} played_layout_t;

static const played_layout_t PLAYED[PLAYED_LAYOUTS] = {
    { .desc = "", .align = 1 },
    { .desc = "{ uint32_t a; }", .size = 4, .align = 4, .plain = { 1 } },
    { .desc = "{ uint64_t a; uint8_t b; }", .size = 16, .align = 8,
        .plain = { 1, 9 } },
    { .desc = "{ bridge_ref_clear_t a; bridge_ref_cascade_t b; "
        "bridge_ref_keep_t c; }", .size = 24, .align = 8,
        .ref_at = { 0, 8, 16 },
        .ref = { PLAYED_CLEAR, PLAYED_CASCADE, PLAYED_KEEP } },
    { .desc = "{ struct { bridge_items_t head; uint16_t items[3]; } l; "
        "uint32_t b; }", .size = 20, .align = 4, .plain = { 17 },
        .list = 1, .room = 3, .item = 2 },
    { .desc = "{ uint32_t a; bridge_ref_clear_t b[2]; }", .size = 24,
        .align = 8, .plain = { 1 }, .ref_at = { 8, 16 },
        .ref = { PLAYED_CLEAR, PLAYED_CLEAR } },
    { .desc = "{ uint64_t a; bridge_text_t t; }", .size = 16, .align = 8,
        .plain = { 1 }, .list = 9, .room = 0, .item = 1 },
    { .desc = "{ uint8_t a[3]; }", .size = 3, .align = 1, .plain = { 1 } }
};

static inline uint32_t played_mix(uint32_t seed, uint32_t k)
{
    uint32_t x = seed * 0x9e3779b1u + k * 0x85ebca77u + 1;

    x ^= x >> 15;
    x *= 0x2c1b3c6du;
    x ^= x >> 12;
    return (x);
}

/* Gives how many items the value of a seed has in its list. */
static inline uint32_t played_count(const played_layout_t *l, uint32_t seed)
{
    return (l->list && seed ? played_mix(seed, 9) % (2u * l->room + 6u) : 0);
}

static inline void played_items(uint8_t *out, const played_layout_t *l,
    uint32_t seed)
{
    const uint32_t len = played_count(l, seed) * l->item;

    for (uint32_t i = 0; i < len; i++)
        out[i] = (uint8_t)played_mix(seed, 100 + i);
}

/*
** The value of a seed, with an empty list. The seed 0 gives zeros. A reference
** often names what the one before it names, or one of the first entities.
*/
static inline void played_fill(uint8_t *out, const played_layout_t *l,
    uint32_t seed, const uint64_t *made, uint32_t count)
{
    uint32_t pick = 0;

    memset(out, 0, PLAYED_SIZE);
    for (uint32_t i = 0; seed && i < 3 && l->plain[i]; i++)
        out[l->plain[i] - 1] = (uint8_t)played_mix(seed, i);
    for (uint32_t i = 0; seed && i < 3 && l->ref[i]; i++) {
        if (!i || played_mix(seed, 30 + i) % 3)
            pick = played_mix(seed, 20 + i) % (played_mix(seed, 40 + i) % 2
                ? count + count / 2 + 1 : 4);
        if (pick < count)
            memcpy(out + l->ref_at[i], &made[pick], sizeof(*made));
    }
}

/*
** The id of an entity, or an id that no entity has. A turn from PLAYED_NEXT
** is the id that a next entity gets, if its index is new: a module can guess
** it before Bridge gives it. One from PLAYED_BACK is an id before the last
** one, which another instance of the module can hold.
*/
static inline uint64_t played_id(const uint64_t *made, uint32_t count,
    uint32_t turn)
{
    if (turn < count)
        return (made[turn]);
    if (turn >= PLAYED_BACK)
        return (made[count - 1] - 1 - (turn - PLAYED_BACK));
    if (turn >= PLAYED_NEXT)
        return (made[count - 1] + 1 + turn - PLAYED_NEXT);
    if (turn == PLAYED_OLD)
        return (made[count - 1] + (7ull << 32));
    return ((1ull << 32) + 0xFFFFFFu);
}

#endif
