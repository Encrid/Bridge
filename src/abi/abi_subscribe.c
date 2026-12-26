/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "abi_slots.h"
#include "abi_subscribe.h"
#include "bridge_cut.h"

static int read_changes(subscribing_t *g)
{
    module_t *m = g->m;
    bridge_system_t *s = g->s;
    const char *at = g->changes;
    uint32_t slot;
    bool cut = BRIDGE_CUT(abi_change_grant);

    for (uint32_t i = 0; i < g->change_count; i++) {
        slot = get_slot(at, i);
        if (slot >= m->declared_count)
            abi_refuse(m, "change %u of %s '%s' names slot %u, which it "
                "never declared", i, g->what, g->name, slot);
        if ((!m->refused && !abi_may_hold(m, m->declared[slot], true)) & !cut)
            abi_refuse(m, "%s '%s' may not attach or detach '%s': no grant "
                "says so", g->what, g->name, m->declared[slot]->name);
        if (m->refused)
            return (1);
        s->changes[s->change_count++] = m->declared[slot];
    }
    return (0);
}

static int read_term(subscribing_t *g, uint32_t i)
{
    bridge_system_t *s = g->s;
    declared_type_t *c;
    bridge_term_t t;
    bool not;

    memcpy(&t, &g->terms[i], sizeof(t));
    snprintf(g->of, sizeof(g->of), "term %u of %s '%s'", i, g->what, g->name);
    if (abi_check_term(g, &t))
        return (1);
    c = g->m->declared[t.slot];
    g->asked[i].type = c->type;
    g->asked[i].oper = t.oper == BRIDGE_CHANGED ? BRIDGE_AND : t.oper;
    not = t.oper == BRIDGE_NOT || t.oper == BRIDGE_TARGET_NOT;
    s->term[i].touches = not ? nullptr : c;
    s->term[i].writes = !not && t.access == BRIDGE_WRITE;
    s->term[i].field = t.field;
    s->term[i].filters = t.oper == BRIDGE_CHANGED;
    s->term[i].stated = t.oper;
    s->filters = s->filters || t.oper == BRIDGE_CHANGED;
    return (0);
}

static void hand_over(subscribing_t *g)
{
    storage_t *storage = g->m->w->storage;
    bridge_system_t *s = g->s;
    storage_listener_t hears = { g->events, abi_hear, s };

    if (g->events)
        s->matched = storage_add_observer(storage, g->asked, g->count, &hears);
    if (!g->events && g->count)
        s->matched = storage_add_system(storage, g->asked, g->count);
    s->asked = g->asked;
    s->events = g->events;
    s->m = g->m;
    s->phase = g->phase;
    s->terms = g->count;
    s->observer = g->events != 0;
    s->slot = g->slot;
    s->skips_idle = g->idle == BRIDGE_IDLE_SKIP;
    s->exclusive = g->run == BRIDGE_RUN_EXCLUSIVE;
    s->pinned = !g->events && g->run == BRIDGE_RUN_PINNED;
    s->split = !g->events && g->run == BRIDGE_RUN_SPLIT;
    g->m->renewed += s->matched && storage_renews(s->matched);
}

static uint32_t list_system(subscribing_t *g)
{
    module_t *m = g->m;
    bridge_world_t *w = m->w;

    w->systems[w->system_count++] = g->s;
    if (g->events)
        m->observers[m->observer_count++] = g->s;
    else
        m->systems[m->system_count++] = g->s;
    m->pins += g->s->pinned;
    g->s->fresh = true;
    g->s->dirty = true;
    g->s->off = abi_was_off(g);
    schedule_index_system(g->s);
    return (g->slot);
}

int abi_subscribe(subscribing_t *g, uint64_t *r)
{
    int refused;
    uint32_t i = 0;

    g->what = g->events ? "observer" : "system";
    g->slot = g->events ? g->m->observer_count : g->m->system_count;
    if (abi_check_subscriber(g) || abi_alloc_subscriber(g))
        return (1);
    refused = read_changes(g) || abi_read_before(g);
    while (!refused && i < g->count) {
        refused = read_term(g, i);
        i++;
    }
    if (refused || abi_check_groups(g) || abi_lead_sparse(g)
        || abi_check_targets(g) || abi_room_removed(g)) {
        abi_free_subscriber(g);
        return (1);
    }
    hand_over(g);
    r[0] = list_system(g);
    return (0);
}
