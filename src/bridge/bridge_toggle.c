/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_inside.h"
#include "say.h"

int bridge_check_toggle(module_t *m, const bridge_edit_t *e, uint64_t slot)
{
    const declared_type_t *c = m->declared[slot];

    if (e->kind != BRIDGE_EDIT_TOGGLE)
        return (abi_refuse(m, "an edit of kind %u is no kind", e->kind));
    if (c->storage != BRIDGE_TOGGLE)
        return (abi_refuse(m, "toggle: '%s' is kept as no toggle", c->name));
    if (!m->may_write[slot])
        return (abi_refuse(m, "it may not toggle '%s': no grant says so",
            c->name));
    if (!e->id)
        return (abi_refuse(m, "toggle: the id 0 is no entity"));
    return (0);
}

static bool is_on(const bridge_edit_t *e)
{
    const uint8_t *value = e->value;

    return (value && *value);
}

int bridge_apply_toggles(bridge_world_t *w, const module_t *m,
    const bridge_edit_t *edits, uint32_t count)
{
    const declared_type_t *c;
    int result = 0;

    for (uint32_t i = 0; i < count; i++) {
        if (edits[i].kind != BRIDGE_EDIT_TOGGLE)
            continue;
        c = w->listed[edits[i].type];
        if (storage_set_toggle(w->storage, edits[i].id, c->type,
            is_on(&edits[i])))
            continue;
        say_error(w, "module '%s' toggles nothing of entity %llu: it holds "
            "no '%s'", m->identity, (unsigned long long)edits[i].id, c->name);
        result = 1;
    }
    if (w->validate)
        storage_validate_baseline(w->storage);
    return (result);
}
