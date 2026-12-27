/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "bridge_cut.h"
#include "storage_list.h"
#include "storage_publish.h"

void storage_hear_messages(storage_t *r, storage_terms_t *o)
{
    storage_type_t *type = r->types[o->type[0]];

    o->next_hearer = type->hearers;
    type->hearers = o;
}

void storage_unhear_messages(storage_t *r, const storage_terms_t *o)
{
    storage_terms_t **at = &r->types[o->type[0]]->hearers;

    while (*at != o)
        at = &(*at)->next_hearer;
    *at = o->next_hearer;
}

uint32_t storage_send(storage_t *r, const change_t *ch, const uint8_t *value)
{
    bridge_world_t *w = r->w;
    const storage_type_t *type = ch->c->type;
    uint32_t at = w->message_used;
    uint64_t end = (uint64_t)at + MESSAGE_HEAD + ((ch->size + 7ull) & ~7ull);

    if (end + BRIDGE_CUT(message_fits) > w->messages_len)
        return (1);
    memcpy(w->messages + at, &type->id, 4);
    memcpy(w->messages + at + 4, &ch->size, 4);
    memcpy(w->messages + at + MESSAGE_HEAD, value, ch->size);
    w->message_used = (uint32_t)end;
    if (w->message_used > w->message_peak)
        w->message_peak = w->message_used;
    for (storage_terms_t *o = type->hearers; o; o = o->next_hearer)
        o->heard(o->ctx, at + MESSAGE_HEAD, BRIDGE_ON_MESSAGE, nullptr);
    return (0);
}

int storage_write_messages(publish_t *p, uint32_t q)
{
    module_t *m = p->m;
    const bridge_system_t *sys = m->observers[q];
    uint32_t size = sys->asked[0].type->size;
    uint32_t queries = (uint32_t)sizeof(bridge_query_t) * m->system_count;
    bridge_list_t *slot = (bridge_list_t *)(m->priv + m->spans + queries) + q;
    uint64_t at = (p->at + 7u) & ~7ull;

    if (sys->pending_count > sys->pending_room
        || at + (uint64_t)sys->pending_count * size > p->end)
        return (1);
    slot->count = sys->pending_count;
    slot->at = (uint32_t)at;
    for (uint32_t k = 0; k < sys->pending_count; k++)
        memcpy(m->priv + at + (uint64_t)k * size,
            m->w->messages + sys->pending[k].id, size);
    p->at = (at + (uint64_t)sys->pending_count * size + 7u) & ~7ull;
    return (0);
}

int storage_read_messages(const storage_t *r, const storage_type_t *type,
    uint8_t *out, uint32_t len)
{
    const bridge_world_t *w = r->w;
    uint32_t at = 0;
    uint32_t pair[2];
    uint32_t put = 0;
    int count = 0;
    bool fits;

    while (at < w->message_used) {
        memcpy(pair, w->messages + at, sizeof(pair));
        fits = pair[0] == type->id && out && len - put >= pair[1];
        if (fits)
            memcpy(out + put, w->messages + at + MESSAGE_HEAD, pair[1]);
        put += fits ? pair[1] : 0;
        count += pair[0] == type->id;
        at += MESSAGE_HEAD + ((pair[1] + 7u) & ~7u);
    }
    return (count);
}
