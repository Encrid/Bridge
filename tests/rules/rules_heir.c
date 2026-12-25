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

constexpr uint32_t TURNS = 12;
constexpr uint32_t IDS = 12;
constexpr uint32_t TYPES = 6;
constexpr uint32_t REFS = 10;
constexpr uint32_t OWN = 4;
constexpr uint32_t TIE = 5;

static const char OWNER[] = "heir:owner@0.1.0";
static const char HEIR[] = "heir:heir@0.1.0";
static const char *const NAMES[TYPES] = { "heir:Row", "heir:Near",
    "heir:Cell", "heir:World", "heir:Own", "heir:Tie" };
static const char *const FOUND[4] = { "heir:Row", "heir:Near", "heir:Cell",
    "heir:World" };

typedef struct {
    alignas(8) uint8_t bytes[32 + 40];
} value_t;

static uint32_t taken;
static uint32_t short_of;
static uint32_t long_texts;

/* A text of this length is longer than the heap. */
constexpr uint32_t HEAP = 1 << 16;
constexpr uint32_t LONG = HEAP + 8;

/* The settings that the owner has: they are the value of heir:Own. */
enum heir_settings { SET_NONE, SET_SHORT, SET_LONG };

static int load_owner(rules_world_t *s, rules_rng_t *r,
    enum heir_settings set)
{
    static char text[33];
    static char more[LONG + 1];
    const bridge_setting_t settings[3] = {
        { .key = "text", .kind = BRIDGE_STRING, .v = { .s = text } },
        { .key = "more", .kind = BRIDGE_STRING, .v = { .s = more } },
        { .key = "n", .kind = BRIDGE_INT, .v = { .i = 7 } }
    };
    bridge_artifact_t a;

    memset(text, 0, sizeof(text));
    memset(text, 'x', rules_below(r, 33));
    memset(more, 'y', LONG);
    more[set == SET_LONG ? LONG : rules_below(r, 33)] = '\0';
    host_state_guarded(&a, OWNER, "heir-owner");
    a.cfg.changes = 1 << 14;
    a.cfg.scratch = 1 << 18;
    if (set) {
        a.cfg.config = "heir:Own";
        a.cfg.settings = settings;
        a.cfg.setting_count = 3;
    }
    rules_forget();
    return (bridge_load(s->h.w, &a));
}

static bool open_world(rules_world_t *s, rules_rng_t *r)
{
    bridge_artifact_t a;

    host_init(&s->h, 0, nullptr);
    s->h.sink = rules_hear;
    s->h.cfg.backend_count = 1;
    s->h.cfg.budget.entities = 256;
    s->h.cfg.budget.sparse_sets = 1;
    s->h.cfg.budget.direct_indexed = 1;
    s->h.cfg.budget.references = REFS;
    s->h.cfg.budget.heap = HEAP;
    s->h.w = bridge_create(&s->h.cfg, s->h.sink, nullptr);
    if (!s->h.w || load_owner(s, r, SET_NONE))
        return (false);
    host_state_guarded(&a, HEIR, "heir");
    a.cfg.spawns = 128;
    a.cfg.changes = 1 << 14;
    a.cfg.read = FOUND;
    a.cfg.read_count = 4;
    if (bridge_load(s->h.w, &a) || bridge_spawn(s->h.w, HEIR, s->ids, IDS))
        return (false);
    host_run_frames_unsaid(s->h.w, 1);
    return (true);
}

static bool find_type(const rules_world_t *s, uint32_t k, uint32_t *type)
{
    *type = plan_find_type(s->h.w, NAMES[k]);
    return (*type != UINT32_MAX);
}

/* Gives a value with a text and a reference, takes one away, or destroys. */
static void edit(rules_world_t *s, rules_rng_t *r, const char *who,
    uint32_t k)
{
    const uint32_t at = rules_below(r, IDS);
    const uint32_t len = 1 + rules_below(r, 40);
    const uint32_t text[2] = { 32, len };
    const uint64_t to = rules_below(r, 4) ? s->ids[rules_below(r, IDS)] : 0;
    bridge_edit_t e = { BRIDGE_EDIT_ATTACH, 0, k == 3 || k == OWN ? 0
        : s->ids[at], nullptr };
    value_t v = {};

    if (!find_type(s, k, &e.type))
        return;
    memcpy(v.bytes, text, 8);
    memcpy(v.bytes + 8, &to, 8);
    memset(v.bytes + 32, 'a' + (int)k, len);
    e.value = v.bytes;
    if (!rules_below(r, 5)) {
        e.kind = BRIDGE_EDIT_DETACH;
        e.value = nullptr;
    }
    (void)bridge_write(s->h.w, who, &e, 1);
    if (rules_below(r, 12))
        return;
    e = (bridge_edit_t){ BRIDGE_EDIT_DESTROY, 0, s->ids[at], nullptr };
    if (!bridge_write(s->h.w, who, &e, 1))
        (void)bridge_spawn(s->h.w, HEIR, &s->ids[at], 1);
}

/* The entries of the holder 0 in an image, which are those of singletons. */
static uint32_t count_entries(rules_bytes_t b)
{
    uint64_t at = 0;
    uint32_t refs[8];
    uint32_t high;
    uint32_t n = 0;

    (void)rules_section(b, SPOIL_REFS, &at);
    memcpy(&high, b.at + at + 16, 4);
    for (uint32_t i = 1; i < high; i++) {
        memcpy(refs, b.at + at + 32 + 32ull * (i - 1u), 32);
        n += refs[3] != UINT32_MAX && !refs[2];
    }
    return (n);
}

static uint32_t count_named(const rules_world_t *s)
{
    value_t v;
    uint64_t who;
    uint32_t type;
    uint32_t n = 0;

    for (uint32_t k = 3; k <= OWN; k++) {
        v = (value_t){};
        if (!find_type(s, k, &type) || bridge_read_value(s->h.w, 0, type,
            (bridge_buffer_t){ v.bytes, sizeof(v.bytes) }) != 1)
            continue;
        memcpy(&who, v.bytes + 8, 8);
        n += who != 0;
    }
    return (n);
}

/* The world takes its own image, and a singleton has 1 entry for a name. */
static bool holds(rules_world_t *s, rules_try_t *t, const char *when)
{
    rules_bytes_t b[2] = { rules_take(s->h.w, -1) };
    const uint32_t entries = b[0].at ? count_entries(b[0]) : 0;
    const uint32_t named = count_named(s);
    bool ok = rules_join(s, b[0], t);

    b[1] = rules_take(s->h.w, -1);
    ok = ok && rules_same(b[0], b[1], t, "after its own image");
    if (ok && entries != named) {
        snprintf(t->why, sizeof(t->why), "the singletons name %u entities, "
            "and have %u entries", named, entries);
        ok = false;
    }
    if (!ok)
        snprintf(t->why + strlen(t->why), sizeof(t->why) - strlen(t->why),
            ", %s", when);
    free(b[0].at);
    free(b[1].at);
    return (ok);
}

/* A long text finds no room after the short one, and the world is as before. */
static bool refuse_long(rules_world_t *s, rules_rng_t *r, rules_bytes_t was,
    rules_try_t *t)
{
    const int got = load_owner(s, r, SET_LONG);
    const bool told = strstr(rules_last_say(), "bytes of text, and [budget] "
        "heap of 65536 bytes has no room for them");
    rules_bytes_t now = rules_take(s->h.w, -1);
    const bool same = rules_same(was, now, t, "after settings with a text "
        "that has no room");

    free(now.at);
    long_texts++;
    if (got && told)
        return (same);
    snprintf(t->why, sizeof(t->why), "the load with a long text gave %d: "
        "%.300s", got, rules_last_say());
    return (false);
}

/*
** The owner comes back with settings. They need the references of heir:Own
** when it has no value. A world with no room for them refuses the load, and
** its image stays the same. After a refusal it comes back with no settings.
** So does a world whose heap has no room for the second text of them.
*/
static bool comes_back(rules_world_t *s, rules_rng_t *r, rules_try_t *t)
{
    bridge_budget_t used;
    uint32_t type;
    const bool set = find_type(s, OWN, &type) && bridge_read_value(s->h.w, 0,
        type, (bridge_buffer_t){}) % 3 != 0;
    const rules_bytes_t was = rules_take(s->h.w, -1);
    rules_bytes_t now;
    bool fits;
    bool told;
    bool same;
    int got;

    (void)bridge_usage(s->h.w, &used, nullptr);
    fits = set || used.references < REFS;
    if (fits && !rules_below(r, 3) && !refuse_long(s, r, was, t))
        return (false);
    got = load_owner(s, r, SET_SHORT);
    told = strstr(rules_last_say(), "and [budget] references of 10 "
        "has no room for the references that it holds");
    taken += fits;
    short_of += !fits;
    now = rules_take(s->h.w, -1);
    same = !got || rules_same(was, now, t, "after a refused load");
    free(was.at);
    free(now.at);
    if (!same)
        return (false);
    if (got && !fits && load_owner(s, r, SET_NONE))
        got = 2;
    if (!got == fits && got != 2 && (fits || told))
        return (holds(s, t, "after the settings"));
    snprintf(t->why, sizeof(t->why), "the load gave %d with %u references in "
        "use: %.300s", got, (uint32_t)used.references, rules_last_say());
    return (false);
}

static bool turn(rules_world_t *s, rules_rng_t *r, rules_try_t *t)
{
    bool ok;

    for (uint32_t i = 0; i < 8; i++)
        edit(s, r, OWNER, rules_below(r, OWN + 1u));
    host_run_frames_unsaid(s->h.w, 1);
    ok = holds(s, t, "after the writes") && !bridge_unload(s->h.w, OWNER);
    if (!ok || !holds(s, t, "after the unload"))
        return (false);
    for (uint32_t i = 0; i < 48; i++)
        edit(s, r, HEIR, i % 12 ? TIE : OWN);
    host_run_frames_unsaid(s->h.w, 1);
    if (!holds(s, t, "without the owner") || !comes_back(s, r, t))
        return (false);
    host_run_frames_unsaid(s->h.w, 1);
    return (holds(s, t, "after the barrier"));
}

/*
** A type can outlive the module that declares it, and so can the value of a
** singleton. The unload takes each value of the type with its lists and its
** references, and new settings take the old value with them:
** docs/extern/bridge.h.md. After each step the world takes its own image,
** whose lists and references the apply counts.
*/
bool rules_heir(rules_try_t *t)
{
    static rules_world_t s;
    rules_rng_t r = { t->seed ^ 0xd6e8feb86659fd93ull };
    bool ok;

    s = (rules_world_t){};
    ok = open_world(&s, &r);
    if (!ok)
        snprintf(t->why, sizeof(t->why), "no world: %s", rules_last_say());
    for (uint32_t i = 0; ok && i < TURNS; i++)
        ok = turn(&s, &r, t);
    if (s.h.w)
        rules_close(&s, t);
    rules_need("settings with no room for their text", long_texts);
    rules_need("settings that are taken", taken);
    rules_need("settings with no room for their references", short_of);
    return (ok);
}
