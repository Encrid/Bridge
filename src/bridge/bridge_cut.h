/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef BRIDGE_CUT_H
    #define BRIDGE_CUT_H

    #include <stdint.h>

    #ifdef BRIDGE_TEST_BUILD
        #include "bridge_cuts.def"

uint32_t bridge_cut_now(void);
int bridge_cut_select(const char *name);
const char *bridge_cut_name(void);
void bridge_cut_count(uint32_t rounds, uint32_t most, const char *what);

        #define BRIDGE_CUT(n) (bridge_cut_now() == BRIDGE_CUT_ID_##n)
        #define BRIDGE_ROUNDS(n, most, what) bridge_cut_count(n, most, what)
    #else
        #define BRIDGE_CUT(n) false
        #define BRIDGE_ROUNDS(n, most, what) ((void)(n))
    #endif

#endif
