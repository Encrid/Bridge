/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "rules_word.h"

static const float VALUE[2] = { 1.5F, -2.0F };

/* A module with 1 new entity, in the first run of act. */
static void spawn(word_plan_t *q, rules_rng_t *r, uint32_t types)
{
    word_base(q, r, types);
    q->p.spawns = 4;
    word_add(q, 1, (int64_t[2]){ ABI_SPAWN, 1 }, 2);
}

static int64_t add_value(word_plan_t *q, const void *at, uint32_t len)
{
    q->blob = q->p.blob_count;
    return (abi_blob(&q->p, at, len));
}

/* The changes have room for this 1. */
void word_make_attach(word_plan_t *q, rules_rng_t *r)
{
    spawn(q, r, 1u << WORD_NOTE | 1u << WORD_ONE | 1u << WORD_MUTE);
    q->p.changes = BRIDGE_CHANGE_BYTES(sizeof(VALUE));
    word_add(q, 1, (int64_t[4]){ ABI_ATTACH, ABI_LAST_ID, q->slot[WORD_POS],
        add_value(q, VALUE, sizeof(VALUE)) }, 4);
}

/* A value with 2 items in the row. */
void word_make_items(word_plan_t *q, rules_rng_t *r)
{
    const uint32_t value[4] = { 0, 2, 7, 0 };

    spawn(q, r, 1u << WORD_LIST);
    word_add(q, 1, (int64_t[4]){ ABI_ATTACH, ABI_LAST_ID, q->slot[WORD_LIST],
        add_value(q, value, sizeof(value)) }, 4);
}

void word_make_detach(word_plan_t *q, rules_rng_t *r)
{
    spawn(q, r, 1u << WORD_NOTE | 1u << WORD_ONE | 1u << WORD_MUTE);
    word_add(q, 1, (int64_t[3]){ ABI_DETACH, ABI_LAST_ID, q->slot[WORD_POS]
        }, 3);
}

void word_make_destroy(word_plan_t *q, rules_rng_t *r)
{
    spawn(q, r, 0);
    word_add(q, 1, (int64_t[2]){ ABI_DESTROY, ABI_LAST_ID }, 2);
}

void word_make_send(word_plan_t *q, rules_rng_t *r)
{
    word_base(q, r, 1u << WORD_NOTE | 1u << WORD_MUTE);
    word_add(q, 1, (int64_t[3]){ ABI_SEND, q->slot[WORD_NOTE], add_value(q,
        VALUE, sizeof(VALUE)) }, 3);
}

/* A message that is a tag has no value. */
void word_make_tick(word_plan_t *q, rules_rng_t *r)
{
    word_base(q, r, 1u << WORD_TICK);
    word_add(q, 1, (int64_t[3]){ ABI_SEND, q->slot[WORD_TICK],
        (int64_t)BRIDGE_ZEROED }, 3);
}
