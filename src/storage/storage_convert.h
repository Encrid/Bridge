/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef BRIDGE_SRC_STORAGE_CONVERT_H
    #define BRIDGE_SRC_STORAGE_CONVERT_H

    #include "storage_inside.h"

[[nodiscard]] bool storage_fold_moves(const convert_t *c);

void storage_unmake_tables(storage_t *r, uint32_t high, uint32_t first,
    uint32_t dirty);

#endif
