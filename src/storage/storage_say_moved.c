/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>

#include "bridge_cut.h"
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

static void say_fields(const declared_type_t *c, image_in_t *in,
    const uint32_t v[7], const char *name)
{
    bool other = v[2] != (uint32_t)c->storage
        || memcmp(&v[4], &c->fingerprint, sizeof(c->fingerprint));

    if (c->size != v[3])
        snprintf(in->line, sizeof(in->line), "type '%.*s' is %u bytes in "
            "the image and %u bytes in this world", (int)v[6], name, v[3],
            c->size);
    else if (other)
        snprintf(in->line, sizeof(in->line), "type '%.*s' has other fields "
            "or another storage in the image", (int)v[6], name);
    else
        snprintf(in->line, sizeof(in->line), "type '%.*s' has another place "
            "among the types of its storage in the image", (int)v[6], name);
}

static void say_place(const declared_type_t *c, image_in_t *in,
    const uint32_t v[7], const char *name)
{
    if (!c)
        snprintf(in->line, sizeof(in->line), "type '%.*s' of the image is "
            "not in this world", (int)v[6], name);
    else if (c->type->id != v[0])
        snprintf(in->line, sizeof(in->line), "type '%.*s' is at id %u in "
            "the image and at id %u in this world", (int)v[6], name, v[0],
            c->type->id);
    else
        say_fields(c, in, v, name);
}

static bool say_type(const bridge_world_t *w, image_in_t *in)
{
    image_in_t whole = *in;
    const declared_type_t *c;
    const uint8_t *name;
    uint32_t v[7];

    for (uint32_t i = 0; i < 7; i++)
        v[i] = image_u32(in);
    name = image_take(in, v[6]);
    image_pad(in, (4u - v[6] % 4u) % 4u);
    if (in->why)
        return (true);
    c = find_named(w, name, v[6]);
    v[6] = v[6] > NAME_MOST ? NAME_MOST : v[6];
    if (c && storage_is_kind(c, &whole) && !BRIDGE_CUT(image_say_first))
        return (false);
    say_place(c, in, v, (const char *)name);
    (void)image_refuse(in, in->line);
    return (true);
}

void storage_say_moved(const bridge_world_t *w, image_in_t *in)
{
    uint32_t i = 0;

    while (i < w->listed_count && !say_type(w, in))
        i++;
    (void)image_check(in, i < w->listed_count, "its types differ from the "
        "types of this world");
}
