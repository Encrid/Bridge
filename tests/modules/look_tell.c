/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>

#include "look.h"

static const char *get_text(const test_api_t *api, uint32_t at)
{
    return ((const char *)api->private_base + at);
}

static void tell_fields(const test_api_t *api,
    const bridge_description_t *d)
{
    const bridge_declaration_t *dc = &d->declaration;
    const bridge_field_t *f = (const bridge_field_t *)(api->private_base
        + d->fields);
    char line[256];

    for (uint32_t i = 0; i < d->field_count; i++) {
        snprintf(line, sizeof(line), "field %.*s.%.*s at %u count %u kind %u "
            "of %.*s", (int)dc->name_len, get_text(api, dc->name),
            (int)f[i].name_len, get_text(api, f[i].name), f[i].offset,
            f[i].count, (unsigned)f[i].kind, (int)f[i].type_len,
            f[i].type_len ? get_text(api, f[i].type) : "");
        look_say(api, line);
    }
}

static void tell_constants(const test_api_t *api,
    const bridge_description_t *d)
{
    const bridge_declaration_t *dc = &d->declaration;
    const bridge_constant_t *k = (const bridge_constant_t *)(
        api->private_base + d->constants);
    char line[256];

    for (uint32_t i = 0; i < d->constant_count; i++) {
        snprintf(line, sizeof(line), "constant %.*s.%.*s %lld",
            (int)dc->name_len, get_text(api, dc->name), (int)k[i].name_len,
            get_text(api, k[i].name), (long long)k[i].value);
        look_say(api, line);
    }
}

void look_tell(const test_api_t *api, uint32_t out)
{
    const bridge_description_t *d = (const bridge_description_t *)(
        api->private_base + out);
    const bridge_declaration_t *dc = &d->declaration;
    char line[512];

    snprintf(line, sizeof(line), "type %.*s kind %u size %u align %u storage "
        "%u on_destroy %u on_unload %u fields %u constants %u desc %.*s",
        (int)dc->name_len, get_text(api, dc->name), (unsigned)dc->kind,
        dc->size, dc->align, (unsigned)dc->storage, (unsigned)dc->on_destroy,
        (unsigned)dc->on_unload, d->field_count, d->constant_count,
        (int)dc->desc_len, get_text(api, dc->desc));
    look_say(api, line);
    tell_fields(api, d);
    tell_constants(api, d);
}
