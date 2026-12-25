/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "rules_model.h"

/* Bits of the layouts of tests/modules/played.h that a storage can have. */
static const uint32_t FITS[7] = { 0, 0xff, 0xff, 0xff, 0xff, 0xf7, 0x87 };

/* Draws a type that a declare takes: a layout, a storage and its policies. */
void model_draw_types(model_t *m, rules_rng_t *r)
{
    model_type_t *k;
    uint32_t layout;

    m->type_count = 3 + rules_below(r, MODEL_TYPES - 2);
    for (uint32_t i = 0; i < m->type_count; i++) {
        k = &m->types[i];
        k->storage = i < 2 ? BRIDGE_TABLE : i < 3 ? BRIDGE_TOGGLE
            : (enum bridge_storage)(1 + rules_below(r, 6));
        do
            layout = rules_below(r, PLAYED_LAYOUTS);
        while (!(FITS[k->storage] >> layout & 1));
        k->l = &PLAYED[layout];
        k->keep = k->storage < BRIDGE_SINGLETON && !rules_below(r, 5);
        k->skip = !rules_below(r, 5);
        plan_add(&m->plan, "t %u %u %u %u pa:T%u %s", (k->l->size
            ? BRIDGE_STRUCT : BRIDGE_TAG) + 8u * k->keep + 16u * k->skip
            + 128u * layout, (uint32_t)k->storage, k->l->size, k->l->align, i,
            k->l->desc);
    }
}

/* An observer of 1 or 2 terms, or the reader of a type of message. */
void model_draw_watchers(model_t *m, rules_rng_t *r)
{
    model_watcher_t *k;

    m->watcher_count = 1 + rules_below(r, MODEL_WATCHERS);
    for (uint32_t i = 0; i < m->watcher_count; i++) {
        k = &m->watchers[i];
        k->type[0] = rules_below(r, m->type_count);
        k->type[1] = (k->type[0] + 1) % m->type_count;
        k->oper[0] = BRIDGE_AND;
        k->oper[1] = rules_below(r, 2) || m->types[k->type[1]].storage
            == BRIDGE_SINGLETON ? BRIDGE_AND : BRIDGE_NOT;
        k->events = (enum bridge_event)(1 + rules_below(r, 7));
        k->terms = 1 + (rules_below(r, 2) && m->types[k->type[1]].storage
            != BRIDGE_MESSAGE);
        if (m->types[k->type[0]].storage == BRIDGE_MESSAGE) {
            k->events = BRIDGE_ON_MESSAGE;
            k->terms = 1;
        }
        if (k->events == BRIDGE_ON_MESSAGE)
            plan_add(&m->plan, "o 8 %u.1.1 - - %u", k->type[0], k->type[0]);
        else if (k->terms == 1)
            plan_add(&m->plan, "o %u %u.1.1 - - -", (uint32_t)k->events,
                k->type[0]);
        else
            plan_add(&m->plan, "o %u %u.1.1,%u.1.%u - - -",
                (uint32_t)k->events, k->type[0], k->type[1],
                (uint32_t)k->oper[1]);
    }
}
