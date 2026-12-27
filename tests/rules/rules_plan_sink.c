/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "rules_plan.h"

plan_heard_t plan_heard;

/* Keeps each record, and the text of the last error, for the rule. */
void plan_hear([[maybe_unused]] void *ud, const bridge_record_t *r)
{
    plan_record_t *k = &plan_heard.r[plan_heard.count % PLAN_HEARD];

    if (r->level <= BRIDGE_WARN)
        snprintf(plan_heard.error, sizeof(plan_heard.error), "%.*s",
            (int)r->len, r->text);
    plan_heard.strange += r->len == 14 && !memcmp(r->text, "strange memory",
        14);
    if (plan_heard.count >= PLAN_HEARD)
        return;
    *k = (plan_record_t){ .arg = { r->arg[0], r->arg[1] }, .place = r->place,
        .barriers = r->barriers, .ended = plan_ended, .len = (uint32_t)r->len,
        .level = r->level };
    snprintf(k->text, sizeof(k->text), "%.*s", (int)r->len, r->text);
    snprintf(k->system, sizeof(k->system), "%s", r->system ? r->system
        : "");
    snprintf(k->identity, sizeof(k->identity), "%s", r->identity
        ? r->identity : "");
    plan_heard.count++;
}

void plan_forget(void)
{
    plan_heard.count = 0;
    plan_heard.error[0] = '\0';
}

/* Gives whether the last error, or an error kept, holds text. */
bool plan_said(const char *text)
{
    bool found = strstr(plan_heard.error, text) != nullptr;

    for (uint32_t i = 0; i < plan_heard.count && i < PLAN_HEARD; i++)
        found = found || (plan_heard.r[i].level <= BRIDGE_WARN && strstr(
            plan_heard.r[i].text, text));
    return (found);
}

/* The records whose text holds this one. */
uint32_t plan_count_text(const char *text)
{
    uint32_t n = 0;

    for (uint32_t i = 0; i < plan_heard.count && i < PLAN_HEARD; i++)
        n += strstr(plan_heard.r[i].text, text) != nullptr;
    return (n);
}

/* Counts the records of text, of a module whose identity starts so. */
uint32_t plan_count_said(const char *text, const char *identity)
{
    uint32_t n = 0;

    for (uint32_t i = 0; i < plan_heard.count && i < PLAN_HEARD; i++)
        n += !strcmp(plan_heard.r[i].text, text) && !strncmp(
            plan_heard.r[i].identity, identity, strlen(identity));
    return (n);
}

void plan_add(plan_t *p, const char *format, ...)
{
    va_list ap;

    if (p->count >= PLAN_LINES)
        return;
    va_start(ap, format);
    vsnprintf(p->lines[p->count], PLAN_LINE, format, ap);
    va_end(ap);
    p->count++;
}
