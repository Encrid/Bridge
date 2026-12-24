/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef BRIDGE_CLAIM_H
    #define BRIDGE_CLAIM_H

    #ifdef BRIDGE_TEST_BUILD
void bridge_claim(bool holds);

        #define BRIDGE_CLAIM(x) bridge_claim(x)
    #else
        #define BRIDGE_CLAIM(x) ((void)0)
    #endif

#endif
