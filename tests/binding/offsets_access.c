/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "test_offsets_acc.h"

void acc_check_access(uint32_t slot, uint32_t store)
{
    uint32_t row = BRIDGE_HEADER(access);
    uint8_t access;

    if (!row)
        return;
    access = test_get_table()->private_base[row + slot];
    if (access < (store ? BRIDGE_WRITE : BRIDGE_READ))
        acc_trap();
}

void acc_count_flip(uint32_t slot, uint32_t table, uint32_t by)
{
    uint32_t base = acc_get_own_32(BRIDGE_HEADER(column_base)
        + 4u * (table * BRIDGE_HEADER(types) + slot));
    uint32_t on = acc_get_shared_32(base - 12u) + by;

    memcpy(test_get_table()->shared_base + base - 12u, &on, sizeof(on));
}

uint32_t bridge_find(uint32_t at)
{
    const test_api_t *api = test_get_table();

    return (api->find(api, at));
}

uint32_t bridge_queued(uint32_t out, uint32_t len)
{
    const test_api_t *api = test_get_table();

    return (api->queued(api, out, len));
}

uint32_t bridge_holders(uint32_t at)
{
    const test_api_t *api = test_get_table();

    return (api->holders(api, at));
}

uint32_t bridge_clone(uint32_t at)
{
    const test_api_t *api = test_get_table();

    return (api->clone(api, at));
}

void bridge_resize(uint32_t at)
{
    const test_api_t *api = test_get_table();

    api->resize(api, at);
}

void bridge_send(uint32_t slot, uint32_t ptr)
{
    const test_api_t *api = test_get_table();

    api->send(api, slot, ptr);
}
