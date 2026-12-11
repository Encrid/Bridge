/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "copier.h"

uint32_t copier_slot[TYPES];
uint32_t copier_query[2];

static void declare_all(void)
{
    copier_slot[BODY] = BRIDGE_COMPONENT("copier:body_t", body_t,
        BRIDGE_DELETE, BRIDGE_TABLE);
    copier_slot[WHEEL] = BRIDGE_COMPONENT("copier:wheel_t", wheel_t,
        BRIDGE_DELETE, BRIDGE_TABLE);
    copier_slot[PREFAB] = BRIDGE_DECLARE_TAG("copier:prefab", BRIDGE_DELETE,
        BRIDGE_TABLE);
    copier_slot[GPU] = BRIDGE_DECLARE_AS(BRIDGE_STRUCT, "copier:gpu_t",
        body_t, BRIDGE_DELETE, BRIDGE_TABLE, BRIDGE_ON_DESTROY_KEEP);
    copier_slot[SPARK] = BRIDGE_COMPONENT("copier:spark_t", body_t,
        BRIDGE_DELETE, BRIDGE_TOGGLE);
    copier_slot[DUST] = BRIDGE_COMPONENT("copier:dust_t", body_t,
        BRIDGE_DELETE, BRIDGE_SPARSE_SET);
    copier_slot[FLAG] = BRIDGE_COMPONENT("copier:flag_t", body_t,
        BRIDGE_DELETE, BRIDGE_DIRECT_INDEXED);
    copier_slot[SMOKE] = BRIDGE_COMPONENT("copier:smoke_t", body_t,
        BRIDGE_DELETE, BRIDGE_SPARSE_SET);
    copier_slot[ASH] = BRIDGE_COMPONENT("copier:ash_t", body_t,
        BRIDGE_DELETE, BRIDGE_SPARSE_SET);
}

#if BAD != 8
static void add_systems(void)
{
    bridge_term_t t[2] = {{ copier_slot[BODY], BRIDGE_READ, BRIDGE_AND, 0 },
        { copier_slot[SPARK], BRIDGE_READ, BRIDGE_OPTIONAL, 0 }};
    bridge_term_t spark = { copier_slot[SPARK], BRIDGE_WRITE, BRIDGE_AND, 0 };
    bridge_term_t wheel = { copier_slot[WHEEL], BRIDGE_READ, BRIDGE_AND, 0 };
    bridge_term_t kept[4] = {{ copier_slot[DUST], BRIDGE_READ, BRIDGE_AND, 0 },
        { copier_slot[FLAG], BRIDGE_READ, BRIDGE_OPTIONAL, 0 },
        { copier_slot[SMOKE], BRIDGE_READ, BRIDGE_NOT, 0 },
        { copier_slot[ASH], BRIDGE_READ, BRIDGE_AND, 0 }};

    BRIDGE_ADD_SYSTEM("make", "update", nullptr, 0, copier_slot, TYPES,
        nullptr, 0);
    copier_query[0] = BRIDGE_ADD_SYSTEM("flip", "update", &spark, 1,
        nullptr, 0, nullptr, 0);
    copier_query[1] = BRIDGE_ADD_SYSTEM("look", "present", t, 2, nullptr, 0,
        nullptr, 0);
    BRIDGE_ADD_SYSTEM("group", "present", &wheel, 1, nullptr, 0, nullptr, 0);
    BRIDGE_ADD_SYSTEM("kept", "present", kept, 4, nullptr, 0, nullptr, 0);
    if (BAD != 10)
        (void)BRIDGE_OBSERVER("heard", BRIDGE_ON_ENTER | BRIDGE_ON_ATTACH, t, 1,
        nullptr, 0, nullptr, 0);
}
#endif

static int start(void)
{
    declare_all();
#if BAD == 8
    bridge_term_t t = { copier_slot[BODY], BRIDGE_READ, BRIDGE_AND, 0 };

    copier_query[1] = BRIDGE_ADD_SYSTEM("steal", "present", &t, 1, nullptr, 0,
        nullptr, 0);
#else
    add_systems();
#endif
    return (0);
}

BRIDGE_EXPORT(init) int init(void)
{
    copier_frame = 0;
    return (start());
}

BRIDGE_EXPORT(reload) int reload(void)
{
    return (start());
}

BRIDGE_EXPORT(shutdown) int shutdown(void)
{
    uint64_t got;

    if (BAD == 11 && copier_frame == 2)
        BRIDGE_LOG(BRIDGE_LOG_INFO, "lent",
            copier_clone(&copier_ids[X], 1, &got), 0);
    return (0);
}
