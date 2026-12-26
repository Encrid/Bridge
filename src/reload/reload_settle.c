/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_cut.h"
#include "reload.h"

static void hold_anew(declared_type_t *holder, declared_type_t *c)
{
    schema_field_t *fields = holder->s.fields;
    declared_type_t *was = c->replaces;

    for (uint32_t k = 0; k < holder->s.field_count; k++)
        fields[k].type = fields[k].type == was ? c : fields[k].type;
    for (uint32_t k = 0; k < holder->dep_count; k++) {
        if (holder->deps[k] != was)
            continue;
        holder->deps[k] = c;
        c->users++;
        was->users--;
    }
}

static void give_holders(bridge_world_t *w, declared_type_t *c)
{
    bool cut = BRIDGE_CUT(reload_holds_old);
    bool relaid = c->replaces->runs && !BRIDGE_CUT(reload_holds_relaid);

    for (uint32_t i = 0; i < w->type_count && !cut && !relaid; i++) {
        if (!w->types[i]->superseded)
            hold_anew(w->types[i], c);
    }
}

void reload_settle(bridge_world_t *w, module_t *n)
{
    say_t about = { n, nullptr, BRIDGE_WARN };
    uint32_t i = 0;

    while (i < n->declared_count) {
        if (n->declared[i]->replaces)
            give_holders(w, n->declared[i]);
        n->declared[i]->replaces = nullptr;
        i++;
    }
    i = 0;
    while (i < n->loss_count) {
        say_about(w, &about, "module '%s' is reloaded, and '%s' is lost from "
            "%u rows, as it accepted", n->identity, n->losses[i],
            n->loss_rows[i] - 1);
        i++;
    }
}
