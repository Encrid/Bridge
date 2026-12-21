/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "say.h"

static bool gap_open(const bridge_world_t *w, say_gap_t *g)
{
    uint64_t now;

    if (w->failure_gap == BRIDGE_NONE)
        return (true);
    now = os_get_now();
    if (g->said && now - g->at < (uint64_t)w->failure_gap * 1000000u) {
        g->held++;
        return (false);
    }
    g->said = true;
    g->at = now;
    return (true);
}

void say_gapped(bridge_world_t *w, const say_held_t *held,
    const char *format, ...)
{
    say_gap_t *g = held->gap;
    char text[512];
    va_list args;
    size_t len;

    if (!gap_open(w, g))
        return;
    va_start(args, format);
    vsnprintf(text, sizeof(text), format, args);
    va_end(args);
    len = strlen(text);
    if (g->held)
        snprintf(text + len, sizeof(text) - len, ". Held back since the last "
            "of these lines: %u", g->held);
    g->held = 0;
    say_about(w, &held->about, "%s", text);
}
