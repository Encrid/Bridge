/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "config.h"

static uint32_t get_text_size(const config_seed_t *seed,
    const bridge_setting_t *s)
{
    const schema_field_t *field = config_find_field(seed, s->key);

    if (!field || field->kind != SCHEMA_TEXT)
        return (0);
    if (s->kind == BRIDGE_LIST)
        return (config_size_list_text(field, s));
    if (s->kind != BRIDGE_STRING || field->count != 1)
        return (0);
    return (((uint32_t)strlen(s->v.s) + 7u) & ~7u);
}

static uint32_t count_text(const config_seed_t *seed)
{
    uint32_t total = 0;
    uint32_t i = 0;

    while (i < seed->cfg->setting_count) {
        total += get_text_size(seed, &seed->cfg->settings[i]);
        i++;
    }
    return (total);
}

void config_place_text(config_seed_t *seed)
{
    seed->text_room = count_text(seed);
}
