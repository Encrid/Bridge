/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdlib.h>
#include <string.h>

#include "bridge_abi.h"
#include "rules_kept.h"

constexpr uint32_t NAMED_NAME = 64;

typedef struct {
    uint8_t *room;
    bridge_description_t d;
} named_t;

static bool describe(bridge_world_t *w, const char *name, named_t *n)
{
    const int64_t len = bridge_describe(w, name, 0, (bridge_buffer_t){});

    free(n->room);
    n->room = len > 0 ? malloc((size_t)len) : nullptr;
    if (!n->room || bridge_describe(w, name, 0, (bridge_buffer_t){ n->room,
        (uint64_t)len }) != len)
        return (false);
    memcpy(&n->d, n->room, sizeof(n->d));
    return (true);
}

static bridge_field_t get_field(const named_t *n, uint32_t i)
{
    bridge_field_t f;

    memcpy(&f, n->room + n->d.fields + i * sizeof(f), sizeof(f));
    return (f);
}

/* The places one level down, and the name of the type that is there. */
static uint32_t go_down(const named_t *n, kept_places_t *p, char *name)
{
    const kept_places_t was = *p;
    bridge_field_t f;

    p->count = 0;
    for (uint32_t i = 0; i < was.count * n->d.field_count; i++) {
        f = get_field(n, i % n->d.field_count);
        if (!f.type_len || f.type_len >= NAMED_NAME
            || p->count == KEPT_PLACES)
            return (0);
        p->at[p->count++] = was.at[i / n->d.field_count] + f.offset;
        memcpy(name, n->room + f.type, f.type_len);
        name[f.type_len] = '\0';
    }
    return (p->count);
}

/*
** Finds a field of the type below the types that hold it, by the descriptions
** alone: each field names its type, and the description of that name gives the
** next offsets. So does a tool that knows no struct of a module.
*/
bool kept_find_named(bridge_world_t *w, const char *top, const char *field,
    kept_places_t *p)
{
    named_t n = {};
    char name[NAMED_NAME];
    bridge_field_t f = {};
    bool ok = true;
    bool found = false;

    strcpy(name, top);
    *p = (kept_places_t){ .count = 1 };
    for (uint32_t k = 0; ok && !found && k < KEPT_PLACES; k++) {
        ok = describe(w, name, &n);
        for (uint32_t i = 0; ok && !found && i < n.d.field_count; i++) {
            f = get_field(&n, i);
            found = f.name_len == strlen(field)
                && !memcmp(n.room + f.name, field, f.name_len);
        }
        ok = ok && (found || go_down(&n, p, name));
    }
    for (uint32_t i = 0; i < p->count; i++)
        p->at[i] += f.offset;
    free(n.room);
    return (ok && found);
}
