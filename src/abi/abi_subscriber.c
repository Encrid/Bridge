/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "abi_slots.h"
#include "abi_subscribe.h"
#include "bridge_cut.h"

static int check_budget(subscribing_t *g)
{
    const bridge_world_t *w = g->m->w;
    uint32_t systems = BRIDGE_CUT(budget_systems);
    uint32_t terms = BRIDGE_CUT(budget_terms);

    if (w->system_count - w->parked + systems >= w->max_systems)
        return (abi_refuse(g->m, "it registers one more than [budget] "
            "systems of %u", w->max_systems));
    if (g->count + terms > w->max_terms)
        return (abi_refuse(g->m, "a%s %s asks for %u terms, which is more "
            "than [budget] terms of %u", g->events ? "n" : "", g->what,
            g->count, w->max_terms));
    return (0);
}

static int read_stated(subscribing_t *g)
{
    module_t *m = g->m;
    bool many = BRIDGE_CUT(abi_many_changes);
    const char *name = get_scratch(m, g->name_at, g->name_len);
    uint64_t terms_len = (uint64_t)g->count * sizeof(bridge_term_t);

    g->terms = g->count ? get_scratch(m, g->terms_at, terms_len) : "";
    g->changes = get_slots(m, g->changes_at, g->change_count);
    if (abi_check_name(m, g->what, name, g->name_len) || !name || !g->terms
        || !g->changes)
        return (abi_refuse(m, "%s: a name, a term or a change lies outside "
            "the scratch arena", g->what));
    if ((g->change_count > m->declared_count) & !many)
        return (abi_refuse(m, "a%s %s states %u changes, and the module "
            "declared %u types", g->events ? "n" : "", g->what,
            g->change_count, m->declared_count));
    memcpy(g->name, name, g->name_len);
    g->name[g->name_len] = 0;
    return (0);
}

static bool is_taken(const module_t *m, const char *name)
{
    uint32_t i = 0;

    while (i < m->system_count && strcmp(m->systems[i]->name, name))
        i++;
    if (i < m->system_count)
        return (true);
    i = 0;
    while (i < m->observer_count && strcmp(m->observers[i]->name, name))
        i++;
    return (i < m->observer_count);
}

static int check_name(subscribing_t *g)
{
    const char *name = g->name;
    const char *mark = strpbrk(name, "@:");
    bool reserved = BRIDGE_CUT(abi_reserved_name);
    bool twice = BRIDGE_CUT(abi_name_twice);
    bool bare = BRIDGE_CUT(abi_no_term);

    if ((!strcmp(name, "init") || !strcmp(name, "shutdown")
        || !strcmp(name, "reload")) & !reserved)
        return (abi_refuse(g->m, "'%s' is a reserved name, and no %s may "
            "take it", name, g->what));
    if (mark)
        return (abi_refuse(g->m, "'%s' has '%c' in it, and no %s may have "
            "'@' or ':' in its name", name, *mark, g->what));
    if (is_taken(g->m, name) & !twice)
        return (abi_refuse(g->m, "'%s' is registered twice", name));
    if ((g->events && !g->count) & !bare)
        return (abi_refuse(g->m, "observer '%s' has no term, and so nothing "
            "to observe", name));
    return (0);
}

int abi_check_subscriber(subscribing_t *g)
{
    return (check_budget(g) || read_stated(g) || check_name(g)
        || abi_check_idle(g) || abi_check_run(g) || abi_check_before(g)
        || abi_check_spans(g->m, 0, !g->events, g->events != 0));
}
