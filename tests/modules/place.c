/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_schema.h"
#include "test_offsets.h"

#define BOX_FIELDS { BRIDGE_LIST(uint32_t, 1) items; }

BRIDGE_SCHEMA_STRUCT_TYPE(box_t, BOX_FIELDS);
BRIDGE_SCHEMA_STRUCT_DESC(box_t, BOX_FIELDS);

constexpr uint32_t BOXES = 6;

#if defined(PLACE_CRATE)
    #define PLACE_TYPE "place:Crate"
#else
    #define PLACE_TYPE "place:Box"
#endif

#if defined(PLACE_TURNED)
static const uint32_t SIZES[BOXES] = { 7, 2, 5, 3, 6, 4 };
#else
static const uint32_t SIZES[BOXES] = { 3, 5, 2, 7, 4, 6 };
#endif
static const uint32_t ITEMS[8] = { 1, 2, 3, 4, 5, 6, 7, 8 };

static uint32_t slot;
static uint32_t query;
static uint32_t frame[2];
static uint64_t ids[BOXES];

static void fill(uint32_t from, uint32_t step, uint32_t grow)
{
    box_t b = {};

    for (uint32_t i = from; i < BOXES; i += step) {
        if (!ids[i])
            ids[i] = bridge_spawn();
        b.items.head = (bridge_items_t){ bridge_put(ITEMS, sizeof(ITEMS)),
            SIZES[i] + grow };
        BRIDGE_ATTACH(ids[i], slot, b);
    }
}

static void play(uint32_t from)
{
    frame[from]++;
#if defined(PLACE_LOW)
    if (frame[from] == 1 && !from)
        fill(0, 1, 0);
#else
    if (frame[from] == 1)
        fill(from, 2, 0);
#endif
    if (frame[from] == 2 && from)
        bridge_detach(ids[1], slot);
    if (frame[from] == 3)
        fill(from, 2, 1);
}

BRIDGE_EXPORT(even) int even(void)
{
    play(0);
    return (0);
}

BRIDGE_EXPORT(odd) int odd(void)
{
    play(1);
    return (0);
}

BRIDGE_EXPORT(show) int show(void)
{
    uint64_t sum = 0;
    uint32_t low = UINT32_MAX;
    uint32_t high = 0;
    uint32_t at;

    for (uint32_t s = 0; s < bridge_get_span_count(query); s++) {
        uint32_t span = bridge_get_span(query, s);

        for (uint32_t r = 0; r < bridge_get_rows(span); r++) {
            acc_list_t l = acc_get_list(slot, bridge_get_span_table(span),
                r, (uint32_t)offsetof(box_t, items));

            at = (uint32_t)(l.items - BRIDGE_HEADER(heap_lo));
            sum = sum * 31 + at;
            low = at < low ? at : low;
            high = at > high ? at : high;
        }
    }
    BRIDGE_LOG(BRIDGE_LOG_INFO, "at", (uint32_t)sum, (uint32_t)(sum >> 32));
#if defined(PLACE_LOW)
    BRIDGE_LOG(BRIDGE_LOG_INFO, "low", low, high);
#else
    (void)low;
    (void)high;
#endif
    return (0);
}

static int declare(void)
{
    bridge_term_t t = { 0, BRIDGE_READ, BRIDGE_AND, 0 };
    uint32_t first;

    slot = BRIDGE_COMPONENT(PLACE_TYPE, box_t, BRIDGE_DELETE, BRIDGE_TABLE);
    t.slot = slot;
    first = BRIDGE_ADD_SYSTEM("even", "update", nullptr, 0, &slot, 1,
        nullptr, 0);
    (void)BRIDGE_ADD_SYSTEM("odd", "update", nullptr, 0, &slot, 1, &first,
        1);
    query = BRIDGE_ADD_SYSTEM("show", "present", &t, 1, nullptr, 0, nullptr,
        0);
    return (0);
}

BRIDGE_EXPORT(init) int init(void)
{
    frame[0] = 0;
    frame[1] = 0;
    for (uint32_t i = 0; i < BOXES; i++)
        ids[i] = 0;
    return (declare());
}

BRIDGE_EXPORT(reload) int reload(void)
{
    return (declare());
}

BRIDGE_EXPORT(shutdown) int shutdown(void)
{
    return (0);
}
