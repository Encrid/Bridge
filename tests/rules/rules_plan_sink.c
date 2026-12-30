/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "rules_plan.h"

plan_heard_t plan_heard;

/*
** Whether a record tells of a module that sees no row where rows are. That is
** right only after the record of a shutdown whose spans have no room.
*/
static bool is_blind(const bridge_record_t *r)
{
    static const char FULL[] = "for all that its shutdown can read";
    char *full = plan_heard.full;
    const char *who = r->identity ? r->identity : "";

    if (strncmp(full, who, sizeof(plan_heard.full) - 1))
        full[0] = '\0';
    for (size_t i = 0; i + sizeof(FULL) <= r->len + 1; i++)
        if (!memcmp(r->text + i, FULL, sizeof(FULL) - 1))
            snprintf(full, sizeof(plan_heard.full), "%s", who);
    return (r->len == 6 && !memcmp(r->text, "unseen", 6) && !full[0]);
}

/* Keeps each record, and the text of the last error, for the rule. */
void plan_hear([[maybe_unused]] void *ud, const bridge_record_t *r)
{
    plan_record_t *k = &plan_heard.r[plan_heard.count % PLAN_HEARD];

    if (r->level <= BRIDGE_WARN)
        snprintf(plan_heard.error, sizeof(plan_heard.error), "%.*s",
            (int)r->len, r->text);
    plan_heard.strange += r->len == 14 && !memcmp(r->text, "strange memory",
        14);
    plan_heard.strange += is_blind(r);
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

/* How often an observer tells the leave of an entity, and the last name. */
uint32_t plan_find_told(const plan_heard_t *h, const char *told, uint64_t id,
    uint32_t *name)
{
    uint32_t n = 0;

    for (uint32_t i = 0; i + 1 < h->count && i + 1 < PLAN_HEARD; i++) {
        if (strcmp(h->r[i].text, told) || h->r[i].arg[1] != (uint32_t)id)
            continue;
        *name = h->r[i + 1].arg[1];
        n++;
    }
    return (n);
}

/*
** Reads the type that a field needs from the text of a refusal. The text names
** it without its namespace, if that is the one of the type with the field.
*/
bool plan_read_missing(const char *text, char *name, size_t len)
{
    const char *of = strstr(text, "type '");
    const char *field = strstr(text, "its descriptor says '");
    char space[128];
    char bare[128];

    if (!of || !field || sscanf(of, "type '%127[^':]", space) != 1
        || sscanf(field, "its descriptor says '%127[^']", bare) != 1)
        return (false);
    if (strchr(bare, ':'))
        (void)snprintf(name, len, "%s", bare);
    else
        (void)snprintf(name, len, "%s:%s", space, bare);
    return (true);
}

void plan_add(plan_t *p, const char *format, ...)
{
    va_list ap;
    int len;

    if (p->count >= PLAN_LINES) {
        printf("a plan has more than %u lines\n", PLAN_LINES);
        (void)fflush(stdout);
        abort();
    }
    va_start(ap, format);
    len = vsnprintf(p->lines[p->count], PLAN_LINE, format, ap);
    va_end(ap);
    if (len >= (int)PLAN_LINE) {
        printf("a line of a plan has more than %u bytes\n", PLAN_LINE);
        (void)fflush(stdout);
        abort();
    }
    p->count++;
}
