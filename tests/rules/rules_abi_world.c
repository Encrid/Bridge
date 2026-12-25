/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "rules_abi.h"

/* Keeps each line of a trial, and where each allocation said it is. */
static void hear(void *ud, const bridge_record_t *r)
{
    abi_world_t *x = ud;
    size_t room = sizeof(x->heard) - x->heard_len;
    int n = snprintf(x->heard + x->heard_len, room, "%.*s\n", (int)r->len,
        r->text);

    if (n > 0 && (size_t)n < room)
        x->heard_len += (uint32_t)n;
    x->warned += r->level <= BRIDGE_WARN;
    if (r->len == 5 && !memcmp(r->text, "alloc", 5) && x->allocs < 8)
        x->at[x->allocs++] = r->arg[0] | (uint64_t)r->arg[1] << 32;
}

/*
** The anchor declares the types plan:Shared0 to 2, plan:Kinds and
** other:Thing, so that a plan can declare them again.
*/
static int load_anchor(abi_world_t *x)
{
    static abi_plan_t p;
    char name[3][16];
    abi_decl_t d;

    p = (abi_plan_t){ .persistent = BRIDGE_NONE, .spawns = BRIDGE_NONE,
        .writes = true };
    for (uint32_t i = 0; i < 3; i++) {
        snprintf(name[i], sizeof(name[i]), "plan:Shared%u", i);
        d = abi_pos(name[i]);
        (void)abi_declare_plan(&p, &d, 0);
    }
    (void)abi_thing(&p);
    d = abi_kinds();
    (void)abi_declare_plan(&p, &d, 0);
    return (abi_load(x, &p, "plan:anchor@0.1.0"));
}

/*
** A bare world has no messages, no heap, no references and no stamps, and
** 16 entities.
*/
int abi_open(abi_world_t *x, bool bare)
{
    *x = (abi_world_t){};
    host_init(&x->h, 0, nullptr);
    x->h.cfg.budget.types = 256;
    x->h.cfg.budget.sparse_sets = 2;
    x->h.cfg.budget.direct_indexed = 2;
    x->h.cfg.budget.persistent = 1 << 16;
    x->h.cfg.budget.references = bare ? BRIDGE_NONE : 64;
    x->h.cfg.track_changes = bare ? BRIDGE_FALSE : BRIDGE_TRUE;
    if (bare) {
        x->h.cfg.budget.heap = BRIDGE_NONE;
        x->h.cfg.budget.messages = BRIDGE_NONE;
        x->h.cfg.budget.entities = 16;
    }
    x->h.w = bridge_create(&x->h.cfg, hear, x);
    if (!x->h.w || load_anchor(x))
        return (1);
    abi_forget(x);
    return (0);
}

void abi_close(abi_world_t *x)
{
    if (x->h.w)
        (void)bridge_destroy(x->h.w);
    x->h.w = nullptr;
}

void abi_forget(abi_world_t *x)
{
    x->heard_len = 0;
    x->heard[0] = '\0';
    x->warned = 0;
    x->allocs = 0;
}
