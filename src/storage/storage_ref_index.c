/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "storage_page.h"
#include "storage_ref.h"

static uint32_t take_entry(storage_t *r)
{
    uint32_t e = r->ref_free;

    if (e)
        r->ref_free = r->refs[e].h_next;
    else
        e = r->ref_high++;
    return (e);
}

static void link_target(storage_t *r, uint32_t e)
{
    uint32_t *head = &r->by_target[(uint32_t)r->refs[e].target];
    uint32_t tail;

    stamp_ref(r, e, r->refs[e].target);
    stamp_ref(r, *head, r->refs[e].target);
    r->refs[e].t_next = 0;
    if (!*head) {
        *head = e;
        r->refs[e].t_prev = e;
        return;
    }
    tail = r->refs[*head].t_prev;
    stamp_ref(r, tail, r->refs[e].target);
    r->refs[tail].t_next = e;
    r->refs[e].t_prev = tail;
    r->refs[*head].t_prev = e;
}

static void unlink_target(storage_t *r, uint32_t e)
{
    storage_ref_t *ref = &r->refs[e];
    uint32_t *head = &r->by_target[(uint32_t)ref->target];
    uint32_t prev = ref->t_prev;

    stamp_ref(r, prev, ref->target);
    stamp_ref(r, ref->t_next, ref->target);
    if (*head == e) {
        *head = ref->t_next;
        if (*head)
            r->refs[*head].t_prev = prev;
        return;
    }
    stamp_ref(r, *head, ref->target);
    r->refs[prev].t_next = ref->t_next;
    if (ref->t_next)
        r->refs[ref->t_next].t_prev = prev;
    else
        r->refs[*head].t_prev = prev;
}

void storage_add_ref(storage_t *r, uint32_t holder, uint32_t type,
    uint64_t target)
{
    uint32_t e = r->by_holder[holder];

    while (e && (r->refs[e].type != type || r->refs[e].target != target))
        e = r->refs[e].h_next;
    if (e)
        return;
    e = take_entry(r);
    stamp_ref(r, e, holder);
    r->refs[e] = (storage_ref_t){ .target = target, .holder = holder,
        .type = type, .h_next = r->by_holder[holder] };
    r->by_holder[holder] = e;
    link_target(r, e);
}

void storage_forget_ref(storage_t *r, uint32_t e)
{
    uint32_t *at = &r->by_holder[r->refs[e].holder];
    uint32_t by = 0;

    unlink_target(r, e);
    stamp_ref(r, e, r->refs[e].holder);
    while (*at != e) {
        by = *at;
        at = &r->refs[by].h_next;
    }
    stamp_ref(r, by, r->refs[e].holder);
    *at = r->refs[e].h_next;
    r->refs[e].type = REF_FREE;
    r->refs[e].h_next = r->ref_free;
    r->ref_free = e;
}
