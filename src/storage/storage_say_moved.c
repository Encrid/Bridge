/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>

#include "storage.h"
#include "storage_read.h"

static const declared_type_t *find_named(const bridge_world_t *w,
    const uint8_t *name, uint32_t len)
{
    const declared_type_t *c;

    for (uint32_t i = 0; i < w->listed_count; i++) {
        c = w->listed[i];
        if (strlen(c->name) == len && !memcmp(c->name, name, len))
            return (c);
    }
    return (nullptr);
}

static void say_places(const declared_type_t *c, image_in_t *in,
    const uint32_t v[7], const char *name)
{
    if (c->type->id != v[0])
        snprintf(in->line, sizeof(in->line), "type '%.*s' is at id %u in "
            "the image and at id %u in this world", (int)v[6], name, v[0],
            c->type->id);
    else if (c->size != v[3])
        snprintf(in->line, sizeof(in->line), "type '%.*s' is %u bytes in "
            "the image and %u bytes in this world", (int)v[6], name, v[3],
            c->size);
    else
        snprintf(in->line, sizeof(in->line), "type '%.*s' has other fields "
            "or another storage in the image", (int)v[6], name);
}

void storage_say_moved(const bridge_world_t *w, image_in_t *in,
    const uint8_t *type)
{
    const char *name = (const char *)type + 28;
    const declared_type_t *c;
    uint32_t v[7];

    memcpy(v, type, sizeof(v));
    c = find_named(w, type + 28, v[6]);
    if (c)
        say_places(c, in, v, name);
    else
        snprintf(in->line, sizeof(in->line), "type '%.*s' of the image is "
            "not in this world", (int)v[6], name);
    (void)image_refuse(in, in->line);
}
