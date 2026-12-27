/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdlib.h>

#include "abi_declare.h"
#include "bridge_cut.h"

static int say_unfit(declaring_t *g)
{
    const bridge_world_t *w = g->m->w;
    const char *also = g->lists.count ? ", and the cells of its lists" : "";
    bool single = !BRIDGE_CUT(singleton_room);

    if ((g->d.storage == BRIDGE_SINGLETON) & single)
        return (abi_refuse(g->m, "type '%s' is a singleton, and [budget] "
            "columns of %u bytes has no room for its %u bytes%s", g->name,
            w->columns_len, g->d.size, also));
    if (g->d.storage != BRIDGE_DIRECT_INDEXED || BRIDGE_CUT(unmade_direct))
        return (abi_refuse(g->m, "type '%s' holds %u lists or strings, and "
            "[budget] columns of %u bytes has no room for their cells",
            g->name, g->lists.count, w->columns_len));
    return (abi_refuse(g->m, "type '%s' is direct-indexed, and [budget] "
        "columns of %u bytes has no room for a cell of %u bytes for each of "
        "%u entities%s", g->name, w->columns_len, g->d.size, w->entities,
        also));
}

int abi_say_unmade(declaring_t *g, declared_type_t *c)
{
    free(g->refs.at);
    free(g->lists.at);
    schema_free(&g->s);
    free(g->text);
    g->text = nullptr;
    if (!c)
        return (abi_refuse(g->m, "out of memory: there was none for type "
            "'%s'", g->name));
    module_free_type(c);
    return (say_unfit(g));
}
