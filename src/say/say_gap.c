/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "bridge_cut.h"
#include "say.h"

constexpr size_t SAY_GAP_LINE = 512;

static bool gap_open(bridge_world_t *w, const say_held_t *held)
{
    say_gap_t *g = held->gap;
    uint64_t now;

    if (w->failure_gap == BRIDGE_NONE)
        return (true);
    now = held->at ? held->at : bridge_now(w);
    if (g->said && now - g->at < (uint64_t)w->failure_gap * 1000000u) {
        g->held++;
        g->sum += held->amount;
        return (false);
    }
    g->said = true;
    g->at = now;
    return (true);
}

static void put_held(char *text, size_t room, const say_gap_t *g, bool last)
{
    size_t len = strlen(text);
    unsigned long long sum = g->sum;

    if (g->sum && last)
        snprintf(text + len, room - len, ": %llu in %u records held back "
            "since the last of these lines", sum, g->held);
    else if (g->sum && !BRIDGE_CUT(gap_sum))
        snprintf(text + len, room - len, ", and %llu more in %u records "
            "held back", sum, g->held);
    else
        snprintf(text + len, room - len, ". Held back since the last of "
            "these lines: %u", g->held);
}

static void say_held(bridge_world_t *w, const say_held_t *held, char *text,
    bool last)
{
    say_gap_t *g = held->gap;

    if (g->held)
        put_held(text, SAY_GAP_LINE, g, last);
    g->held = 0;
    g->sum = 0;
    say_about(w, &held->about, "%s", text);
}

void say_gapped(bridge_world_t *w, const say_held_t *held,
    const char *format, ...)
{
    char text[SAY_GAP_LINE];
    va_list args;

    if (!gap_open(w, held))
        return;
    va_start(args, format);
    vsnprintf(text, sizeof(text), format, args);
    va_end(args);
    say_held(w, held, text, false);
}

void say_flushed(bridge_world_t *w, const say_held_t *held,
    const char *format, ...)
{
    char text[SAY_GAP_LINE];
    va_list args;

    if (!held->gap->held)
        return;
    va_start(args, format);
    vsnprintf(text, sizeof(text), format, args);
    va_end(args);
    say_held(w, held, text, true);
}
