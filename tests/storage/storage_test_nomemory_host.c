/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "storage_test.h"

static const bridge_phase_name_t NAMES[2] = { { "update", "one" },
    { "present", "look" } };
static const char *const READ[3] = { "shown:Cell", "shown:Lit",
    "game:Position" };
static const char *const WRITE[1] = { "shown:Pos" };

static int load_both(bridge_world_t *w)
{
    bridge_artifact_t a = storage_test_state(SHOWN_PATH, 8, 4 << 20, 4096);

    a.cfg.identity = "shown:shown@0.1.0";
    a.cfg.persistent = 256;
    a.cfg.phases = NAMES;
    a.cfg.phase_count = 2;
    if (bridge_load(w, &a))
        return (1);
    a.path = FINDER_TWICE_PATH;
    a.cfg.identity = "finder:finder@0.1.0";
    a.cfg.spawns = 4;
    a.cfg.persistent = BRIDGE_NONE;
    a.cfg.read = READ;
    a.cfg.read_count = 3;
    a.cfg.write = WRITE;
    a.cfg.write_count = 1;
    return (bridge_load(w, &a));
}

static uint32_t find_index(bridge_world_t *w, const char *name)
{
    alignas(8) uint8_t room[512];
    const bridge_description_t *d = (const void *)room;
    bridge_buffer_t out = { room, sizeof(room) };
    uint32_t i = 0;

    while (bridge_describe(w, nullptr, i, out) > 0
        && (d->declaration.name_len != strlen(name)
            || memcmp(room + d->declaration.name, name, strlen(name))))
        i++;
    return (i);
}

static void write_one(bridge_world_t *w)
{
    static const int32_t pos[2] = { 3, 4 };
    bridge_edit_t e = { BRIDGE_EDIT_ATTACH, find_index(w, "shown:Pos"), 0,
        pos };

    if (!bridge_spawn(w, "shown:shown@0.1.0", &e.id, 1))
        (void)bridge_write(w, "shown:shown@0.1.0", &e, 1);
}

static void relay_zone(bridge_world_t *w)
{
    alignas(8) uint8_t zone[512];
    alignas(8) uint8_t pos[512];
    static const int32_t value[3] = { 1, 2, 3 };
    int32_t out[3];
    bridge_buffer_t was[2] = { { zone, sizeof(zone) }, { pos, sizeof(pos) } };
    bridge_relay_t r = { was, 2, 12, value, { out, sizeof(out) }, {} };
    int64_t len = bridge_describe(w, "shown:Zone", 0, was[0]);

    was[0].len = len > 0 ? (uint64_t)len : 0;
    len = bridge_describe(w, "shown:Pos", 0, was[1]);
    was[1].len = len > 0 ? (uint64_t)len : 0;
    (void)bridge_relay(w, &r);
}

enum storage_test_end storage_test_host_live(storage_test_t *t)
{
    t->w = bridge_create(&t->cfg, storage_test_hear_memory, t);
    if (!t->w || load_both(t->w))
        return (STORAGE_TEST_DONE);
    (void)bridge_run_phase(t->w, "look");
    (void)bridge_run_phase(t->w, "look");
    write_one(t->w);
    relay_zone(t->w);
    return (STORAGE_TEST_DONE);
}
