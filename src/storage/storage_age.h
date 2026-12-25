/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef BRIDGE_SRC_STORAGE_AGE_H
    #define BRIDGE_SRC_STORAGE_AGE_H

    #include "storage_since.h"

static inline void age_list(uint32_t *stamps, size_t count, uint32_t now)
{
    for (size_t i = 0; stamps && i < count; i++)
        if (now - stamps[i] > STAMP_AGE)
            stamps[i] = now - STAMP_AGE;
}

void storage_age_marks(storage_t *r);

#endif
