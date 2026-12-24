/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "bridge_cut.h"
#include "config.h"

static const config_seeder_fn_t CONFIG_SEEDERS[SCHEMA_STRUCT + 1] = {
    [SCHEMA_BOOL] = config_seed_bool,
    [SCHEMA_CHAR] = config_seed_integer,
    [SCHEMA_I8] = config_seed_integer,
    [SCHEMA_U8] = config_seed_integer,
    [SCHEMA_I16] = config_seed_integer,
    [SCHEMA_U16] = config_seed_integer,
    [SCHEMA_I32] = config_seed_integer,
    [SCHEMA_U32] = config_seed_integer,
    [SCHEMA_I64] = config_seed_integer,
    [SCHEMA_U64] = config_seed_integer,
    [SCHEMA_F32] = config_seed_float,
    [SCHEMA_F64] = config_seed_float,
    [SCHEMA_ENUM] = config_seed_enum,
    [SCHEMA_BITMASK] = config_seed_bitmask,
    [SCHEMA_TEXT] = config_seed_text,
    [SCHEMA_STRUCT] = config_seed_struct
};

const schema_field_t *config_find_field(const config_seed_t *seed,
    const char *key)
{
    const schema_t *s = &seed->c->s;
    uint32_t k = 0;

    while (k < s->field_count && strcmp(s->fields[k].name, key))
        k++;
    if (k == s->field_count)
        return (nullptr);
    return (&s->fields[k]);
}

int config_seed_field(config_seed_t *seed, const schema_field_t *field,
    const bridge_setting_t *s)
{
    bool one = (field->count == 1) & BRIDGE_CUT(setting_array_one);

    if (s->kind == BRIDGE_LIST)
        return (config_seed_list(seed, field, s));
    if (field->array & !one)
        return (config_seed_array(seed, field, s));
    if (field->kind > SCHEMA_STRUCT || !CONFIG_SEEDERS[field->kind])
        return (config_say_misfit(seed, s, "of a type no setting fills"));
    return (CONFIG_SEEDERS[field->kind](seed, field, s));
}

int config_seed_setting(config_seed_t *seed, const bridge_setting_t *s)
{
    const schema_field_t *field = config_find_field(seed, s->key);
    bool cut = BRIDGE_CUT(setting_no_field);

    if (!field)
        return (config_refuse(seed, "its settings have a key '%.80s', and "
            "'%.100s' has no field of that name", s->key, seed->c->name)
            & !cut);
    return (config_seed_field(seed, field, s));
}
