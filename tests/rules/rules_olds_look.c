/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "../modules/played.h"
#include "rules_olds.h"

/* Where a value has the bytes of a list, which tell where its items lie. */
static const struct {
    uint32_t layout;
    uint32_t from;
    uint32_t to;
    uint32_t field;
} HEADS[OLDS_KINDS] = { { 2, 0, 0, 0 }, { 4, 0, 16, 0 }, { 6, 8, 16, 8 },
    { 1, 0, 0, 0 } };

static uint64_t mix(uint64_t sum, const void *at, size_t len)
{
    const uint8_t *p = at;

    for (size_t i = 0; i < len; i++)
        sum = (sum ^ p[i]) * 0x100000001b3ull;
    return (sum);
}

static olds_value_t read_value(const olds_t *x, enum olds_kind kind,
    uint64_t id, uint32_t type)
{
    uint8_t got[2 * PLAYED_SIZE] = {};
    const void *at = nullptr;
    olds_value_t v = { .is = bridge_read_value(x->w.h.w, id, type,
        (bridge_buffer_t){ got, sizeof(got) }), .sum = 1 };
    int count;

    if (v.is <= 0)
        return (v);
    memset(got + HEADS[kind].from, 0, HEADS[kind].to - HEADS[kind].from);
    v.sum = mix(v.sum, got, sizeof(got));
    if (!HEADS[kind].to)
        return (v);
    count = bridge_read_list(x->w.h.w, (bridge_list_ref_t){ id, type,
        HEADS[kind].field }, &at, nullptr);
    v.items = mix(1, &count, sizeof(count));
    if (count > 0)
        v.items = mix(v.items, at, (size_t)count
            * PLAYED[HEADS[kind].layout].item);
    return (v);
}

/* A message lasts until the next call, so rules_kept_olds.c reads those. */
void olds_look(const olds_t *x, const olds_type_t *t, const uint64_t *id,
    uint32_t count, olds_seen_t *out)
{
    alignas(8) uint8_t room[1024];
    const bridge_description_t *d = (const void *)room;
    bridge_budget_t used = {};

    *out = (olds_seen_t){};
    (void)bridge_usage(x->w.h.w, &used, nullptr);
    out->entities = (int64_t)used.entities;
    for (uint32_t k = 0; k <= x->types; k++) {
        const bool go = k == x->types;
        const uint32_t type = plan_find_type(x->w.h.w, go ? OLDS_GO
            : OLDS_NAMES[k]);

        if (type == UINT32_MAX || bridge_describe(x->w.h.w, nullptr, type,
            (bridge_buffer_t){ room, sizeof(room) }) < 1)
            continue;
        if (!go) {
            out->storage[k] = d->declaration.storage;
            out->size[k] = d->declaration.size;
        }
        if (d->declaration.storage == BRIDGE_SINGLETON)
            out->v[0][k] = read_value(x, t[k].kind, 0, type);
        else if (d->declaration.storage != BRIDGE_MESSAGE)
            for (uint32_t e = 0; e < count; e++)
                out->v[e][go ? OLDS_TYPES : k] = read_value(x, go ? OLDS_VALUE
                    : t[k].kind, id[e], type);
    }
}

bool olds_compare(const olds_seen_t *a, const olds_seen_t *b,
    rules_try_t *why)
{
    for (uint32_t k = 0; k < OLDS_TYPES; k++)
        if (a->storage[k] != b->storage[k] || a->size[k] != b->size[k])
            return (kept_fail(why, "%s has the storage %u and not %u, and %u "
                "bytes and not %u", OLDS_NAMES[k], b->storage[k],
                a->storage[k], b->size[k], a->size[k]));
    for (uint32_t e = 0; e < OLDS_MOST; e++)
        for (uint32_t k = 0; k <= OLDS_TYPES; k++) {
            const olds_value_t *v = &a->v[e][k];
            const olds_value_t *o = &b->v[e][k];

            if (v->is != o->is || v->sum != o->sum || v->items != o->items)
                return (kept_fail(why, "entity %u: a read of %s gives %d and "
                    "not %d%s%s", e, k < OLDS_TYPES ? OLDS_NAMES[k] : OLDS_GO,
                    o->is, v->is, v->sum != o->sum ? ", another value" : "",
                    v->items != o->items ? ", other items" : ""));
        }
    return (a->entities == b->entities || kept_fail(why, "it has %lld "
        "entities, and not %lld", (long long)b->entities,
        (long long)a->entities));
}

/* Adds what each type becomes, and the changes, to a failure. */
void olds_tell(const olds_t *x, rules_try_t *t)
{
    static const char *const PHASES[OLDS_PHASES] = { "ends", "next" };

    for (uint32_t k = 0; k < x->types; k++)
        printf("olds: seed %llu: %s kind %u, storage %u to %u%s%s%s%s%s%s%s%s\n",
            (unsigned long long)t->seed, OLDS_NAMES[k], x->was[k].kind,
            x->was[k].storage, x->to[k].storage, x->to[k].owner == OLDS_NONE
            ? ", ends" : "", x->was[k].deletes ? ", deletes" : "",
            x->to[k].more ? ", more" : "", x->to[k].less ? ", less" : "",
            x->to[k].accepts[0] ? ", accepts off" : "", x->to[k].accepts[1]
            ? ", accepts b" : "", x->to[k].knows[0] ? ", known by 0" : "",
            x->to[k].knows[1] ? ", known by 1" : "");
    for (uint32_t phase = 0; phase < OLDS_PHASES; phase++)
        for (uint32_t i = 0; i < x->modules; i++)
            for (uint32_t c = 0; c < x->call_count[phase][i]; c++) {
                const olds_call_t *call = &x->calls[phase][i][c];

                printf("olds: %s %u: op %u turn %u type %d seed %u\n",
                    PHASES[phase], i, call->op, call->turn, (int)call->type,
                    call->seed);
            }
    printf("olds: world %u\n", x->way);
}
