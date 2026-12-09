/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "config.h"

static int seed_item(config_seed_t *seed, const schema_field_t *field,
    const bridge_setting_t *s, uint32_t i)
{
    schema_field_t one = *field;
    bridge_setting_t item = { .key = s->key, .kind = s->v.l->item,
        .v = s->v.l->items[i] };

    one.offset += i * field->size;
    one.count = 1;
    one.array = false;
    return (config_seed_field(seed, &one, &item));
}

int config_seed_list(config_seed_t *seed, const schema_field_t *field,
    const bridge_setting_t *s)
{
    if (!field->array)
        return (config_say_misfit(seed, s, "no array"));
    if (field->kind == SCHEMA_CHAR)
        return (config_say_misfit(seed, s, "an array of char, which only "
            "text fills"));
    if (s->v.l->count != field->count)
        return (config_refuse(seed, "its setting '%.80s' is a list of %u "
            "items, and the field it names is an array of %u", s->key,
            s->v.l->count, field->count));
    for (uint32_t i = 0; i < s->v.l->count; i++) {
        if (seed_item(seed, field, s, i))
            return (1);
    }
    return (0);
}

uint32_t config_size_list_text(const schema_field_t *field,
    const bridge_setting_t *s)
{
    const bridge_setting_list_t *l = s->v.l;
    uint32_t size = 0;

    if (l->item != BRIDGE_STRING || !field->array || l->count != field->count)
        return (0);
    for (uint32_t i = 0; i < l->count; i++)
        size += ((uint32_t)strlen(l->items[i].s) + 7u) & ~7u;
    return (size);
}
