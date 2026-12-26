/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "abi_subscribe.h"
#include "bridge_cut.h"

static int check_changed(subscribing_t *g, const bridge_term_t *t)
{
    if (t->oper == BRIDGE_CHANGED && g->events)
        return (abi_refuse(g->m, "%s: an observer hears no write in place, "
            "so it has no term of BRIDGE_CHANGED", g->of));
    if (t->oper == BRIDGE_CHANGED && !g->m->w->track_changes)
        return (abi_refuse(g->m, "%s: BRIDGE_CHANGED needs track_changes of "
            "the deployment", g->of));
    return (0);
}

static int check_values(subscribing_t *g, const bridge_term_t *t)
{
    bool unset = BRIDGE_CUT(abi_access_unset);
    bool neither = BRIDGE_CUT(abi_access_neither);
    bool loose = BRIDGE_CUT(abi_oper_unset);

    if ((!t->access) & !unset)
        return (abi_refuse(g->m, "%s: its access is unset", g->of));
    if ((t->access > BRIDGE_WRITE) & !neither)
        return (abi_refuse(g->m, "%s: its access is %u, and there is read "
            "and write", g->of, t->access));
    if ((!t->oper) & !loose)
        return (abi_refuse(g->m, "%s: its operator is unset", g->of));
    if (t->oper > BRIDGE_TARGET_NOT)
        return (abi_refuse(g->m, "%s: its operator is %u, and there are "
            "seven", g->of, t->oper));
    return (check_changed(g, t));
}

static int check_target(subscribing_t *g, const bridge_term_t *t,
    const declared_type_t *c)
{
    bool cut = BRIDGE_CUT(abi_term_write_grant);

    if (t->field && t->oper < BRIDGE_TARGET_AND)
        return (abi_refuse(g->m, "%s: its field is %u, and only a target "
            "term follows a field", g->of, t->field));
    if (t->oper >= BRIDGE_TARGET_AND && g->events)
        return (abi_refuse(g->m, "%s: an observer hears the components of "
            "its own entity, so it has no target term", g->of));
    if (abi_check_heard(g, t, c))
        return (1);
    if ((t->access == BRIDGE_WRITE && !abi_may_hold(g->m, c, true)) & !cut)
        return (abi_refuse(g->m, "%s '%s' may not write '%s': no grant says "
            "so", g->what, g->name, c->name));
    return (0);
}

static int check_walked(subscribing_t *g, const bridge_term_t *t,
    const declared_type_t *c)
{
    if (g->events || t->oper == BRIDGE_OPTIONAL
        || t->oper >= BRIDGE_TARGET_AND)
        return (0);
    if (c->storage == BRIDGE_SINGLETON)
        return (abi_refuse(g->m, "%s: '%s' is a singleton, and is on no "
            "entity a system walks. It is stated optional and read where it "
            "is", g->of, c->name));
    if (c->storage == BRIDGE_DIRECT_INDEXED)
        return (abi_refuse(g->m, "%s: '%s' is direct-indexed, and does not "
            "select what a system walks. It is stated optional and reached "
            "by the entity's id", g->of, c->name));
    return (0);
}

int abi_check_term(subscribing_t *g, const bridge_term_t *t)
{
    module_t *m = g->m;
    const declared_type_t *c;

    if (t->slot >= m->declared_count)
        return (abi_refuse(m, "%s names slot %u, which it never declared",
            g->of, t->slot));
    c = m->declared[t->slot];
    if (check_values(g, t) || check_target(g, t, c))
        return (1);
    if (t->access == BRIDGE_WRITE && storage_holds_refs(c->type))
        return (abi_refuse(m, "%s: '%s' holds a reference that clears or "
            "cascades, which only an attach changes", g->of, c->name));
    if (m->refused)
        return (1);
    if (t->oper == BRIDGE_OR)
        return (abi_check_member(g, c));
    return (check_walked(g, t, c));
}
