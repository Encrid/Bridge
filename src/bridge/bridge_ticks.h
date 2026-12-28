/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef BRIDGE_TICKS_H
    #define BRIDGE_TICKS_H

    #include <stdint.h>

    #ifdef BRIDGE_TEST_BUILD

uint32_t bridge_ticks_step(void);
void bridge_ticks_set(uint32_t step);
uint32_t bridge_publishes_step(void);
void bridge_publishes_set(uint32_t step);

        #define BRIDGE_TICKS() bridge_ticks_step()
        #define BRIDGE_PUBLISHES() bridge_publishes_step()
    #else
        #define BRIDGE_TICKS() 1u
        #define BRIDGE_PUBLISHES() 1u
    #endif

#endif
