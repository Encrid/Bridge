/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "rules_abi.h"

/* Keeps bytes that the module puts in its scratch, and gives their word. */
uint32_t abi_blob(abi_plan_t *p, const void *bytes, uint32_t len)
{
    uint32_t k = p->blob_count;

    if (k == ABI_BLOBS || len > ABI_BYTES)
        return (0);
    memcpy(p->blobs[k], bytes, len);
    p->blob_len[k] = len;
    p->blob_count++;
    return (ABI_BLOB | k);
}

void abi_step(abi_plan_t *p, const abi_step_t *s)
{
    if (p->step_count < ABI_STEPS)
        p->steps[p->step_count++] = *s;
}

/* Adds a declare of d, and gives the slot it takes if it loads. */
uint32_t abi_declare_plan(abi_plan_t *p, const abi_decl_t *d, uint32_t when)
{
    uint32_t len = d->name_len ? d->name_len : (uint32_t)strlen(d->name);
    uint32_t desc = d->desc ? (uint32_t)strlen(d->desc) : 0;
    abi_step_t s = { { ABI_DECLARE, when, sizeof(bridge_declaration_t),
        d->name_at >= 0 ? d->name_at : abi_blob(p, d->name, len), len,
        d->kind, d->size, d->align, desc ? abi_blob(p, d->desc, desc) : 0,
        desc, d->on_unload, d->storage, d->on_destroy,
        BRIDGE_ON_CLONE_COPY }, 14 };

    abi_step(p, &s);
    return (p->declared++);
}

/* Adds an add_system of s, or an observe when s states events. */
void abi_subscribe_plan(abi_plan_t *p, const abi_sub_t *s, uint32_t when)
{
    uint32_t len = (uint32_t)strlen(s->name);
    int64_t name = s->name_at >= 0 ? s->name_at : abi_blob(p, s->name, len);
    int64_t terms = s->terms_at >= 0 ? s->terms_at : abi_blob(p, s->terms,
        s->term_count * (uint32_t)sizeof(bridge_term_t));
    int64_t changes = s->changes_at >= 0 ? s->changes_at : s->change_count
        ? abi_blob(p, s->changes, s->change_count * 4) : 0;
    abi_step_t system = { { ABI_ADD_SYSTEM, when,
        sizeof(bridge_system_statement_t), name, len, s->phase_at >= 0
        ? s->phase_at : abi_blob(p, "update", 6), 6, terms, s->term_count,
        changes, s->change_count, 0, 0, BRIDGE_IDLE_RUN, BRIDGE_RUN_SHARED },
        15 };
    abi_step_t observer = { { ABI_OBSERVE, when,
        sizeof(bridge_observer_statement_t), name, len, s->events, terms,
        s->term_count, changes, s->change_count, 0, 0 }, 12 };

    abi_step(p, s->observes ? &observer : &system);
    p->systems++;
}

/*
** The base of each plan: an own type, the tag plan:Flag and the system act,
** which may attach both, and runs the steps stated for a run.
*/
void abi_base(abi_plan_t *p, rules_rng_t *r)
{
    char name[16];
    abi_decl_t pos;
    abi_decl_t flag = abi_tag("plan:Flag");
    abi_sub_t act = abi_sub("act", 0, 0);

    snprintf(name, sizeof(name), "plan:P%u", rules_below(r, 4));
    pos = abi_pos(name);
    (void)abi_declare_plan(p, &pos, 0);
    (void)abi_declare_plan(p, &flag, 0);
    act.term_count = 0;
    act.changes[0] = 0;
    act.changes[1] = 1;
    act.change_count = 2;
    abi_subscribe_plan(p, &act, 0);
}

/*
** Adds a spawn after the last step, at the time of that step. The module says
** the id that it gets: after a refused call it makes no other one.
*/
void abi_go_on(abi_plan_t *p)
{
    const abi_step_t *last = &p->steps[p->step_count - 1];
    const int64_t when = last->words[1];

    if (p->spawns == BRIDGE_NONE && last->words[0] != ABI_SPAWN)
        p->spawns = 1;
    abi_step(p, &(abi_step_t){ { ABI_SPAWN, when, 1, 1 }, 4 });
}
