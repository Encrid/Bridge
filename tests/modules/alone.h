/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef TEST_ALONE_H
    #define TEST_ALONE_H

    #include "test_offsets.h"

int alone_register(void);
BRIDGE_EXPORT(init) int init(void);
BRIDGE_EXPORT(shutdown) int shutdown(void);
BRIDGE_EXPORT(reload) int reload(void);

#endif
