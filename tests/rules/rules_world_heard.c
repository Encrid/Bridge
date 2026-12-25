/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "rules_area_world.h"

static char heard[8192];
static uint32_t heard_len;
static world_line_t lines[WORLD_LINES];
static uint32_t line_count;

void world_hear([[maybe_unused]] void *ud, const bridge_record_t *r)
{
    world_line_t *l = &lines[line_count < WORLD_LINES ? line_count : 0];
    int n = snprintf(heard + heard_len, sizeof(heard) - heard_len, "%.*s\n",
        (int)r->len, r->text);

    if (n > 0 && heard_len + (uint32_t)n < sizeof(heard))
        heard_len += (uint32_t)n;
    line_count++;
    *l = (world_line_t){ .len = r->len, .barriers = r->barriers,
        .arg = { r->arg[0], r->arg[1] }, .level = r->level };
    snprintf(l->identity, sizeof(l->identity), "%s",
        r->identity ? r->identity : "(null)");
    snprintf(l->system, sizeof(l->system), "%s",
        r->system ? r->system : "(null)");
    memcpy(l->text, r->text, r->len < sizeof(l->text) ? r->len
        : sizeof(l->text));
}

void world_forget(void)
{
    heard[0] = '\0';
    heard_len = 0;
    line_count = 0;
}

const char *world_heard(void)
{
    return (heard);
}

uint32_t world_count_lines(void)
{
    return (line_count);
}

const world_line_t *world_get_line(uint32_t i)
{
    return (&lines[i]);
}
