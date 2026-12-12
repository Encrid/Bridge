/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "storage_table.h"

static void copy_terms(storage_terms_t *t, const storage_term_t *terms,
    uint32_t count)
{
    while (count) {
        count--;
        t->type[count] = terms[count].type->id;
        t->oper[count] = terms[count].oper;
        t->picks |= terms[count].oper == STORAGE_PROBED;
        t->follows |= terms[count].oper == BRIDGE_TARGET_AND
            || terms[count].oper == BRIDGE_TARGET_NOT;
    }
}

static storage_terms_t *take_terms(storage_t *r, const storage_term_t *terms,
    uint32_t count)
{
    uint32_t room = r->table_room + 2;
    uint32_t k = 0;
    storage_terms_t *t;

    while (r->terms_pool[k].used)
        k++;
    t = &r->terms_pool[k];
    *t = (storage_terms_t){ .count = count, .used = true };
    t->type = r->term_types + (size_t)k * r->w->max_terms;
    t->oper = r->term_opers + (size_t)k * r->w->max_terms;
    t->list = r->lists + (size_t)k * 2 * room;
    t->pos = t->list + room;
    memset(t->list, 0, 8u * room);
    copy_terms(t, terms, count);
    return (t);
}

storage_terms_t *storage_add_system(storage_t *r, const storage_term_t *terms,
    uint32_t count)
{
    storage_terms_t *s = take_terms(r, terms, count);
    uint32_t t = 1;

    while (t < r->table_high) {
        if (r->tables[t].live && terms_read(r, s, t)) {
            s->filled += r->tables[t].filled;
            s->list[s->matched] = t;
            s->matched++;
            s->pos[t] = s->matched;
        }
        t++;
    }
    s->changed = true;
    r->systems[r->system_count] = s;
    r->system_count++;
    return (s);
}

storage_terms_t *storage_add_observer(storage_t *r,
    const storage_term_t *terms, uint32_t count,
    const storage_listener_t *listener)
{
    storage_terms_t *o = take_terms(r, terms, count);

    o->events = listener->events;
    o->heard = listener->heard;
    o->ctx = listener->ctx;
    if (o->events & BRIDGE_ON_MESSAGE)
        storage_hear_messages(r, o);
    r->observers[r->observer_count] = o;
    r->observer_count++;
    return (o);
}

void storage_forget(storage_t *r, storage_terms_t *terms)
{
    storage_terms_t **observers = r->observers;
    uint32_t i = 0;
    uint32_t k = 0;

    while (i < r->system_count && r->systems[i] != terms)
        i++;
    if (i < r->system_count) {
        r->system_count--;
        r->systems[i] = r->systems[r->system_count];
    }
    while (k < r->observer_count && observers[k] != terms)
        k++;
    if (k < r->observer_count && terms->events & BRIDGE_ON_MESSAGE)
        storage_unhear_messages(r, terms);
    if (k < r->observer_count) {
        r->observer_count--;
        memmove(&observers[k], &observers[k + 1],
            (r->observer_count - k) * sizeof(*observers));
    }
    terms->used = false;
}
