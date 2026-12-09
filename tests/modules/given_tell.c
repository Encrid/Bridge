/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "given.h"

void given_say(const test_api_t *api, const char *text)
{
    bridge_line_t line = { text, (uint32_t)strlen(text), 0, 0 };

    test_log(api, BRIDGE_LOG_INFO, &line);
}

static int put_value(const test_api_t *api, char *at, size_t room,
    uint32_t kind, const bridge_given_value_t *v)
{
    const char *text = (const char *)api->private_base + v->text.at;

    if (kind == BRIDGE_GIVEN_BOOL)
        return (snprintf(at, room, " b%llu", (unsigned long long)v->b));
    if (kind == BRIDGE_GIVEN_INT)
        return (snprintf(at, room, " i%lld", (long long)v->i));
    if (kind == BRIDGE_GIVEN_FLOAT)
        return (snprintf(at, room, " f%g", v->f));
    return (snprintf(at, room, " t%.*s", (int)v->text.len, text));
}

static void tell_one(const test_api_t *api, const bridge_given_t *g,
    const char *when)
{
    const bridge_given_value_t *items = (const bridge_given_value_t *)
        (api->private_base + g->v.list.at);
    char line[160];
    int used = snprintf(line, sizeof(line), "%s %.*s kind %u", when,
        (int)g->key_len, (const char *)api->private_base + g->key, g->kind);

    if (g->kind != BRIDGE_GIVEN_LIST)
        used += put_value(api, line + used, sizeof(line) - (size_t)used,
            g->kind, &g->v);
    else
        used += snprintf(line + used, sizeof(line) - (size_t)used,
            " of %u count %u:", g->item, g->v.list.count);
    for (uint32_t i = 0; g->kind == BRIDGE_GIVEN_LIST
        && i < g->v.list.count; i++)
        used += put_value(api, line + used, sizeof(line) - (size_t)used,
            g->item, &items[i]);
    given_say(api, line);
}

void given_tell(const test_api_t *api, const char *when)
{
    const bridge_header_t *h = test_get_header(api);
    const bridge_given_t *list = (const bridge_given_t *)
        (api->private_base + h->settings);
    char line[96];

    snprintf(line, sizeof(line), "%s count %u at %u used %u", when,
        h->setting_count, h->settings, h->scratch_used);
    given_say(api, line);
    for (uint32_t i = 0; i < h->setting_count; i++)
        tell_one(api, &list[i], when);
}
