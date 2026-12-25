/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "rules_schedule.h"

/* Adds count types <ns>:T0, <ns>:T1, ... of { uint32_t v; } to the plan. */
void schedule_add_types(plan_t *p, const char *ns, uint32_t count)
{
    for (uint32_t k = 0; k < count; k++)
        plan_add(p, "t 1 1 4 4 %s:T%u { uint32_t v; }", ns, k);
}

/* Opens a world and loads pa:one with the plan p. */
bool schedule_open(plan_world_t *w, const plan_t *p, rules_try_t *t)
{
    plan_module_t m = { .identity = "pa:one@0.1.0", .file = "planned" };

    if (!plan_open(w) && !plan_load(w, p, &m))
        return (true);
    snprintf(t->why, sizeof(t->why), "no world: %s", plan_heard.error);
    return (false);
}

/* The place of the last "ran" of a system of a module, or UINT32_MAX. */
uint32_t schedule_place(const char *identity, const char *system)
{
    uint32_t place = UINT32_MAX;
    const plan_record_t *k;
    size_t n = strlen(system);
    size_t len;

    for (uint32_t i = 0; i < plan_heard.count && i < PLAN_HEARD; i++) {
        k = &plan_heard.r[i];
        len = strlen(k->system);
        if (!strcmp(k->text, "ran") && !strcmp(k->identity, identity)
            && len >= n && !strcmp(k->system + len - n, system))
            place = k->place;
    }
    return (place);
}

/* Attaches pa:T<type> of pa:one to each id, zero, in 1 write. */
bool schedule_attach(plan_world_t *w, const uint64_t *ids, uint32_t count,
    uint32_t type)
{
    static const uint32_t zero;
    bridge_edit_t edits[TELL_ENTITIES * 2];
    char name[16];
    uint32_t index;

    snprintf(name, sizeof(name), "pa:T%u", type);
    index = plan_find_type(w->h.w, name);
    for (uint32_t i = 0; i < count && i < TELL_ENTITIES * 2; i++)
        edits[i] = (bridge_edit_t){ BRIDGE_EDIT_ATTACH, index, ids[i], &zero };
    return (bridge_write(w->h.w, "pa:one@0.1.0", edits, count) == 0);
}
