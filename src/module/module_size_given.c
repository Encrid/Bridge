/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "module.h"

static uint64_t size_texts(const bridge_setting_t *s)
{
    uint64_t size = strlen(s->key);

    if (s->kind == BRIDGE_STRING)
        size += strlen(s->v.s);
    if (s->kind != BRIDGE_LIST || s->v.l->item != BRIDGE_STRING)
        return (size);
    for (uint32_t i = 0; i < s->v.l->count; i++)
        size += strlen(s->v.l->items[i].s);
    return (size);
}

uint64_t module_count_items(const bridge_module_config_t *cfg)
{
    uint64_t items = 0;

    for (uint32_t i = 0; i < cfg->setting_count; i++) {
        if (cfg->settings[i].kind == BRIDGE_LIST)
            items += cfg->settings[i].v.l->count;
    }
    return (items);
}

uint64_t module_size_settings(const bridge_module_config_t *cfg)
{
    uint64_t size = (uint64_t)sizeof(bridge_given_t) * cfg->setting_count;

    size += sizeof(bridge_given_value_t) * module_count_items(cfg);
    for (uint32_t i = 0; i < cfg->setting_count; i++)
        size += size_texts(&cfg->settings[i]);
    return ((size + 7u) & ~(uint64_t)7u);
}
