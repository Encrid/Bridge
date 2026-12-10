/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "test_offsets.h"
#include "bridge_schema.h"
#include "offsets_idle.h"

uint32_t trespass_find_misplaced(void);

#define ONE_FIELDS { int32_t v; }
BRIDGE_SCHEMA_STRUCT_TYPE(one_t, ONE_FIELDS);
BRIDGE_SCHEMA_STRUCT_DESC(one_t, ONE_FIELDS);

#ifndef ACCESS
    #define ACCESS BRIDGE_READ
#endif

static uint32_t own;
static uint32_t other;
static uint32_t single;
static uint32_t acting;

#ifdef OLD_HEADER
TEST_EXPORT void test_old_header(void)
{
}
#endif

BRIDGE_EXPORT(seen) int seen(void)
{
    return (0);
}

BRIDGE_EXPORT(act) int act(void)
{
    uint32_t span = bridge_get_span(acting, 0);
    uint32_t table = bridge_get_span_table(span);

    BRIDGE_LOG(BRIDGE_LOG_INFO, "misplaced", trespass_find_misplaced(), 0);
#if defined(READ_OTHER)
    BRIDGE_LOG(BRIDGE_LOG_INFO, "read other",
        (uint32_t)BRIDGE_GET(one_t, v, other, table, 0), 0);
#elif defined(WRITE_SINGLE)
    BRIDGE_SET(one_t, v, single, 0, 0, 8);
#elif defined(RAW_SINGLE)
    test_get_table()->shared_base[acc_get_own_32(BRIDGE_HEADER(kept)
        + single * 4u)] ^= 1;
#else
    BRIDGE_SET(one_t, v, own, table, 0, 8);
#endif
    BRIDGE_LOG(BRIDGE_LOG_INFO, "acted",
        (uint32_t)BRIDGE_GET(one_t, v, own, table, 0), 0);
    return (0);
}

static void declare_all(void)
{
    own = BRIDGE_COMPONENT("pass:Own", one_t, BRIDGE_DELETE, BRIDGE_TABLE);
    other = BRIDGE_COMPONENT("pass:Other", one_t, BRIDGE_DELETE,
        BRIDGE_TABLE);
    single = BRIDGE_COMPONENT("pass:Single", one_t, BRIDGE_DELETE,
        BRIDGE_SINGLETON);
    BRIDGE_COMPONENT("pass:Direct", one_t, BRIDGE_DELETE,
        BRIDGE_DIRECT_INDEXED);
}

BRIDGE_EXPORT(init) int init(void)
{
    bridge_term_t terms[2] = {{ 0, ACCESS, BRIDGE_AND, 0 },
        { 0, BRIDGE_READ, BRIDGE_OPTIONAL, 0 }};
    one_t v = { 5 };
    uint64_t id = bridge_spawn();

    declare_all();
    terms[0].slot = own;
    terms[1].slot = own;
    acting = BRIDGE_ADD_SYSTEM("act", "update", terms, 2, nullptr, 0,
        nullptr, 0);
    terms[0].access = BRIDGE_READ;
    BRIDGE_OBSERVER("seen", BRIDGE_ON_ENTER, terms, 1, nullptr, 0, nullptr, 0);
    BRIDGE_ATTACH(id, own, v);
    BRIDGE_ATTACH(id, other, v);
    BRIDGE_ATTACH(0, single, v);
    return (0);
}
