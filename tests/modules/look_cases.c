/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "look.h"

void look_walk(const test_api_t *api)
{
    look_t q = {};
    const bridge_description_t *d;
    char line[200];

    while (look_find(api, &q)) {
        d = (const bridge_description_t *)(api->private_base + q.out);
        snprintf(line, sizeof(line), "listed %u %.*s", q.index,
            (int)d->declaration.name_len,
            (const char *)api->private_base + d->declaration.name);
        look_say(api, line);
        q.index++;
    }
    snprintf(line, sizeof(line), "end %u", q.index);
    look_say(api, line);
}

void look_edges(const test_api_t *api)
{
    look_t q = { "look:note_t", 11 };
    uint32_t size = look_find(api, &q);
    uint32_t given;
    uint32_t wrote = 0;
    char line[64];

    q.out = look_room(api, size);
    q.room = size - LOOK_SHORT;
    memset(api->private_base + q.out, 0xab, size);
    given = look_up(api, &q);
    for (uint32_t i = 0; i < size; i++)
        wrote |= api->private_base[q.out + i] != 0xab;
    snprintf(line, sizeof(line), "short %u %u", given == size, wrote);
    look_say(api, line);
    q = (look_t){ "look:note_t\0", LOOK_ZERO };
    snprintf(line, sizeof(line), "zero %u", look_find(api, &q));
    look_say(api, line);
}

void look_name(const test_api_t *api, const char *name, uint32_t len)
{
    look_t q = { name, len };
    uint32_t size = look_find(api, &q);
    char line[200];

    snprintf(line, sizeof(line), "named %.*s %u", (int)len, name, size);
    look_say(api, line);
    if (size)
        look_tell(api, q.out);
}

void look_bad(const test_api_t *api)
{
    char name[128];
    uint32_t put;
    uint32_t at;
    char line[64];

    if (!LOOK_BAD)
        return;
    memset(name, 'a', sizeof(name));
    put = LOOK_NAME_AT_ZERO ? 0 : test_put(api, name, sizeof(name));
    at = TEST_STATE(api, bridge_lookup_t, put, LOOK_NAME_LEN, 0,
        LOOK_OUT_AT_ZERO ? 0 : look_room(api, 16) + LOOK_OUT_SHIFT, 8);
    if (LOOK_AT_ZERO)
        at = 0;
    snprintf(line, sizeof(line), "bad %u", api->describe(api, at));
    look_say(api, line);
}
