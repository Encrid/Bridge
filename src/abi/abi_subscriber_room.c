/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "abi_subscribe.h"
#include "bits.h"
#include "bridge_cut.h"

static_assert(alignof(system_term_t) % alignof(uint64_t) == 0);
static_assert(sizeof(declared_type_t *) % alignof(uint64_t) == 0);
static_assert(alignof(system_use_t) <= alignof(uint64_t));

void abi_free_subscriber(subscribing_t *g)
{
    bridge_system_t *s = g->s;

    if (s) {
        free(s->name);
        free(s->full);
        free(s->pending);
        free(s->removed);
    }
    free(s);
    free(g->asked);
    g->s = nullptr;
    g->asked = nullptr;
}

static bool make_room(subscribing_t *g)
{
    module_t *m = g->m;
    bridge_world_t *w = m->w;
    bridge_system_t ***mine = g->events ? &m->observers : &m->systems;
    size_t have = g->slot;
    size_t held = w->system_count;
    void *all = realloc(w->systems, (held + 1) * sizeof(*w->systems));
    void *own = realloc(*mine, (have + 1) * sizeof(**mine));

    if (all)
        w->systems = all;
    if (own)
        *mine = own;
    return (all && own);
}

static bool name_system(subscribing_t *g)
{
    const module_t *m = g->m;
    bridge_system_t *s = g->s;
    uint32_t room = m->spans_len / (uint32_t)sizeof(bridge_trigger_t);
    uint32_t copies = 1u + BRIDGE_CUT(trace_name_moves);
    char full[512];

    snprintf(full, 256, "%s:%s", m->stem, g->name);
    s->name = copy_text(g->name, strlen(g->name));
    s->full_len = (uint32_t)strlen(full);
    if (copies > 1u)
        memcpy(full + s->full_len + 1u, full, s->full_len);
    s->full = copy_text(full, copies * (s->full_len + 1u) - 1u);
    s->named = schedule_find_name(&m->w->order, full);
    if (g->events) {
        s->pending_room = room;
        s->pending = calloc(room ? room : 1, sizeof(*s->pending));
    }
    return (s->name && s->full && (!g->events || s->pending));
}

static size_t get_block_size(const subscribing_t *g)
{
    return (sizeof(bridge_system_t) + g->count * sizeof(system_term_t)
        + g->change_count * sizeof(declared_type_t *)
        + bits_words(g->slot) * sizeof(uint64_t)
        + (g->count + g->change_count) * sizeof(system_use_t));
}

int abi_alloc_subscriber(subscribing_t *g)
{
    bridge_system_t *s = calloc(1, get_block_size(g));
    bool had;

    g->s = s;
    g->asked = calloc(g->count + 1, sizeof(*g->asked));
    had = make_room(g);
    had = s && name_system(g) && had && g->asked;
    if (had && abi_marks(g->m, 1)) {
        s->changes = (declared_type_t **)(void *)&s->term[g->count];
        s->stated_before = (uint64_t *)(void *)&s->changes[g->change_count];
        s->use = (system_use_t *)(void *)&s->stated_before[
            bits_words(g->slot)];
        return (0);
    }
    abi_free_subscriber(g);
    return (abi_refuse(g->m, "out of memory: there was none for %s '%s'",
        g->what, g->name));
}
