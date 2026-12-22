/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "cases.h"

static uint8_t *skip_text(uint8_t *at)
{
    uint32_t len;

    memcpy(&len, at, 4);
    return (at + 4u + ((len + 3u) & ~3u));
}

static uint8_t *find_types(uint8_t *at)
{
    uint8_t *p = at + 56;
    uint32_t modules;

    memcpy(&modules, p, 4);
    p += 4;
    for (uint32_t i = 0; i < modules; i++)
        p = skip_text(p) + 4;
    return (p);
}

static uint8_t *find_systems(uint8_t *at)
{
    uint8_t *p = find_types(at);
    uint32_t types;

    memcpy(&types, p, 4);
    p += 4;
    for (uint32_t i = 0; i < types; i++)
        p = skip_text(p + 24);
    return (p);
}

static void name_twice(uint8_t *systems)
{
    uint8_t *name = systems + 4;
    uint8_t *next;
    uint32_t count;
    uint32_t len[2];
    bool done = false;

    memcpy(&count, systems, 4);
    for (uint32_t i = 1; i < count && !done; i++) {
        next = skip_text(name);
        memcpy(&len[0], name, 4);
        memcpy(&len[1], next, 4);
        done = len[0] == len[1];
        if (done)
            memcpy(next, name, 4u + len[0]);
        name = next;
    }
}

void test_spoil_names(const char *arg, uint8_t *at)
{
    uint8_t *types = find_types(at);
    uint8_t *systems = find_systems(at);

    at[0] ^= (uint8_t)!strcmp(arg, "magic");
    at[8] ^= (uint8_t)(2 * !strcmp(arg, "version"));
    at[20] ^= (uint8_t)!strcmp(arg, "sections");
    at[56] ^= (uint8_t)!strcmp(arg, "modules");
    types[0] ^= (uint8_t)!strcmp(arg, "types");
    systems[0] ^= (uint8_t)!strcmp(arg, "systems");
    systems[8] ^= (uint8_t)!strcmp(arg, "system");
    if (!strcmp(arg, "twice"))
        name_twice(systems);
}
