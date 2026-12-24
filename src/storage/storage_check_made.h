/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef BRIDGE_SRC_STORAGE_CHECK_MADE_H
    #define BRIDGE_SRC_STORAGE_CHECK_MADE_H

    #include "storage.h"
    #include "storage_read.h"

constexpr uint32_t BLOCKED = HELD - 1u;
constexpr uint32_t MADE = HELD - 2u;

bool storage_mark_made(storage_t *r, const module_t *m, const uint8_t *queued,
    bool undo);

#endif
