/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "cases.h"

static uint32_t place_of(host_t *h, const char *name)
{
    bridge_system_row_t rows[8];
    int n = bridge_list_systems(h->w, rows, 8);

    for (int i = 0; i < n && i < 8; i++) {
        if (!strcmp(rows[i].name, name))
            return ((uint32_t)i);
    }
    return (UINT32_MAX);
}

void test_switch_set(host_t *h, const char *name, bool on)
{
    uint32_t at = place_of(h, name);
    int result = bridge_set_system(h->w, at, on);

    printf("set %s %s: %d, on %d\n", name, on ? "on" : "off", result,
        bridge_system_on(h->w, at));
}

void test_switch_on(host_t *h, const char *name)
{
    printf("on %s %d\n", name, bridge_system_on(h->w, place_of(h, name)));
}

void test_switch_calls(host_t *h, const char *name)
{
    bridge_profile_row_t rows[8];
    uint32_t at = place_of(h, name);
    int n = bridge_profile(h->w, rows, 8);

    if (at < (uint32_t)n && at < 8)
        printf("calls %s %llu\n", name, (unsigned long long)rows[at].calls);
}

void test_switch_past(host_t *h, uint32_t back)
{
    int n = bridge_list_systems(h->w, nullptr, 0);
    uint32_t at = (uint32_t)n - back;
    int result = bridge_set_system(h->w, at, false);

    printf("place %u of %d: set %d, on %d\n", at, n, result,
        bridge_system_on(h->w, at));
    printf("no world: set %d, on %d\n", bridge_set_system(nullptr, 0, false),
        bridge_system_on(nullptr, 0));
}
