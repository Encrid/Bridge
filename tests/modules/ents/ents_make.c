/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "ents.h"

#if defined(ENTS_ONCE)
constexpr uint32_t TWICE = 1;
#else
constexpr uint32_t TWICE = 3;
#endif

uint64_t ents_ids[NAMES];
uint32_t ents_frame;

static uint32_t copy(const uint64_t *from, uint32_t count, uint64_t *out)
{
    uint32_t ids = bridge_put(from, 8 * count);
    uint32_t room = bridge_take_scratch(8 * count);
    uint32_t got = bridge_clone(BRIDGE_STATE(bridge_clone_t, count, ids,
        room));

    for (uint32_t i = 0; i < got; i++)
        out[i] = acc_get_own_64(room + 8 * i);
    return (got);
}

static void make_all(void)
{
    hp_t v = { 5 };
    link_t l;
    peer_t p;

    for (uint32_t i = 0; i < C0; i++)
        ents_ids[i] = bridge_spawn();
    l = (link_t){ ents_ids[A] };
    p = (peer_t){ ents_ids[T] };
    BRIDGE_ATTACH(ents_ids[H], ents_slot[LINK], l);
    BRIDGE_ATTACH(ents_ids[T], ents_slot[BODY], v);
    BRIDGE_ATTACH(ents_ids[T], ents_slot[PEER], p);
    BRIDGE_ATTACH(ents_ids[K], ents_slot[BODY], v);
    BRIDGE_ATTACH(ents_ids[K], ents_slot[GPU], v);
#if defined(ENTS_TABLE_ONE)
    BRIDGE_ATTACH(ents_ids[T], ents_slot[ONE], v);
#else
    BRIDGE_ATTACH(0, ents_slot[ONE], v);
#endif
    bridge_destroy(ents_ids[X]);
}

static void change(void)
{
    [[maybe_unused]] link_t l = { ents_ids[H] };

#if !defined(ENTS_KEEP_A)
    bridge_destroy(ents_ids[A]);
#endif
#if defined(ENTS_TOUCH)
    BRIDGE_ATTACH(ents_ids[H], ents_slot[LINK], l);
#endif
#if !defined(ENTS_ALIVE)
    bridge_destroy(ents_ids[K]);
#endif
}

static void clone_all(void)
{
    uint64_t from[3] = { ents_ids[T], ents_ids[T], ents_ids[T] };

#if defined(ENTS_DEAD)
    from[0] = ents_ids[X];
    from[1] = ents_ids[X];
    from[2] = ents_ids[X];
#endif
    BRIDGE_LOG(BRIDGE_LOG_INFO, "cloned", copy(from, TWICE, &ents_ids[C0]),
        copy(&ents_ids[K], 1, &ents_ids[CK]));
}

BRIDGE_EXPORT(make) int make(void)
{
    ents_frame++;
    if (ents_frame == 1)
        make_all();
    if (ents_frame == 2)
        change();
    if (ents_frame == 3)
        clone_all();
    return (0);
}
