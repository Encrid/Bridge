/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "planned.h"

static const uint8_t ZERO[64];

void planned_say(const test_api_t *api, const char *text, uint32_t a0,
    uint32_t a1)
{
    bridge_line_t line = { text, (uint32_t)strlen(text), a0, a1 };

    test_log(api, BRIDGE_LOG_INFO, &line);
}

/* Attaches the type of watcher k, zero, to an entity that entered it. */
static void attach_next(const test_api_t *api, uint32_t k,
    const bridge_trigger_t *t)
{
    uint32_t type = planned.attach[k];

    if (type == PLANNED_NONE || !(t->events & BRIDGE_ON_ENTER))
        return;
    api->attach(api, t->id, planned.types[type], test_lend(api, ZERO,
        planned.sizes[type]));
}

/*
** Says each trigger: "told <k>" with the events and the index of the id,
** then "removed <k>" with the mask and the first 4 bytes of the first value.
** Only a leave has removed values.
*/
static void tell_one(const test_api_t *api, uint32_t k,
    const bridge_trigger_t *t)
{
    char told[8] = "told a";
    char gone[16] = "removed a";
    uint32_t value[2] = {};

    told[5] = (char)('a' + k);
    gone[8] = (char)('a' + k);
    planned_say(api, told, t->events, (uint32_t)t->id);
    if (t->removed && !(t->events & BRIDGE_ON_LEAVE))
        planned_say(api, "strange memory", k, t->removed);
    if (t->removed) {
        memcpy(&value[0], api->private_base + t->removed, 4);
        if (planned.valued[k])
            memcpy(&value[1], api->private_base + t->removed + 8, 4);
        planned_say(api, gone, value[0], value[1]);
    }
    attach_next(api, k, t);
}

void planned_tell(const test_api_t *api, uint32_t k)
{
    const bridge_header_t *h = test_get_header(api);
    const bridge_list_t *list = (const bridge_list_t *)(api->private_base
        + h->observers) + planned.watchers[k];
    const bridge_trigger_t *t = (const bridge_trigger_t *)(api->private_base
        + list->at);

    if (planned.leads == 6) {
        planned_say(api, "ran", 0, 0);
        return;
    }
    planned.noted.told[k] = h->barriers + 1;
    if (!planned_see_access(api, PLANNED_MOST + k))
        planned_say(api, "strange memory", k, 2);
    if (planned.hears[k])
        planned_hear(api, k);
    for (uint32_t i = 0; !planned.hears[k] && i < list->count; i++)
        tell_one(api, k, &t[i]);
}
