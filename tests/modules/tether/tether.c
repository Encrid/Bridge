/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "tether.h"

uint32_t tether_link;
uint32_t tether_many;
uint32_t tether_mark;
uint32_t tether_boss;
uint32_t tether_spot;

static void declare_all(void)
{
    tether_link = BRIDGE_COMPONENT("tether:link_t", link_t, BRIDGE_STRIP,
        BRIDGE_TABLE);
    tether_many = BRIDGE_COMPONENT("tether:many_t", many_t, BRIDGE_SWEEP,
        BRIDGE_TABLE);
    tether_mark = BRIDGE_DECLARE_AS(BRIDGE_STRUCT, "tether:mark_t", mark_t,
        BRIDGE_STRIP, BRIDGE_TABLE, BRIDGE_ON_DESTROY_KEEP);
    tether_boss = BRIDGE_COMPONENT("tether:boss_t", boss_t, BRIDGE_STRIP,
        BRIDGE_SINGLETON);
    tether_spot = BRIDGE_COMPONENT("tether:spot_t", mark_t, BRIDGE_SWEEP,
        BRIDGE_TABLE);
#ifdef SINGLE
    (void)BRIDGE_COMPONENT("tether:one_t", link_t, BRIDGE_STRIP,
        BRIDGE_SINGLETON);
#endif
}

static int start(void)
{
    bridge_term_t terms[3] = {{ 0, BRIDGE_READ, BRIDGE_OPTIONAL, 0 },
        { 0, BRIDGE_READ, BRIDGE_OPTIONAL, 0 },
        { 0, BRIDGE_READ, BRIDGE_OPTIONAL, 0 }};
    uint32_t changes[5];

    declare_all();
    terms[0].slot = tether_link;
    terms[1].slot = tether_many;
    terms[2].slot = tether_mark;
#ifdef WRITE
    terms[0].access = BRIDGE_WRITE;
#endif
    changes[0] = tether_link;
    changes[1] = tether_many;
    changes[2] = tether_mark;
    changes[3] = tether_boss;
    changes[4] = tether_spot;
    BRIDGE_ADD_SYSTEM("step", "update", terms, 3, changes, 5, nullptr, 0);
    return (0);
}

BRIDGE_EXPORT(init) int init(void)
{
    tether_frame = 0;
    return (start());
}

BRIDGE_EXPORT(reload) int reload(void)
{
    return (start());
}

BRIDGE_EXPORT(shutdown) int shutdown(void)
{
    return (0);
}
