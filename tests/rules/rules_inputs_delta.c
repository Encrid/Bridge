/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#define INPUTS_OWN
#include "rules.h"

/*
** A delta holds only what changed since its tick: docs/extern/bridge.h.md,
** *bridge_take_delta*. These functions read the references, the heap and the
** shares of a delta, and compare them with the image from before it. The form
** of a section is in docs/intern/storage/storage_image.h.md.
*/
enum { DELTA_WORLD = 1, DELTA_INDEX = 2, DELTA_REFS = 6, DELTA_SPACE = 7 };

typedef struct {
    const uint8_t *was;
    const uint8_t *is;
} delta_pair_t;

/* A share goes in chunks of this many bytes. */
constexpr uint32_t DELTA_CHUNK = 64;

static uint32_t read_u32(const uint8_t *at)
{
    uint32_t v;

    memcpy(&v, at, sizeof(v));
    return (v);
}

static uint64_t read_u64(const uint8_t *at)
{
    uint64_t v;

    memcpy(&v, at, sizeof(v));
    return (v);
}

static const uint8_t *find_section(rules_bytes_t image, uint32_t id)
{
    uint64_t at;

    (void)rules_section(image, id, &at);
    if (!at)
        inputs_break("gives an image with no section", id + 1ull, 0);
    return (at ? image.at + at + 16 : nullptr);
}

static uint64_t get_len(rules_bytes_t image, uint32_t id)
{
    uint64_t at;

    return (rules_section(image, id, &at));
}

/* An entry of an image: the target, the holder, the type and the links. */
static const uint8_t *get_entry(const uint8_t *refs, uint32_t i)
{
    return (refs + 16 + 32ull * (i - 1));
}

static bool is_free(const uint8_t *entry)
{
    return (read_u32(entry + 12) == UINT32_MAX);
}

/* The sum of the types and the targets of a holder. */
static uint64_t sum_holder(const uint8_t *refs, uint32_t holder)
{
    const uint32_t n = read_u32(refs);
    uint64_t sum = 0;
    uint64_t v;

    for (uint32_t i = 1; i < n; i++) {
        const uint8_t *entry = get_entry(refs, i);

        if (is_free(entry) || read_u32(entry + 8) != holder)
            continue;
        v = (uint64_t)read_u32(entry + 12) << 48;
        v = (v ^ read_u64(entry)) * 0x9e3779b97f4a7c15ull;
        sum += (v ^ v >> 31) | 1;
    }
    return (sum);
}

/* Tells if each holder of a target has the references that it had. */
static bool is_target_same(const delta_pair_t *p, uint64_t target)
{
    bool same = true;

    for (uint32_t k = 0; k < 2; k++) {
        const uint8_t *refs = k ? p->is : p->was;
        const uint32_t n = read_u32(refs);

        for (uint32_t i = 1; same && i < n; i++) {
            const uint8_t *entry = get_entry(refs, i);
            const uint32_t holder = read_u32(entry + 8);

            if (!is_free(entry) && read_u64(entry) == target)
                same = sum_holder(p->was, holder) == sum_holder(p->is, holder);
        }
    }
    return (same);
}

static void judge_refs(const delta_pair_t *p, rules_bytes_t delta)
{
    const uint8_t *refs = find_section(delta, DELTA_REFS);
    const uint32_t runs = read_u32(refs + 12) ? read_u32(refs + 16) : 0;
    const uint8_t *at = refs + 24;

    for (uint32_t k = 0; k < runs; k++) {
        const uint32_t n = read_u32(at + 4);

        for (uint32_t i = 0; i < n; i++) {
            const uint8_t *entry = at + 8 + 32ull * i;

            if (!is_free(entry) && is_target_same(p, read_u64(entry)))
                inputs_doubt(read_u32(entry + 8));
        }
        at += 8 + 32ull * n;
    }
}

/* The list of the blocks of the heap, after the 3 regions of the section. */
static const uint8_t *find_heap(rules_bytes_t image)
{
    const uint8_t *at = find_section(image, DELTA_SPACE);

    at += 8 + 8ull * read_u32(at);
    at += 8 + 8ull * read_u32(at) + 8;
    return (at + 8 + 8ull * read_u32(at));
}

/* The block that an entry of a delta was before, or null, and the last one. */
static const uint8_t *find_block(rules_bytes_t was, const uint8_t *block,
    uint32_t *last)
{
    const uint8_t *at = find_heap(was);
    const uint32_t n = read_u32(at);

    *last = 0;
    at += 8;
    for (uint32_t i = 0; i < n; i++) {
        if (!memcmp(at, block + 4, 8) && read_u32(at + 16) == read_u32(block
            + 12) && read_u64(at + 8) == read_u64(block + 16))
            return (at);
        *last = read_u32(at);
        at += 24 + read_u32(at + 4);
    }
    return (nullptr);
}

/*
** An entry tells a block with other bytes, or a block whose neighbor before it
** is another one. Such a neighbor went away, or has an entry of its own.
*/
static void judge_heap(rules_bytes_t was, rules_bytes_t delta)
{
    const uint8_t *heap = find_heap(delta);
    const uint32_t n = read_u32(heap + 8) ? read_u32(heap + 16) : 0;
    const uint8_t *at = heap + 24;
    const uint8_t *old;
    uint32_t listed = 0;
    uint32_t last;

    for (uint32_t i = 0; i < n; i++) {
        const uint32_t len = read_u32(at + 24) ? read_u32(at + 8) : 0;

        old = find_block(was, at, &last);
        if (old && (len ? !memcmp(old + 24, at + 32, len)
            : last == read_u32(at) && (!last || last != listed)))
            inputs_break("gives a delta with a block that stays, at",
                read_u32(at + 4), 0);
        listed = old ? 0 : read_u32(at + 4);
        at += 32 + len;
    }
}

/* What comes in parts is shorter than the whole of it. */
static void judge_len(uint64_t is, uint64_t whole, bool parted)
{
    if (is > whole || (parted && is == whole))
        inputs_break("gives a delta with parts that are not shorter than "
            "the whole", is, whole);
}

/* The bytes of the entries, or those of the blocks of an image. */
static uint64_t get_blocks_len(const uint8_t *at, uint32_t n, bool entries)
{
    uint64_t len = 0;

    for (uint32_t i = 0; i < n; i++)
        len += entries ? 32ull + (read_u32(at + len + 24)
            ? read_u32(at + len + 8) : 0) : 24ull + read_u32(at + len + 4);
    return (len);
}

/*
** Each chunk in the runs of a range has other bytes than before. Gives the end
** of the runs.
*/
static const uint8_t *judge_range(const uint8_t *was, uint32_t use,
    const uint8_t *at)
{
    const uint32_t runs = read_u32(at);

    at += 8;
    for (uint32_t k = 0; k < runs; k++) {
        const uint32_t from = read_u32(at) * DELTA_CHUNK;
        const uint32_t to = from + read_u32(at + 4) * DELTA_CHUNK;

        at += 8;
        for (uint32_t c = from; c < to && c < use; c += DELTA_CHUNK) {
            const uint32_t n = use - c < DELTA_CHUNK ? use - c : DELTA_CHUNK;

            if (!memcmp(was + c, at, n))
                inputs_break("gives a delta with a chunk of a share that "
                    "stays, at", c, 0);
            at += n;
        }
    }
    return (at);
}

/* The shares follow the heap. Each one has a head, and then its ranges. */
static void judge_shares(rules_bytes_t was, rules_bytes_t delta)
{
    const uint8_t *end = find_section(was, DELTA_SPACE)
        + get_len(was, DELTA_SPACE);
    const uint8_t *old = find_heap(was);
    const uint8_t *at = find_heap(delta);
    const bool parted = read_u32(at + 8) != 0;
    const uint32_t n = read_u32(at + (parted ? 16 : 0));

    old += 8 + get_blocks_len(old + 8, read_u32(old), false);
    at += parted ? 24 : 16;
    at += get_blocks_len(at, n, parted) + 8;
    if (!read_u32(at - 8))
        return;
    while (old < end) {
        const uint32_t head[3] = { read_u32(old), read_u32(old + 4),
            read_u32(old + 8) };

        old += 16;
        at += 16;
        for (uint32_t i = 0; i < head[0]; i++) {
            const uint32_t use = i + 1 < head[1] ? read_u32(old + 4)
                : i + 1 == head[1] ? head[2] - read_u32(old) : 0;

            at = judge_range(old + 8, use, at + 8);
            old += 8 + use;
        }
    }
}

static void judge_lens(rules_bytes_t after, rules_bytes_t delta)
{
    const uint8_t *index = find_section(delta, DELTA_INDEX);
    const uint8_t *refs = find_section(delta, DELTA_REFS);
    const uint8_t *heap = find_heap(delta);
    const uint8_t *all = find_heap(after);

    judge_len(get_len(delta, DELTA_INDEX), get_len(after, DELTA_INDEX) + 8,
        !read_u32(index + 12));
    judge_len(get_len(delta, DELTA_REFS), get_len(after, DELTA_REFS),
        read_u32(refs + 12) != 0);
    if (read_u32(heap + 8))
        judge_len(8 + get_blocks_len(heap + 24, read_u32(heap + 16), true),
            get_blocks_len(all + 8, read_u32(all), false), true);
}

/*
** A phase of more than 1 barrier can change a thing at one and change it back
** at the next, so the claims are for the phases of 1 barrier.
*/
void inputs_judge_delta(rules_bytes_t before, rules_bytes_t after,
    rules_bytes_t delta)
{
    static const uint32_t READ[4] = { DELTA_WORLD, DELTA_INDEX, DELTA_REFS,
        DELTA_SPACE };
    const delta_pair_t refs = { find_section(before, DELTA_REFS),
        find_section(after, DELTA_REFS) };
    bool whole = true;

    for (uint32_t i = 0; i < 4; i++)
        whole = find_section(before, READ[i]) && find_section(after, READ[i])
            && find_section(delta, READ[i]) && whole;
    if (!whole)
        return;
    judge_lens(after, delta);
    if (read_u32(find_section(after, DELTA_WORLD)) != 1
        + read_u32(find_section(before, DELTA_WORLD)))
        return;
    judge_refs(&refs, delta);
    judge_heap(before, delta);
    judge_shares(before, delta);
}
