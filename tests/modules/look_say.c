/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "look.h"

uint32_t look_room(const test_api_t *api, uint32_t len)
{
    bridge_header_t *h = test_get_header(api);
    uint32_t used = (h->scratch_used + 7u) & ~7u;

    h->scratch_used = used + len;
    return (h->scratch + used);
}

uint32_t look_up(const test_api_t *api, const look_t *q)
{
    uint32_t name = 0;
    uint32_t at;

    if (q->name_len)
        name = test_put(api, q->name, q->name_len);
    at = TEST_STATE(api, bridge_lookup_t, name, q->name_len, q->index,
        q->out, q->room);
    return (api->describe(api, at));
}

uint32_t look_find(const test_api_t *api, look_t *q)
{
    uint32_t size;

    q->out = look_room(api, 0);
    q->room = 0;
    size = look_up(api, q);
    if (!size)
        return (0);
    q->out = look_room(api, size);
    q->room = size;
    return (look_up(api, q));
}

void look_say(const test_api_t *api, const char *text)
{
    bridge_line_t line = { text, (uint32_t)strlen(text), 0, 0 };

    test_log(api, BRIDGE_LOG_INFO, &line);
}
