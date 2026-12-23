/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef TEST_SLICED_H
    #define TEST_SLICED_H

    #include "test_offsets.h"

int sliced_register(uint8_t own);
void sliced_find(void);
void sliced_fill(void);

BRIDGE_EXPORT(shutdown) int shutdown(void);
BRIDGE_EXPORT(reload) int reload(void);

#endif
