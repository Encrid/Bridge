/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "test_offsets.h"
#include "offsets_idle.h"

#if defined(LAID_MOVED)
constexpr uint32_t LAID_SHIFT = 4;
#else
constexpr uint32_t LAID_SHIFT = 0;
#endif

static const uint32_t LAID_AT[7] = { 0, 4, 64, 68, 72, 132, 148 };

#ifdef LAID_WHOLE
TEST_EXPORT void test_header_whole(void)
{
}
#endif

#ifdef LAID_GROWN
TEST_EXPORT void test_header_grown(void)
{
}
#endif

BRIDGE_EXPORT(init) int init(void)
{
    uint32_t i = 0;

    while (i < 7) {
        BRIDGE_LOG(BRIDGE_LOG_INFO, "at", LAID_AT[i],
            acc_get_own_32(LAID_AT[i] + LAID_SHIFT));
        i++;
    }
    return (0);
}
