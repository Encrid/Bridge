/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "handover.h"

static uint32_t num;
static uint32_t pack;
static uint32_t doomed;
static uint32_t given;
static uint32_t grown;
static uint32_t sent;
static uint32_t word;

static uint32_t read_setting(enum handover_setting at)
{
    return (acc_get_own_32(BRIDGE_HEADER(settings)
        + at * (uint32_t)sizeof(bridge_given_t)
        + (uint32_t)offsetof(bridge_given_t, v)));
}

static void declare(void)
{
    num = BRIDGE_COMPONENT("handover:Num", num_t, BRIDGE_DELETE,
        BRIDGE_TABLE);
    if (read_setting(HANDOVER_FAILS) == HANDOVER_ROWS)
        pack = BRIDGE_COMPONENT("handover:Pack", wide_t, BRIDGE_DELETE,
            BRIDGE_TABLE);
    else
        pack = BRIDGE_COMPONENT("handover:Pack", pack_t, BRIDGE_DELETE,
            BRIDGE_TABLE);
    if (read_setting(HANDOVER_FAILS) == HANDOVER_ORDER)
        handover_clash(pack);
    doomed = read_setting(HANDOVER_DOOMED);
    given = read_setting(HANDOVER_GIVEN);
    grown = read_setting(HANDOVER_GROWN);
    sent = read_setting(HANDOVER_SENT);
    word = BRIDGE_COMPONENT("handover:Word", word_t, BRIDGE_DELETE,
        BRIDGE_MESSAGE);
    handover_wait(num, read_setting(HANDOVER_HEARD));
}

/* Entity i has the value i + 1, and i % 4 items: more than 2 need a block. */
BRIDGE_EXPORT(init) int init(void)
{
    const uint32_t count = read_setting(HANDOVER_COUNT);
    uint64_t id;

    declare();
    for (uint32_t i = 0; i < count; i++) {
        id = bridge_spawn();
        BRIDGE_ATTACH(id, num, ((num_t){ i + 1 }));
        handover_give(id, pack, i % 4);
        handover_say("made", id, i + 1);
    }
#ifdef HANDOVER_SECOND
    id = bridge_spawn();
    bridge_attach(id, BRIDGE_DECLARE_TAG("handover:Mark", BRIDGE_DELETE,
        BRIDGE_SPARSE_SET), BRIDGE_ZEROED);
    handover_say("mark", id, 0);
#endif
    return (0);
}

/*
** Clones the entities, whose first index is a setting. Then 2 bits of undone
** for each copy tell if it loses its items, or is destroyed. A part of the
** copies is cloned again: these copies are void.
*/
BRIDGE_EXPORT(reload) int reload(void)
{
    const uint32_t count = read_setting(HANDOVER_COUNT);
    const uint32_t undone = read_setting(HANDOVER_UNDONE);
    const uint32_t fails = read_setting(HANDOVER_FAILS);
    const uint32_t first = read_setting(HANDOVER_FIRST);
    uint32_t out;

    if (fails == HANDOVER_EARLY)
        return (5);
    declare();
    out = handover_clone(1ull << 32 | first, count, "copy");
    if (read_setting(HANDOVER_AGAIN))
        (void)handover_clone(acc_get_own_64(out),
            read_setting(HANDOVER_AGAIN), "void");
    for (uint32_t i = 0; i < count; i++) {
        if ((undone >> 2 * i & 3) == 1) {
            bridge_detach(acc_get_own_64(out + 8 * i), pack);
            handover_say("less", acc_get_own_64(out + 8 * i), 0);
        }
        if ((undone >> 2 * i & 3) != 2)
            continue;
        bridge_destroy(acc_get_own_64(out + 8 * i));
        handover_say("gone", acc_get_own_64(out + 8 * i), 0);
    }
    return (fails == HANDOVER_LATE ? 6 : 0);
}

/*
** Spawns the entities of grown. The bits of given and doomed count back from
** the last of them, so they also reach the ids that a new instance took.
*/
BRIDGE_EXPORT(shutdown) int shutdown(void)
{
    uint64_t id = 0;

    for (uint32_t i = 0; i < sent; i++)
        HANDOVER_SEND(word, i + 1, 0);
    for (uint32_t i = 0; i < grown; i++) {
        id = bridge_spawn();
        BRIDGE_ATTACH(id, num, ((num_t){ 100 + i }));
        handover_say("made", id, 100 + i);
    }
    for (uint32_t i = 0; i < 32 && i < (uint32_t)id; i++) {
        if (given >> i & 1)
            handover_give(id - i, pack, 5);
        if (!(doomed >> i & 1))
            continue;
        bridge_destroy(id - i);
        handover_say("kill", id - i, 0);
    }
    return (0);
}
