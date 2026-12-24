/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "copier.h"

static const uint64_t FAR = UINT64_MAX;
uint64_t copier_ids[NAMES];
uint32_t copier_frame;

uint32_t copier_clone(const uint64_t *from, uint32_t count, uint64_t *out)
{
    uint32_t ids = bridge_put(from, 8 * (count ? count : 1));
    uint32_t room = bridge_take_scratch(8 * (count ? count : 1));
    uint32_t got;

#if BAD == 2
    ids += 4;
#elif BAD == 3
    ids = 1u << 30;
#elif BAD == 4
    room = 1u << 30;
#endif
#if BAD == 7
    got = bridge_clone(bridge_put(&(bridge_clone_t){ 12, count, ids, room },
        sizeof(bridge_clone_t)));
#else
    got = bridge_clone(BRIDGE_STATE(bridge_clone_t, count, ids, room));
#endif
    for (uint32_t i = 0; i < got; i++)
        out[i] = acc_get_own_64(room + 8 * i);
    return (got);
}

static void attach(enum copier_name at, enum copier_type type, int32_t hp)
{
    body_t v = { hp };

    if (type == PREFAB)
        bridge_attach(copier_ids[at], copier_slot[type], BRIDGE_ZEROED);
    else
        BRIDGE_ATTACH(copier_ids[at], copier_slot[type], v);
}

static void make_all(void)
{
    wheel_t w;

    for (uint32_t i = 0; i < C; i++)
        copier_ids[i] = bridge_spawn();
    attach(T, BODY, 5);
    attach(T, PREFAB, 0);
    attach(T, GPU, 9);
    attach(T, SPARK, 1);
    attach(T, DUST, 3);
    attach(T, ASH, 6);
    attach(T, FLAG, 4);
    w = (wheel_t){ copier_ids[T], copier_ids[W2] };
    BRIDGE_ATTACH(copier_ids[W1], copier_slot[WHEEL], w);
    w = (wheel_t){ copier_ids[T], copier_ids[X] };
    BRIDGE_ATTACH(copier_ids[W2], copier_slot[WHEEL], w);
    attach(W1, PREFAB, 0);
    attach(W2, PREFAB, 0);
    attach(X, BODY, 1);
    attach(D, BODY, 2);
    bridge_destroy(copier_ids[D]);
}

static void clone_many(void)
{
    static uint64_t many[33];

    for (uint32_t i = 0; i < 33; i++)
        many[i] = copier_ids[X];
    (void)copier_clone(many, 33, many);
}

static void clone_all(void)
{
    uint64_t from[4] = { copier_ids[T], copier_ids[W1], copier_ids[W2],
        copier_ids[D] };
    uint32_t got;

    if (BAD == 6)
        clone_many();
    got = copier_clone(from, BAD == 1 ? 0 : 4, &copier_ids[C]);

    BRIDGE_LOG(BRIDGE_LOG_INFO, "cloned", got,
        (uint32_t)(copier_ids[C1] == copier_ids[C] + 1));
    copier_ids[S] = bridge_spawn();
    from[0] = BAD == 5 ? 0 : copier_ids[S];
    (void)copier_clone(from, 1, &copier_ids[CS]);
    (void)copier_clone(&copier_ids[C], 1, &copier_ids[CC]);
    (void)copier_clone(&copier_ids[X], 1, &copier_ids[CX]);
    bridge_destroy(copier_ids[CX]);
    (void)copier_clone(&FAR, 1, &copier_ids[CF]);
    attach(C1, BODY, 7);
    for (uint32_t i = C; i <= C2; i++)
        bridge_detach(copier_ids[i], copier_slot[PREFAB]);
    attach(C, BODY, 50);
    bridge_destroy(copier_ids[T]);
    bridge_destroy(copier_ids[W1]);
}

BRIDGE_EXPORT(make) int make(void)
{
    copier_frame++;
#if BAD == 9 || BAD == 12
    static uint64_t gone[64];

    for (uint32_t i = 0; i < 64; i++)
        gone[i] = (1ull << 32) | 1;
    (void)copier_clone(gone, BAD == 12 ? 64 : 1, gone);
#endif
    if (copier_frame == 1)
        make_all();
    if (copier_frame == 2)
        clone_all();
    if (copier_frame == 3 && copier_ids[C])
        bridge_destroy(copier_ids[C]);
    return (0);
}

BRIDGE_EXPORT(flip) int flip(void)
{
    uint32_t span;
    uint32_t table;

    for (uint32_t s = 0; copier_frame == 2
        && s < bridge_get_span_count(copier_query[0]); s++) {
        span = bridge_get_span(copier_query[0], s);
        table = bridge_get_span_table(span);
        for (uint32_t r = 0; r < bridge_get_rows(span); r++)
            acc_set_toggle(copier_slot[SPARK], table, r, 0);
    }
    return (0);
}
