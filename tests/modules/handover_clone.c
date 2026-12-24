/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "handover.h"

static const uint32_t ITEMS[8] = { 11, 12, 13, 14, 15, 16, 17, 18 };

static uint32_t observer;
static uint32_t waits;

void handover_give(uint64_t id, uint32_t slot, uint32_t count)
{
    pack_t p = {};

    p.items.head = (bridge_items_t){ bridge_put(ITEMS, sizeof(ITEMS)),
        count };
    BRIDGE_ATTACH(id, slot, p);
}

/* Each entity of the first generation, from index first. */
uint32_t handover_clone(uint32_t first, uint32_t count)
{
    uint64_t from[16];
    const uint32_t out = bridge_take_scratch(8 * count);

    for (uint32_t i = 0; i < count; i++)
        from[i] = 1ull << 32 | (first + i);
    (void)bridge_clone(BRIDGE_STATE(bridge_clone_t, count,
        bridge_put(from, 8 * count), out));
    for (uint32_t i = 0; i < count; i++)
        handover_say("copy", acc_get_own_64(out + 8 * i), first + i);
    return (out);
}

/* The first argument has the index in 16 bits, then the generation. */
void handover_say(const char *text, uint64_t id, uint32_t value)
{
    bridge_log(BRIDGE_LOG_INFO, &(bridge_line_t){ text, 4,
        (uint32_t)(id >> 32) << 16 | (uint32_t)id, value });
}

void handover_wait(uint32_t slot, uint32_t count)
{
    bridge_term_t term = { slot, BRIDGE_READ, BRIDGE_AND, 0 };

    waits = count;
    observer = BRIDGE_OBSERVER("heard", BRIDGE_ON_ENTER, &term, 1, nullptr, 0,
        nullptr, 0);
}

BRIDGE_EXPORT(one) int one(void)
{
    return (0);
}

BRIDGE_EXPORT(two) int two(void)
{
    return (0);
}

void handover_clash(uint32_t slot)
{
    bridge_term_t term = { slot, BRIDGE_WRITE, BRIDGE_AND, 0 };

    BRIDGE_ADD_SYSTEM("one", "update", &term, 1, nullptr, 0, nullptr, 0);
    BRIDGE_ADD_SYSTEM("two", "update", &term, 1, nullptr, 0, nullptr, 0);
}

/* The first entity that it hears of is the first of those that it clones. */
BRIDGE_EXPORT(heard) int heard(void)
{
    const uint32_t count = waits;

    waits = 0;
    if (count && bridge_get_trigger_count(observer))
        (void)handover_clone(1, count);
    return (0);
}
