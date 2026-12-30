/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef BRIDGE_SRC_STORAGE_MOVING_H
    #define BRIDGE_SRC_STORAGE_MOVING_H

    #include "storage_plan.h"

struct storage_moving {
    convert_t c;
    storage_plan_t plan;
    uint64_t sum;
};

void storage_fold_carriers(const convert_t *c);

[[nodiscard]] bool storage_fold_moves(storage_moving_t *v, bool tries);

#endif
