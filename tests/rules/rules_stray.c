/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "rules_plan.h"
#include "rules_spoiled.h"

constexpr uint32_t ENTITIES = 4096;
constexpr uint32_t STRAYS = 7;
constexpr uint32_t FRAMES = 1 + 7 * STRAYS;
constexpr uint64_t FIRST = 1ull << 32;

static const char ME[] = "shown:shown@0.1.0";
static const char STRAY_ID[] = "strays:strays@0.1.0";

/* The calls that take an id. A case holds them against the headers. */
static const char TRIED[] = "stray: tried destroy attach detach resize clone "
    "holders bridge_write bridge_read_value bridge_read_list "
    "bridge_spawn_at\n";

static void set(host_t *h)
{
    h->cfg.budget.entities = ENTITIES;
    h->cfg.budget.sparse_sets = 4;
    h->cfg.budget.direct_indexed = 4;
    h->cfg.budget.references = 1024;
}

static bool load(rules_world_t *s, uint64_t seed, int64_t twin)
{
    bridge_setting_t given[2] = { { .key = "twin", .kind = BRIDGE_INT,
        .v = { .i = twin } }, { .key = "seed", .kind = BRIDGE_INT,
        .v = { .i = (int64_t)(seed % 1000) } } };
    bridge_artifact_t a;

    host_state_guarded(&a, STRAY_ID, "strays");
    a.cfg.spawns = 8;
    a.cfg.changes = 1 << 12;
    a.cfg.settings = given;
    a.cfg.setting_count = 2;
    if (bridge_load(s->h.w, &a))
        return (false);
    rules_find_types(s);
    return (true);
}

/*
** Gives the section of the tables, the rows, the cells, the references or the
** lists that differs, or 0. The other sections hold counts of failures and ticks.
*/
static uint32_t find_other(rules_bytes_t was, rules_bytes_t now, uint32_t first)
{
    uint64_t at[2];
    uint64_t len[2];

    for (uint32_t id = first; id < 8; id++) {
        len[0] = rules_section(was, id, &at[0]);
        len[1] = rules_section(now, id, &at[1]);
        if (!at[0] || !at[1] || len[0] != len[1]
            || memcmp(was.at + at[0], now.at + at[1], (size_t)len[0] + 16))
            return (id + 1);
    }
    return (0);
}

/* Gives the calls of the host 1 id. Gives the name of a wrong one or null. */
static const char *try_host(rules_world_t *s, uint64_t id)
{
    static const uint32_t value[4] = {};
    const uint32_t bag = plan_find_type(s->h.w, "strays:Bag");
    const bridge_edit_t e[4] = { { BRIDGE_EDIT_ATTACH, s->types[RULES_POS],
        id, value }, { BRIDGE_EDIT_DETACH, s->types[RULES_POS], id, nullptr },
        { BRIDGE_EDIT_TOGGLE, s->types[RULES_LIT], id, value },
        { BRIDGE_EDIT_DESTROY, 0, id, nullptr } };
    const void *items = nullptr;
    uint32_t room = 0;

    for (uint32_t i = 0; i < 4; i++)
        if (!bridge_write(s->h.w, ME, &e[i], 1))
            return ("bridge_write");
    if (bridge_read_value(s->h.w, id, s->types[RULES_POS],
        (bridge_buffer_t){}) != BRIDGE_READ_DEAD)
        return ("bridge_read_value");
    if (bridge_read_list(s->h.w, (bridge_list_ref_t){ id, bag, 0 }, &items,
        &room) >= 0)
        return ("bridge_read_list");
    return (bridge_spawn_at(s->h.w, &id, 1) ? nullptr : "bridge_spawn_at");
}

/*
** Gives each id to the calls of the host. The good write before them ends the
** blocks of the heap that wait for a barrier.
*/
static bool host_keeps(rules_world_t *s, rules_try_t *t)
{
    const uint64_t live = s->ids[0];
    const uint64_t ids[STRAYS] = { live + FIRST, live + 7 * FIRST,
        FIRST | (ENTITIES - 1), FIRST | ENTITIES, FIRST | (ENTITIES + 1),
        UINT64_MAX, FIRST | 0x7fff'ffffu };
    const bridge_edit_t e = { BRIDGE_EDIT_DETACH, s->types[RULES_MARK], live,
        nullptr };
    rules_bytes_t b[2] = {};
    const char *wrong = nullptr;
    uint32_t i = 0;

    (void)bridge_write(s->h.w, ME, &e, 1);
    b[0] = rules_take(s->h.w, -1);
    while (!wrong && i < STRAYS)
        wrong = try_host(s, ids[i++]);
    b[1] = rules_take(s->h.w, -1);
    if (wrong)
        snprintf(t->why, sizeof(t->why), "%s took the id %llx: %.300s",
            wrong, (unsigned long long)ids[i - 1], rules_last_say());
    else if (find_other(b[0], b[1], 2))
        snprintf(t->why, sizeof(t->why), "the calls of the host changed the "
            "section %u of the world", find_other(b[0], b[1], 2));
    free(b[0].at);
    free(b[1].at);
    return (!t->why[0]);
}

/* Runs the module, and keeps the image after each frame. */
static bool run(rules_try_t *t, int64_t twin, rules_bytes_t *b)
{
    rules_world_t s;
    bool ok = !rules_open_with(&s, t->seed, RULES_SMALL, set)
        && load(&s, t->seed, twin);

    if (!ok)
        snprintf(t->why, sizeof(t->why), "no world: %.300s",
            rules_last_say());
    for (uint32_t i = 0; ok && i < FRAMES; i++) {
        rules_frame(&s);
        b[i] = rules_take(s.h.w, -1);
    }
    ok = ok && host_keeps(&s, t);
    if (s.h.w)
        rules_close(&s, t);
    return (ok);
}

/*
** An id of a module or a host can name no live entity: a dead one, another
** generation, or an index past the world. Each call that takes an id then
** does what docs/extern/bridge_abi.h.md says of a dead id. So the world is
** the same as its twin, whose module does that in place of the call.
*/
bool rules_stray(rules_try_t *t)
{
    static rules_bytes_t b[2][FRAMES];
    const bool live = t->flag && !strcmp(t->flag, "live");
    bool ok;

    memset(b, 0, sizeof(b));
    ok = run(t, live ? 2 : 0, b[0]) && run(t, 1, b[1]);
    for (uint32_t i = 0; ok && i < FRAMES; i++) {
        ok = !find_other(b[0][i], b[1][i], 3);
        if (!ok)
            snprintf(t->why, sizeof(t->why), "the call %u of the module "
                "with the stray id %u did not act as for a dead id", i % 7,
                i / 7);
    }
    for (uint32_t i = 0; i < 2 * FRAMES; i++)
        free(b[i / FRAMES][i % FRAMES].at);
    if (t->seed == t->first)
        fputs(TRIED, stdout);
    return (ok);
}
