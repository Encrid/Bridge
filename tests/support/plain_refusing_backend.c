/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "bridge_backend.h"

/* The count of a list, the kind of its items, and each of them that is INT. */
static void say_list(char *to, size_t room, const backend_setting_t *s)
{
    const backend_setting_list_t *l = s->v.l;
    size_t at = (size_t)snprintf(to, room, " %s=[%u of %u", s->key, l->count,
        l->item);

    for (uint32_t i = 0; i < l->count && l->item == BACKEND_INT; i++) {
        at = at < room ? at : room - 1;
        at += (size_t)snprintf(to + at, room - at, " %lld",
            (long long)l->items[i].i);
    }
}

static void say_setting(backend_err_t *err, const backend_setting_t *s)
{
    size_t at = strlen(err->text);
    char *to = err->text + at;
    size_t room = sizeof(err->text) - at;

    if (s->kind == BACKEND_BOOL)
        snprintf(to, room, " %s=%s", s->key, s->v.b ? "true" : "false");
    if (s->kind == BACKEND_INT)
        snprintf(to, room, " %s=%lld", s->key, (long long)s->v.i);
    if (s->kind == BACKEND_FLOAT)
        snprintf(to, room, " %s=%.17g", s->key, s->v.f);
    if (s->kind == BACKEND_STRING)
        snprintf(to, room, " %s='%s'", s->key, s->v.s);
    if (s->kind == BACKEND_LIST)
        say_list(to, room, s);
}

BACKEND_EXPORT backend_t *backend_create(const backend_setting_t *settings,
    uint32_t count, backend_err_t *err)
{
    uint32_t i = 0;

    if (!count)
        return (calloc(1, 1));
    snprintf(err->text, sizeof(err->text), "it was handed");
    while (i < count) {
        say_setting(err, &settings[i]);
        i++;
    }
    return (nullptr);
}

BACKEND_EXPORT void backend_destroy(backend_t *b)
{
    free(b);
}
