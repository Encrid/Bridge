/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef BRIDGE_WORK_H
    #define BRIDGE_WORK_H

    #ifdef BRIDGE_TEST_BUILD
        #include <stdint.h>

void bridge_work(void);
uint64_t bridge_work_done(void);

        #define BRIDGE_WORK() bridge_work()
    #else
        #define BRIDGE_WORK() ((void)0)
    #endif

#endif
