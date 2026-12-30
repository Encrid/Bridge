/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "rules_word.h"

/* A room of the scratch arena that no blob reaches. */
constexpr uint32_t ROOM = ABI_SCRATCH_AT + ABI_SCRATCH - 1024;
constexpr uint32_t ROOM_LEN = 1016;

static void spawn(word_plan_t *q, rules_rng_t *r, uint32_t types)
{
    word_base(q, r, types);
    q->p.spawns = 2;
    word_add(q, 1, (int64_t[2]){ ABI_SPAWN, 1 }, 2);
}

/* 1 entity of 1 source: the 2 spawns of the module are used up by it. */
void word_make_clone(word_plan_t *q, rules_rng_t *r)
{
    spawn(q, r, 0);
    word_add(q, 1, (int64_t[5]){ ABI_CLONE, sizeof(bridge_clone_t), 1,
        ABI_LAST_AT, ROOM }, 5);
}

/* 8 copies of an entity, by a module that made 12 in the run before. */
void word_make_copies(word_plan_t *q, rules_rng_t *r)
{
    static const uint64_t ids[8] = { 1, 1, 1, 1, 1, 1, 1, 1 };

    word_base(q, r, 0);
    q->p.spawns = 12;
    q->p.changes = 1024;
    word_add(q, 1, (int64_t[2]){ ABI_SPAWN, 12 }, 2);
    word_add(q, 2, (int64_t[5]){ ABI_CLONE, sizeof(bridge_clone_t), 8,
        abi_blob(&q->p, ids, sizeof(ids)), ROOM }, 5);
}

/* 12 entities in 1 run and more in the next one, past 16 in all. */
void word_make_spawns(word_plan_t *q, rules_rng_t *r)
{
    word_base(q, r, 0);
    q->p.spawns = 12;
    word_add(q, 1, (int64_t[2]){ ABI_SPAWN, 12 }, 2);
    word_add(q, 2, (int64_t[2]){ ABI_SPAWN, 5 + rules_below(r, 8) }, 2);
}

/* 1 copy of an entity that the module did not make. */
void word_make_copy(word_plan_t *q, rules_rng_t *r)
{
    const uint64_t id = 1;

    word_base(q, r, 0);
    q->p.spawns = 4;
    word_add(q, 1, (int64_t[5]){ ABI_CLONE, sizeof(bridge_clone_t), 1,
        abi_blob(&q->p, &id, sizeof(id)), ROOM }, 5);
}

/* 2048 items of 2 bytes have the room of the whole heap. */
void word_make_resize(word_plan_t *q, rules_rng_t *r)
{
    spawn(q, r, 1u << WORD_LIST | 1u << WORD_MUTE | 1u << WORD_NOTE);
    word_add(q, 1, (int64_t[4]){ ABI_ATTACH, ABI_LAST_ID, q->slot[WORD_LIST],
        (int64_t)BRIDGE_ZEROED }, 4);
    word_add(q, 1, (int64_t[7]){ ABI_RESIZE, sizeof(bridge_resize_t),
        q->slot[WORD_LIST], ABI_LAST_ID, ABI_LAST_HIGH, 0,
        rules_below(r, 2) ? 2048 : 1 + rules_below(r, 64) }, 7);
}

/* The holders by a type with a reference, or by one that has none. */
static void hold(word_plan_t *q, rules_rng_t *r, enum word_type type)
{
    spawn(q, r, 1u << type);
    word_add(q, 1, (int64_t[7]){ ABI_HOLDERS, sizeof(bridge_holders_t),
        q->slot[type], ABI_LAST_ID, ABI_LAST_HIGH, ROOM, ROOM_LEN }, 7);
}

void word_make_holders(word_plan_t *q, rules_rng_t *r)
{
    hold(q, r, WORD_REF);
}

void word_make_unheld(word_plan_t *q, rules_rng_t *r)
{
    hold(q, r, WORD_POS);
}

void word_make_queued(word_plan_t *q, rules_rng_t *r)
{
    word_base(q, r, 0);
    word_add(q, 1, (int64_t[3]){ ABI_QUEUED, ROOM, ROOM_LEN }, 3);
}

static void look_up(word_plan_t *q, rules_rng_t *r, enum abi_entry entry)
{
    static const char *const NAMES[3] = { "plan:Pos", "plan:Flag",
        "plan:Nope" };
    const char *name = NAMES[rules_below(r, 3)];
    const uint32_t len = (uint32_t)strlen(name);

    word_base(q, r, 0);
    word_add(q, 1, (int64_t[7]){ entry, sizeof(bridge_lookup_t),
        abi_blob(&q->p, name, len), len, 0, ROOM, ROOM_LEN }, 7);
}

void word_make_describe(word_plan_t *q, rules_rng_t *r)
{
    look_up(q, r, ABI_DESCRIBE);
}

void word_make_find(word_plan_t *q, rules_rng_t *r)
{
    look_up(q, r, ABI_FIND);
}
