/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>

#include "rules_size.h"

constexpr uint32_t INDEX = 2;

/* A list has a cell of 2 words. queued:Bag has 2 lists, and no other type. */
constexpr uint32_t LIST = 8;
constexpr uint32_t BAG = 32;

/* Each holder of a run has another value or another bit than before. */
static bool check_slot(rules_read_t *d, const size_column_t *was)
{
    uint32_t v[2];
    uint32_t *run;

    (void)rules_read_words(d, v);
    run = (uint32_t *)(void *)d->at;
    spoil_read_runs(d, v[1], was->size, was->bits);
    return (v[0] == 1 && !d->past && size_find_same(run, v[1], was, nullptr)
        < 0);
}

static bool check_type(rules_read_t *was, rules_read_t *d, uint32_t kept,
    uint32_t size, uint32_t holders)
{
    size_column_t old = { .count = holders, .size = size };
    uint32_t one[2];
    uint32_t v[4];
    bool ok = true;

    (void)rules_read_words(was, v);
    (void)rules_read_words(d, v + 2);
    if (kept == BRIDGE_DIRECT_INDEXED) {
        old.bits = rules_read(was, 8 * ((holders + 63ull) / 64u));
        old.values = rules_read(was, (uint64_t)size * holders);
        ok = !was->past && check_slot(d, &old);
    }
    if (kept == BRIDGE_SINGLETON) {
        old.count = 1;
        (void)rules_read_words(was, one);
        (void)rules_read(was, one[0] ? size : 0);
        (void)rules_read_words(d, one);
        (void)rules_read(d, one[0] ? size : 0);
    }
    if (!v[3])
        return (ok);
    old.size = size == BAG ? 2 * LIST : LIST;
    old.bits = nullptr;
    old.values = rules_read(was, (uint64_t)old.size * old.count);
    return (ok && !was->past && check_slot(d, &old));
}

/*
** A cell of a delta is another one than in the image that it follows, or its
** entity is past the index of that image. The value of a singleton always
** comes: docs/extern/bridge.h.md, *bridge_take_delta*.
*/
bool size_check_cells(const rules_bytes_t b[3], char *why, size_t room)
{
    static spoil_kinds_t k;
    rules_read_t was = rules_open_section(b[0], SPOIL_CELLS);
    rules_read_t d = rules_open_section(b[1], SPOIL_CELLS);
    rules_read_t index = rules_open_section(b[0], INDEX);
    uint32_t high[2];
    uint32_t n[2];

    spoil_read_kinds(b[0], &k);
    (void)rules_read_words(&index, high);
    (void)rules_read_words(&d, n);
    for (uint32_t i = 0; n[0] && i < SPOIL_IDS; i++) {
        snprintf(why, room, "the cells of type %u hold one with no change",
            i);
        if (k.kept[i] && !check_type(&was, &d, k.kept[i], k.size[i],
            high[0]))
            return (false);
    }
    snprintf(why, room, "%llu bytes follow the cells", (unsigned long long)
        d.left);
    return (n[0] && !d.left && !d.past && !was.past);
}
