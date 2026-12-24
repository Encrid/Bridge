/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "planned.h"

/*
** Puts the value of a seed in the scratch arena. Its items go in the row if
** they fit there and the seed is even, else beside the value.
*/
uint32_t planned_put_value(const test_api_t *api, uint32_t type,
    uint32_t seed)
{
    const played_layout_t *l = &PLAYED[planned.layouts[type % PLANNED_MOST]];
    const uint32_t count = played_count(l, seed);
    uint8_t value[PLAYED_SIZE];
    uint8_t items[PLAYED_ITEMS];
    bridge_items_t head = { 0, count };

    if (!l->size || !seed)
        return (BRIDGE_ZEROED);
    played_fill(value, l, seed, planned.made, planned.made_count);
    played_items(items, l, seed);
    if (count > l->room || seed % 2)
        head.at = count ? test_put(api, items, count * l->item) : 0;
    else
        memcpy(value + l->list + 7, items, count * l->item);
    if (l->list)
        memcpy(value + l->list - 1, &head, sizeof(head));
    return (test_put(api, value, l->size));
}

/* Says "heard <k>" with the first 4 bytes of each message, and its turn. */
void planned_hear(const test_api_t *api, uint32_t k)
{
    const bridge_header_t *h = test_get_header(api);
    const bridge_list_t *list = (const bridge_list_t *)(api->private_base
        + h->observers) + planned.watchers[k];
    const uint32_t size = planned.sizes[planned.attach[k]];
    char text[8] = "heard a";
    uint32_t value;

    text[6] = (char)('a' + k);
    for (uint32_t i = 0; i < list->count; i++) {
        value = 0;
        memcpy(&value, api->private_base + list->at + i * size,
            size < 4 ? size : 4);
        planned_say(api, text, i, value);
    }
}
