/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "refuser/refuser_calls.h"
#include "rules_plan.h"
#include "rules_refused.h"

const char REFUSED_ME[] = "shown:shown@0.1.0";

static const char A_ID[] = "a:a@0.1.0";
static const char B_ID[] = "b:b@0.1.0";
static const char T_ID[] = "t:t@0.1.0";
static const char SPLIT_ID[] = "sliced:sliced@0.1.0";
static const char KIND_ID[] = "kind:kind@0.1.0";
static const char HOLDER_ID[] = "holder:holder@0.1.0";
static const char *const GRANT[3] = { "t:Row", "kind:body_t",
    "kind:vec2_t" };
static const bridge_range_t RANGES[4] = { { "few:few", REFUSED_FEW, 6 },
    { nullptr, REFUSED_HOST, 200 }, { "sliced:sliced", 1100, 120 },
    { "sliced:other", 1250, 120 } };

/*
** A wide world has fewer entities, so its ranges lie lower. Those of the slices
** start as far inside of 64 ids as in RANGES. The one of the host ends at 64.
*/
static const bridge_range_t WIDE_RANGES[4] = { { "few:few", 480, 6 },
    { nullptr, 490, REFUSED_END - 490 }, { "sliced:sliced",
    REFUSED_SLICED, 120 }, { "sliced:other", 354, 120 } };

static const char *const PASSES[REFUSED_HELD] = { "refuser", "kinds",
    "finds_row" };

static refused_t *hears;

/* Keeps what the world says, and in 1 trial calls the world from here. */
static void hear(void *ud, const bridge_record_t *r)
{
    refused_t *x = hears;
    uint32_t len = r->len < 400 ? r->len : 400;

    rules_hear(ud, r);
    if (r->level <= BRIDGE_WARN && x->heard_len + len + 2 < REFUSED_HEARD) {
        memcpy(x->heard + x->heard_len, r->text, len);
        x->heard_len += len;
        x->heard[x->heard_len++] = '\n';
        x->heard[x->heard_len] = '\0';
    }
    if (x->in_sink) {
        x->in_sink = false;
        x->sink_refused = refused_from_sink(x);
    }
}

void refused_forget(refused_t *x)
{
    x->heard_len = 0;
    x->heard[0] = '\0';
}

static void set(host_t *h)
{
    h->sink = hear;
    h->cfg.backend_count = 2;
    h->cfg.threads = 4;
    h->cfg.ranges = RANGES;
    h->cfg.range_count = 4;
    h->cfg.budget.entities = REFUSED_ENTITIES;
    h->cfg.budget.tables = REFUSED_TABLES;
    h->cfg.budget.modules = 16;
    h->cfg.budget.persistent = 1 << 16;
    h->cfg.budget.columns = 1 << 22;
    h->cfg.budget.sparse_sets = 16;
    h->cfg.budget.direct_indexed = 16;
    if (hears->kind == REFUSED_BARE) {
        h->cfg.track_changes = BRIDGE_FALSE;
        h->cfg.validate = BRIDGE_TRUE;
    }
    if (hears->kind == REFUSED_WIDE) {
        h->cfg.ranges = WIDE_RANGES;
        h->cfg.budget.references = 4096;
        h->cfg.budget.heap = 1 << 18;
        h->cfg.budget.persistent = 1 << 17;
        h->cfg.observer_passes = 1;
    }
}

/* States a module that can reload, with the call that it makes. */
void refused_state(bridge_artifact_t *a, const char *identity,
    const char *file, const refused_given_t *g)
{
    static bridge_setting_t s[8][5];
    static const char *const KEYS[5] = { "call", "when", "good", "refuse",
        "foreign" };
    static uint32_t next;
    bridge_setting_t *mine = s[next++ % 8];
    const int64_t values[5] = { g->call, g->when, g->good, g->refuse,
        (int64_t)g->foreign };

    for (uint32_t i = 0; i < 5; i++)
        mine[i] = (bridge_setting_t){ .key = KEYS[i], .kind = BRIDGE_INT,
            .v = { .i = values[i] } };
    host_state_guarded(a, identity, file);
    a->cfg.spawns = 8;
    a->cfg.persistent = 4096;
    a->cfg.changes = 1 << 14;
    a->cfg.reloadable = BRIDGE_TRUE;
    a->cfg.hot_reload = BRIDGE_TRUE;
    a->cfg.settings = mine;
    a->cfg.setting_count = 5;
}

bool refused_load_split(refused_t *x)
{
    bridge_artifact_t a;

    host_state_guarded(&a, SPLIT_ID, "sliced-keep");
    a.cfg.split = 3;
    a.cfg.spawns = 24;
    a.cfg.persistent = 4096;
    a.cfg.reloadable = BRIDGE_TRUE;
    a.cfg.hot_reload = BRIDGE_TRUE;
    return (!bridge_load(x->s.h.w, &a));
}

/*
** Loads 2 modules that reload as 1 group, and 1 with 3 slices, which starts
** before the second one of them.
*/
bool refused_load(refused_t *x)
{
    const refused_given_t none = {};
    bridge_artifact_t a;
    bridge_artifact_t b;

    refused_state(&a, A_ID, "refuser-a", &none);
    refused_state(&b, B_ID, "refuser-b", &none);
    return (!bridge_load(x->s.h.w, &a) && refused_load_split(x)
        && !bridge_load(x->s.h.w, &b));
}

/* The first one of them gets a share of 2 ranges. */
static bool grow_share(refused_t *x)
{
    const refused_given_t none = {};
    bridge_artifact_t a;

    refused_state(&a, A_ID, "refuser-a", &none);
    a.cfg.persistent = 8192;
    return (!bridge_reload(x->s.h.w, &a, 1));
}

/* Opens a world of 5 modules: 2 of the rule of the images, and those 3. */
bool refused_open(refused_t *x, uint64_t seed, enum refused_world kind)
{
    bridge_artifact_t a;
    bool ok;

    *x = (refused_t){ .r = { seed ^ 0x5bd1e995ull }, .kind = kind };
    hears = x;
    for (uint32_t i = 0; i < REFUSED_HELD; i++) {
        host_name_module(&a, PASSES[i]);
        x->libraries[i] = host_hold_library(a.bytes);
    }
    ok = !rules_open_with(&x->s, seed, RULES_SMALL, set) && refused_load(x)
        && grow_share(x);
    if (!ok)
        return (false);
    rules_find_types(&x->s);
    ok = refused_fill(x);
    rules_frame(&x->s);
    refused_forget(x);
    return (ok);
}

void refused_close(refused_t *x)
{
    rules_try_t t = {};

    free(x->side.at);
    x->side = (rules_bytes_t){};
    if (x->s.h.w)
        rules_close(&x->s, &t);
    for (uint32_t i = 0; i < REFUSED_HELD; i++) {
        host_drop_library(x->libraries[i]);
        x->libraries[i] = nullptr;
    }
}

/* Keeps what the world said, if the holder did not do its steps so far. */
static void note_unheld(refused_t *x)
{
    if (!x->unheld[0] && x->heard[0] && !x->held)
        memcpy(x->unheld, x->heard, sizeof(x->unheld) - 1);
}

/*
** The holder still holds the types of 2 modules that went. It writes rows of
** them, and takes some back, so tables with rows and empty ones have the
** types when the holder goes.
*/
static void write_held(refused_t *x)
{
    const uint32_t row = plan_find_type(x->s.h.w, "t:Row");
    const uint32_t vec = plan_find_type(x->s.h.w, "kind:vec2_t");
    const uint64_t *ids = x->own;
    const bridge_edit_t e[6] = { { BRIDGE_EDIT_ATTACH, row, ids[0], nullptr },
        { BRIDGE_EDIT_ATTACH, row, ids[1], nullptr },
        { BRIDGE_EDIT_ATTACH, vec, ids[2], nullptr },
        { BRIDGE_EDIT_ATTACH, vec, ids[3], nullptr },
        { BRIDGE_EDIT_DETACH, row, ids[1], nullptr },
        { BRIDGE_EDIT_DETACH, vec, ids[3], nullptr } };

    x->held += !bridge_write(x->s.h.w, HOLDER_ID, e, 4)
        && !bridge_write(x->s.h.w, HOLDER_ID, &e[4], 2);
    note_unheld(x);
}

/* Replaces a text, so the heap has a block that the next barrier frees. */
static void write_text(refused_t *x)
{
    alignas(8) uint8_t value[40] = { 8, 0, 0, 0, 32 };
    const bridge_edit_t e = { BRIDGE_EDIT_ATTACH, x->s.types[RULES_LABEL],
        x->s.ids[2], value };

    (void)bridge_write(x->s.h.w, REFUSED_ME, &e, 1);
    (void)bridge_write(x->s.h.w, REFUSED_ME, &e, 1);
}

/*
** A module comes, runs and goes, so tables, ids and shares go free. A second
** one holds its types for longer. When it goes too, no row is left of them.
*/
void refused_pass(refused_t *x)
{
    const refused_given_t none = {};
    bridge_artifact_t a;
    bridge_artifact_t b;

    refused_state(&a, T_ID, PASSES[0], &none);
    host_state_guarded(&b, KIND_ID, PASSES[1]);
    if (!bridge_load(x->s.h.w, &a) && !bridge_load(x->s.h.w, &b)) {
        host_state_guarded(&b, HOLDER_ID, PASSES[2]);
        b.cfg.write = GRANT;
        b.cfg.write_count = 3;
        x->held += !bridge_load(x->s.h.w, &b);
        note_unheld(x);
        rules_frame(&x->s);
        (void)bridge_unload(x->s.h.w, T_ID);
        (void)bridge_unload(x->s.h.w, KIND_ID);
        x->left -= refused_count_rows(x);
        write_held(x);
        (void)bridge_unload(x->s.h.w, HOLDER_ID);
        x->left += refused_count_rows(x);
    }
    rules_find_types(&x->s);
}

/* The valid work between 2 trials, the same in a world and in its twin. */
void refused_step(refused_t *x, uint32_t step)
{
    bridge_world_t *w = x->s.h.w;
    const uint64_t word = rules_next(&x->r);
    uint64_t ids[2];

    if (step % 6 == 0)
        refused_pass(x);
    if (x->left)
        return;
    for (uint32_t i = 0; i < 3; i++)
        rules_step(&x->s, &x->r, false);
    (void)bridge_alloc(w, A_ID, &word, 1 + step % 8);
    (void)bridge_spawn(w, A_ID, ids, 1 + step % 2);
    if (step % 5 == 0)
        (void)bridge_spawn_in(w, 1, ids, 1);
    if (step % 4 == 0)
        (void)bridge_set_system(w, 0, step % 8 != 0);
    write_text(x);
    refused_forget(x);
}
