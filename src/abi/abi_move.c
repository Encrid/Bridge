/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "abi_declare.h"
#include "bridge_cut.h"

static int refuse_carried(module_t *m, const declared_type_t *c,
    enum bridge_storage kept, uint32_t carriers)
{
    bool lost = kept == BRIDGE_MESSAGE && !BRIDGE_CUT(abi_move_message);

    if (kept == BRIDGE_SINGLETON && carriers > 1)
        return (abi_refuse(m, "type '%s' is carried by %u entities, and is "
            "not moved to a singleton: nothing says which of them has its "
            "value", c->name, carriers));
    if (lost && carriers)
        return (abi_refuse(m, "type '%s' is carried by %u entities, and is "
            "not moved to a message: no entity carries a message", c->name,
            carriers));
    return (0);
}

int abi_check_move(module_t *m, const declared_type_t *c,
    enum bridge_storage kept)
{
    storage_t *storage = m->w->storage;
    uint32_t carriers = storage_count_carriers(storage, c->type);
    uint32_t off = storage_count_off(storage, c->type);

    if (c->storage == BRIDGE_SINGLETON)
        return (abi_refuse(m, "type '%s' is a singleton, and is not moved to "
            "%s: there is no entity to carry it", c->name,
            ABI_STORAGE_NAMES[kept]));
    if (refuse_carried(m, c, kept, carriers))
        return (1);
    if (!off || abi_accepts(m, c->name, off))
        return (0);
    return (abi_refuse(m, "type '%s' is a toggle that is off for %u rows, and "
        "as %s they are carried like the rest. That is a loss this reload "
        "does not accept: '%s'", c->name, off, ABI_STORAGE_NAMES[kept],
        c->name));
}
