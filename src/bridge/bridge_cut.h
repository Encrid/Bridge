/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef BRIDGE_CUT_H
    #define BRIDGE_CUT_H

    #ifdef BRIDGE_TEST_BUILD
bool bridge_cut_is(const char *name);
int bridge_cut_select(const char *name);
const char *bridge_cut_name(void);

        #define BRIDGE_CUT(n) bridge_cut_is(#n)
    #else
        #define BRIDGE_CUT(n) false
    #endif

#endif
