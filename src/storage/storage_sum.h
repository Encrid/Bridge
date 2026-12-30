/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef STORAGE_SUM_H
    #define STORAGE_SUM_H

    #include <string.h>

    #include "storage_inside.h"
    #include "storage_page.h"

    #ifdef BRIDGE_TEST_BUILD
[[nodiscard]] bool storage_hold_sum(const storage_t *r, uint64_t *sum);
    #endif

#endif
