/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "abi_declare.h"
#include "abi_entry.h"
#include "abi_subscribe.h"
#include "bridge_cut.h"

constexpr uint32_t UNSENT = 1u << SCHEMA_TEXT | 1u << SCHEMA_LIST
    | 1u << SCHEMA_REF_CLEAR | 1u << SCHEMA_REF_CASCADE;

int abi_check_message(declaring_t *g)
{
    if (g->d.storage != BRIDGE_MESSAGE)
        return (0);
    if (!g->m->w->messages_len)
        return (abi_refuse(g->m, "type '%s' is a message, and [budget] "
            "messages is none", g->name));
    if (!abi_count_in(&g->s, UNSENT))
        return (0);
    return (abi_refuse(g->m, "type '%s' is a message, and holds a list, a "
        "string or a reference that clears or cascades", g->name));
}

int abi_check_heard(subscribing_t *g, const bridge_term_t *t,
    const declared_type_t *c)
{
    bool hears = (g->events & BRIDGE_ON_MESSAGE) != 0;

    if (hears && c->storage != BRIDGE_MESSAGE)
        return (abi_refuse(g->m, "%s: an observer of BRIDGE_ON_MESSAGE "
            "hears a message, and '%s' is none", g->of, c->name));
    if (!hears && c->storage == BRIDGE_MESSAGE)
        return (abi_refuse(g->m, "%s: '%s' is a message, which only an "
            "observer of BRIDGE_ON_MESSAGE reads", g->of, c->name));
    if (hears && (t->oper != BRIDGE_AND || t->access != BRIDGE_READ))
        return (abi_refuse(g->m, "%s: an observer of BRIDGE_ON_MESSAGE "
            "reads its message, with BRIDGE_AND and BRIDGE_READ", g->of));
    return (0);
}

int abi_check_events(module_t *m, const bridge_observer_statement_t *o)
{
    uint32_t known = BRIDGE_ON_ENTER | BRIDGE_ON_ATTACH | BRIDGE_ON_LEAVE
        | BRIDGE_ON_MESSAGE;
    bool cut = BRIDGE_CUT(abi_events_unset);

    if ((!o->events || o->events & ~known) & !cut)
        return (abi_refuse(m, "observe: its events are unset, or name one "
            "there is not"));
    if (!(o->events & BRIDGE_ON_MESSAGE))
        return (0);
    if (o->events == BRIDGE_ON_MESSAGE && o->term_count == 1)
        return (0);
    return (abi_refuse(m, "observe: BRIDGE_ON_MESSAGE is heard alone, with "
        "one term"));
}

int abi_send(void *ud, const uint64_t *a, [[maybe_unused]] uint64_t *r)
{
    module_t *m = ud;
    declared_type_t *c = abi_check_written(m, a[0], "send");
    change_t ch = { 0, c, c ? c->size : 0, CHANGE_SEND };
    const void *value = c ? c->zero : nullptr;

    if (!c)
        return (1);
    if (c->storage != BRIDGE_MESSAGE)
        return (abi_refuse(m, "send: '%s' is no message", c->name));
    if (!c->size && a[1] != BRIDGE_ZEROED)
        return (abi_refuse(m, "send: '%s' is a tag, and is handed a value",
            c->name));
    if (a[1] != BRIDGE_ZEROED)
        value = get_scratch(m, a[1], c->size);
    if (!value)
        return (abi_refuse(m, "send: the value lies outside the scratch "
            "arena"));
    return (queue_change(m, &ch, ch.size, value));
}
