/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "test_offsets.h"
#include "offsets_idle.h"
#include "shown.h"
#include "finder.h"

static uint32_t g_counting;

BRIDGE_EXPORT(count) int count(void)
{
    uint32_t spans = bridge_get_span_count(g_counting);
    uint32_t rows = 0;

    for (uint32_t s = 0; s < spans; s++)
        rows += bridge_get_rows(bridge_get_span(g_counting, s));
    BRIDGE_LOG(BRIDGE_LOG_INFO, "rows", rows, spans);
#if defined(FIND_LATE) || defined(FIND_TWICE)
    test_say_late();
#endif
    return (0);
}

static void find_all(uint32_t *pos)
{
    uint32_t again;
    uint32_t cell = bridge_find(BRIDGE_STATE(bridge_lookup_t, 0, 0, 0, 0,
        0));

    *pos = test_find_name("shown:Pos", 9);
    again = test_find_name("shown:Pos", 9);
    BRIDGE_LOG(BRIDGE_LOG_INFO, "found", *pos, again);
    BRIDGE_LOG(BRIDGE_LOG_INFO, "by index", cell,
        test_find_name("shown:Gone", 10));
    BRIDGE_LOG(BRIDGE_LOG_INFO, "not granted", test_find_name("shown:Mark", 10),
        0);
}

BRIDGE_EXPORT(init) int init(void)
{
    pos_t p = { 4, 4 };
    uint32_t pos;
    bridge_term_t one[1] = {{ 0, BRIDGE_READ, BRIDGE_AND, 0 }};

#ifdef FIND_BAD
    (void)bridge_find(UINT32_MAX);
#endif
    find_all(&pos);
    one[0].slot = pos;
    g_counting = BRIDGE_ADD_SYSTEM("count", "present", one, 1, nullptr, 0,
        nullptr, 0);
#ifdef FIND_TWICE
    test_add_twin();
#endif
#ifdef FIND_HEARD
    test_add_heard(pos);
#endif
    BRIDGE_ATTACH(bridge_spawn(), pos, p);
    return (0);
}
