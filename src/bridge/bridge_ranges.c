/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdlib.h>
#include <string.h>

#include "bridge_cut.h"
#include "bridge_inside.h"
#include "say.h"

static int by_first(const void *a, const void *b)
{
    const id_range_t *x = a;
    const id_range_t *y = b;

    if (x->first == y->first)
        return (((x->slot > y->slot) - (x->slot < y->slot))
            * (1 - 2 * (int)BRIDGE_CUT(range_ties)));
    return (x->first > y->first ? 1 : -1);
}

static int take_one(bridge_world_t *w, const bridge_range_t *g, uint32_t i,
    uint32_t entities)
{
    const char *m = g->module;
    const char *colon = m ? strchr(m, ':') : nullptr;

    if (!g->first || !g->count || g->count >= entities
        || g->first > entities - g->count) {
        say_error(w, "[ranges] range %u holds %u ids from %u, and the ids "
            "are 1 to %u", i, g->count, g->first, entities - 1);
        return (1);
    }
    if (m && (!colon || colon == m || !colon[1] || strchr(colon + 1, ':')
        || strchr(m, '@') || strlen(m) > BRIDGE_IDENTITY_MOST)) {
        say_error(w, "[ranges] range %u names the module '%s', and a module "
            "is named namespace:name", i, m);
        return (1);
    }
    w->ranges[i] = (id_range_t){ m ? copy_text(m, strlen(m)) : nullptr,
        g->first, g->first + g->count, g->first / 64, i };
    w->range_count++;
    return (bridge_lacks(w, !m || w->ranges[i].module ? w : nullptr,
        "its ranges of ids"));
}

static int named_twice(bridge_world_t *w, uint32_t k)
{
    const id_range_t *a = &w->ranges[k];
    const id_range_t *b;
    uint32_t lo;

    for (uint32_t j = k + 1; a->module && j < w->range_count; j++) {
        b = &w->ranges[j];
        if (b->module && !strcmp(a->module, b->module)) {
            lo = a->slot < b->slot ? a->slot : b->slot;
            say_error(w, "[ranges] ranges %u and %u both name the module "
                "'%s'", lo, a->slot ^ b->slot ^ lo, a->module);
            return (1);
        }
    }
    return (0);
}

static int check_pairs(bridge_world_t *w)
{
    const id_range_t *a;
    const id_range_t *b;
    uint32_t lo;

    for (uint32_t k = 0; k < w->range_count; k++) {
        w->range_place[w->ranges[k].slot] = k;
        if (named_twice(w, k))
            return (1);
        a = &w->ranges[k];
        b = k + 1 < w->range_count ? &w->ranges[k + 1] : nullptr;
        if (b && a->end > b->first) {
            lo = a->slot < b->slot ? a->slot : b->slot;
            say_error(w, "[ranges] ranges %u and %u share the id %u", lo,
                a->slot ^ b->slot ^ lo, b->first);
            return (1);
        }
    }
    return (0);
}

int bridge_take_ranges(bridge_world_t *w, const bridge_config_t *cfg)
{
    uint32_t count = cfg->range_count;

    if (!count)
        return (0);
    if (!cfg->ranges) {
        say_error(w, "[ranges] states %u ranges, and gives no list", count);
        return (1);
    }
    w->ranges = calloc(count, sizeof(*w->ranges));
    w->range_place = calloc(count, sizeof(*w->range_place));
    if (bridge_lacks(w, w->ranges && w->range_place ? w : nullptr,
        "its ranges of ids"))
        return (1);
    for (uint32_t i = 0; i < count; i++)
        if (take_one(w, &cfg->ranges[i], i, cfg->budget.entities))
            return (1);
    qsort(w->ranges, count, sizeof(*w->ranges), by_first);
    return (check_pairs(w));
}
