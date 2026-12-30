/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../modules/played.h"
#include "rules_swept.h"

constexpr uint32_t ENTITIES = SWEPT_ENTITIES;
constexpr uint32_t TYPES = 5;

/* The place of the rows among the sections of an image. */
constexpr uint32_t SWEPT_ROWS = 4;

static const char *const ID[3] = { "pa:one@0.1.0", "pb:two@0.1.0",
    "pc:three@0.1.0" };
static const char *const FILES[5] = { "planned", "planned-two",
    "planned-three", "planned-four", "planned-five" };
static const char *const GRANTS[TYPES] = { "pa:T0", "pa:T1", "pa:T2",
    "pa:T3", "pa:T4" };

/*
** Each 2 modules have equal systems, so 6 pairs order them. The call of
** bridge_set_order adds a pair.
*/
static const bridge_order_t ORDER[7] = { { "pa:one:sa", "pb:two:sa" },
    { "pb:two:sa", "pc:three:sa" }, { "pa:one:sb", "pb:two:sb" },
    { "pb:two:sb", "pc:three:sb" }, { "pa:one:oa", "pb:two:oa" },
    { "pb:two:oa", "pc:three:oa" }, { "pa:one:sa", "pc:three:sa" } };

/* The host spawns with ids of its own in this range. */
constexpr uint32_t SWEPT_FIRST = 1000;

static void set_range(host_t *h, [[maybe_unused]] void *ud)
{
    static const bridge_range_t OWN[2] = { { .first = SWEPT_FIRST,
        .count = 8 }, { "pd:none", 900, 8 } };

    h->cfg.ranges = OWN;
    h->cfg.range_count = 2;
    h->cfg.validate = BRIDGE_TRUE;
    h->cfg.budget.persistent = 1 << 20;
}

static const plan_world_t WORLD = { .wide = true, .order = ORDER,
    .order_count = 6, .set = set_range };

const char *const SWEPT_NAMES[SWEPT_CALLS] = { "bridge_create",
    "bridge_load", "bridge_reload", "bridge_reload of 2", "bridge_set_order",
    "bridge_apply_image", "bridge_apply_image of a delta",
    "bridge_seed_image", "bridge_spawn_at", "bridge_write",
    "bridge_take_image", "bridge_relay", "bridge_unload",
    "the first bridge_take_image" };

/* The third module has an enum, an old name, and texts in its config. */
static void add_kinds(plan_t *p)
{
    plan_add(p, "t %u 1 1 1 pc:Kind uint8_t { A, B }", BRIDGE_ENUM);
    plan_add(p, "t 1 1 4 4 pc:Was { uint32_t is; } was { is old; }");
    plan_add(p, "t 1 5 %u 4 pc:Set { bridge_text_t plan[%u]; }",
        8 * (p->count + 2), p->count + 2);
}

/* A type for each storage, new in a reload. No message has a string. */
static void add_storages(plan_t *p)
{
    plan_add(p, "t 1 2 12 4 pa:Aside { uint32_t v; bridge_text_t name; }");
    plan_add(p, "t 4 3 0 1 pa:Switch ");
    plan_add(p, "t 1 4 12 4 pa:Direct { uint32_t v; bridge_text_t name; }");
    plan_add(p, "t 1 5 4 4 pa:Single { uint32_t v; }");
    plan_add(p, "t 1 6 4 4 pa:Sent { uint32_t v; }");
    plan_add(p, "t 1 1 12 4 pa:Named { uint32_t v; bridge_text_t name; }");
}

/*
** The first module has a type of each storage, with a reference, a list and
** a string. In version 1 of a module, 1 type is wider. In version 2, it has
** 1 more system, and its own type has 1 more field. The last system runs in
** slices. An observer of the second module finds a type of the first one.
** The shutdown of version 0 gives a new entity the type that is wider later. So
** a reload needs its memory for the move before that shutdown. The new instance
** is of another file: 2 of 1 file share the plan, and the old one plays nothing.
*/
static void make_plan(plan_t *p, uint32_t which, uint32_t version)
{
    static const char *const LAST[2] = { "t 1 1 4 4 pa:T4 { uint32_t v; }",
        "t 1 1 8 4 pa:T4 { uint32_t v; uint32_t w; }" };

    *p = (plan_t){};
    plan_add(p, "t 1 1 12 4 pa:T0 { uint32_t v; bridge_text_t name; }");
    plan_add(p, "t 1 2 8 8 pa:T1 { bridge_ref_clear_t to; }");
    plan_add(p, "t 1 4 4 4 pa:T2 { uint32_t v; }");
    plan_add(p, "t 4 3 0 1 pa:T3 ");
    plan_add(p, "%s", LAST[version & 1]);
    plan_add(p, "t 1 1 16 8 p%c:Own { bridge_ref_clear_t to; uint32_t v;%s }",
        "abc"[which], version > 1 ? " uint32_t w;" : "");
    plan_add(p, "t 1 1 4 4 p%c:None { uint32_t %c; }", "abc"[which],
        "vw"[version > 1]);
    plan_add(p, "s update 0.2.1,1.1.3 - 1");
    plan_add(p, "s present 4.2.1 - -");
    plan_add(p, "o %u 0.1.1 - 1 -", (uint32_t)BRIDGE_ON_ATTACH);
    plan_add(p, "o %u 0.1.1,5.1.1 - - -", (uint32_t)BRIDGE_ON_LEAVE);
    if (!which)
        plan_add(p, "t 1 1 4 4 pa:N0 { uint32_t v; }");
    if (which == 1)
        plan_add(p, "g 1 pa:N 0 2");
    if (version > 1)
        plan_add(p, "s update 4.1.1 0 -");
    if (version > 1 && which > 1)
        add_kinds(p);
    if (version > 1 && !which)
        add_storages(p);
    plan_add(p, "k present %u 0.1.1 - -", (uint32_t)BRIDGE_RUN_SPLIT);
    if (!version)
        plan_add(p, "c 7 1 %u,0,0,0,%u,1,4,%u", PLAYED_SPAWN, PLAYED_ATTACH,
            which + 5);
}

/*
** A reload states less room for ids, and 1 more page of its share. Each module
** names its phases as the world does.
*/
static void set_share(bridge_module_config_t *cfg, void *ud)
{
    static const bridge_phase_name_t PHASES[2] = { { "update", "update" },
        { "present", "present" } };
    const bool *reload = ud;

    cfg->phases = PHASES;
    cfg->phase_count = 2;
    cfg->persistent = *reload ? 8192 : 4096;
    cfg->spawns = *reload ? 1 : 64;
}

static plan_module_t make_module(uint32_t which, bool reload)
{
    static bool AS[2] = { false, true };
    static const char *const READS[1] = { "pa:N0" };

    return ((plan_module_t){ .identity = ID[which], .file = FILES[which
        + 3 * reload], .grants = GRANTS, .grant_count = which ? TYPES : 0, .reads = READS,
        .read_count = which == 1,
        .split = 1 + (which > 0), .guarded = true, .reload = reload,
        .state = set_share, .ud = &AS[reload] });
}

static bool load(plan_world_t *w, uint32_t which, uint32_t version,
    bool reload)
{
    plan_module_t m = make_module(which, reload);
    plan_t p;

    m.config = which > 1 && version > 1 ? "pc:Set" : nullptr;
    make_plan(&p, which, version);
    return (plan_load(w, &p, &m) == 0);
}

/* Attaches random types to the entities, as 1 barrier. */
static bool edit(plan_world_t *w, rules_rng_t *r, const uint64_t *ids,
    uint32_t count)
{
    static const uint32_t zero[4];
    bridge_edit_t e[4 * ENTITIES];
    uint32_t n = 0;

    for (uint32_t i = 0; i < count; i++)
        for (uint32_t k = 0; k < 3 && n < 4 * ENTITIES; k += 2)
            if (rules_below(r, 4))
                e[n++] = (bridge_edit_t){ BRIDGE_EDIT_ATTACH,
                    plan_find_type(w->h.w, GRANTS[k + rules_below(r, 2) * (k
                    == 0) * 4]), ids[i], zero };
    return (!n || !bridge_write(w->h.w, ID[0], e, n));
}

static bool play(plan_world_t *w, rules_rng_t *r, uint32_t count)
{
    uint64_t ids[2 * ENTITIES];

    return (!bridge_spawn(w->h.w, ID[0], ids, count) && edit(w, r, ids,
        count));
}

static bool frame(plan_world_t *w)
{
    return (!bridge_run_phase(w->h.w, "update")
        && !bridge_run_phase(w->h.w, "present"));
}

/*
** The world of an image, or the one that takes it, can be before its next
** frame. Then the type that an observer finds waits for a barrier.
*/
static bool fill(swept_t *s, uint64_t draw, uint32_t count, bool waits)
{
    rules_rng_t r = { draw };

    s->w = WORLD;
    return (!plan_open(&s->w) && load(&s->w, 0, 0, false)
        && load(&s->w, 1, 0, false) && play(&s->w, &r, count)
        && (waits || frame(&s->w)));
}

static bool fail(swept_t *s, const char *what, rules_try_t *t)
{
    return (kept_fail(t, "%s: %s: %s", SWEPT_NAMES[s->call], what,
        plan_heard.error));
}

/*
** The peer gives an image, a delta that follows it, and an image of a world
** whose types have other ids.
*/
bool swept_peer(swept_t *s, rules_try_t *t)
{
    rules_rng_t r = { s->draw + 1 };
    swept_t turned = { .w = WORLD };
    const plan_module_t other = { .identity = ID[2], .file = FILES[2] };
    plan_t first = {};
    int64_t tick;
    bool ok = fill(s, s->draw + 2, 2 * ENTITIES, s->draw >> 40 & 1);

    if (ok) {
        s->image = rules_take(s->w.h.w, -1);
        tick = bridge_read_tick(s->w.h.w);
        ok = play(&s->w, &r, ENTITIES) && frame(&s->w);
        s->delta = rules_take(s->w.h.w, tick);
    }
    plan_add(&first, "t 1 1 4 4 pc:First { uint32_t v; }");
    ok = ok && !plan_open(&turned.w) && !plan_load(&turned.w, &first, &other)
        && load(&turned.w, 0, 1, false) && !bridge_unload(turned.w.h.w,
            ID[2]);
    if (ok)
        s->other = rules_take(turned.w.h.w, -1);
    plan_close(&turned.w);
    plan_close(&s->w);
    return (ok || fail(s, "no peer", t));
}

/* Gives the entities of a spawn a string of 8 bytes in the heap. */
static bool name_all(swept_t *s)
{
    static const struct {
        uint32_t v;
        bridge_text_t name;
        alignas(8) char text[8];
    } VALUE = { 1, { 16, 8 }, "abcdefg" };
    bridge_edit_t e[ENTITIES];

    if (bridge_spawn(s->w.h.w, ID[0], s->ids, ENTITIES))
        return (false);
    for (uint32_t i = 0; i < ENTITIES; i++)
        e[i] = (bridge_edit_t){ BRIDGE_EDIT_ATTACH, plan_find_type(s->w.h.w,
            GRANTS[0]), s->ids[i], &VALUE };
    return (!bridge_write(s->w.h.w, ID[0], e, ENTITIES));
}

/* The world of a trial just before its call, which needs no memory yet. */
bool swept_open(swept_t *s, const swept_t *peer, rules_try_t *t)
{
    bridge_world_t *w;
    bool ok = true;

    *s = (swept_t){ .call = peer->call, .draw = peer->draw,
        .image = peer->image, .delta = peer->delta, .other = peer->other };
    if (s->call == SWEPT_CREATE)
        return (true);
    if (s->call == SWEPT_SEED) {
        s->w = WORLD;
        ok = !plan_open(&s->w) && !bridge_seed_image(s->w.h.w, s->image.at,
            (uint64_t)s->image.len);
        return (ok || fail(s, "no world", t));
    }
    ok = fill(s, s->draw, ENTITIES, s->call == SWEPT_IMAGE
        && s->draw >> 41 & 1);
    w = s->w.h.w;
    if (ok && s->call == SWEPT_DELTA)
        ok = !bridge_apply_image(w, s->image.at, (uint64_t)s->image.len);
    if (ok && s->call == SWEPT_WRITE)
        ok = !bridge_spawn(w, ID[0], s->ids, 2 * ENTITIES);
    if (ok && s->call == SWEPT_TAKE) {
        ok = name_all(s);
        free(rules_take(w, -1).at);
        s->tick = bridge_read_tick(w);
        ok = ok && name_all(s);
    }
    if (ok && s->call == SWEPT_TAKE_FIRST)
        ok = name_all(s);
    return (ok || fail(s, "no world", t));
}

static int relay(swept_t *s)
{
    alignas(8) static uint8_t room[2048];
    const uint32_t type = plan_find_type(s->w.h.w, "pa:T4");
    const int64_t len = bridge_describe(s->w.h.w, nullptr, type,
        (bridge_buffer_t){ room, sizeof(room) });
    const bridge_buffer_t was = { room, (uint64_t)len };
    const uint32_t value = 7;
    const bridge_relay_t r = { .was = &was, .was_count = 1,
        .len = sizeof(value), .bytes = &value, .out = { s->relayed,
        sizeof(s->relayed) } };

    return (len > 0 && bridge_relay(s->w.h.w, &r) == 0 ? 0 : 1);
}

static int write_one(swept_t *s)
{
    rules_rng_t r = { s->draw ^ 0x5a5a };

    return (!edit(&s->w, &r, s->ids, 2 * ENTITIES));
}

/*
** Takes the delta since the last image, which holds a string that is new. Taken
** again with all the memory, it has the same bytes. Then it takes the image.
** 2 deltas that differ are no refusal, so no record of the memory stays.
*/
static int take(const swept_t *s)
{
    static uint8_t room[2][1 << 21];
    bridge_world_t *w = s->w.h.w;
    int64_t len[2] = {};
    int64_t image;

    for (uint32_t i = 0; i < 2; i++) {
        len[i] = bridge_take_delta(w, (uint32_t)s->tick, (bridge_buffer_t){
            room[i], sizeof(room[i]) });
        if (len[i] < 0)
            return (1);
    }
    if (len[0] == len[1] && !memcmp(room[0], room[1], (size_t)len[0])) {
        image = bridge_take_image(w, (bridge_buffer_t){ room[0],
            sizeof(room[0]) });
        return (image < 0 || image > (int64_t)sizeof(room[0]));
    }
    plan_forget();
    snprintf(plan_heard.error, sizeof(plan_heard.error), "2 deltas differ");
    return (1);
}

/* The first take makes each mark, and a delta that follows it reads them. */
static int take_first(const swept_t *s)
{
    static uint8_t room[1 << 21];
    bridge_world_t *w = s->w.h.w;
    const int64_t tick = bridge_read_tick(w);

    if (bridge_take_image(w, (bridge_buffer_t){ room, sizeof(room) }) < 0)
        return (1);
    return (bridge_take_delta(w, (uint32_t)tick, (bridge_buffer_t){ room,
        sizeof(room) }) < 0);
}

/* Only a group of each declarer changes a layout. */
static int reload_both(swept_t *s)
{
    plan_module_t m[2];
    plan_t p[2];

    for (uint32_t i = 0; i < 2; i++) {
        make_plan(&p[i], i, 1);
        m[i] = make_module(i, true);
    }
    return (plan_reload(&s->w, p, m, 2));
}

/* Makes the call of the trial. Gives 0 when it worked. */
int swept_do(swept_t *s)
{
    const uint64_t id = (3ull << 32) + SWEPT_FIRST;
    bridge_world_t *w = s->w.h.w;

    plan_forget();
    switch (s->call) {
        case SWEPT_CREATE:
            s->w = WORLD;
            return (plan_open(&s->w));
        case SWEPT_LOAD:
            return (!load(&s->w, 2, 2, false));
        case SWEPT_RELOAD:
            return (!load(&s->w, 0, 2, true));
        case SWEPT_RELOAD_BOTH:
            return (reload_both(s));
        case SWEPT_ORDER:
            return (bridge_set_order(w, ORDER, 7));
        case SWEPT_IMAGE:
            return (bridge_apply_image(w, s->image.at,
                (uint64_t)s->image.len));
        case SWEPT_DELTA:
            return (bridge_apply_image(w, s->delta.at,
                (uint64_t)s->delta.len));
        case SWEPT_SEED:
            return (bridge_seed_image(w, s->other.at,
                (uint64_t)s->other.len));
        case SWEPT_SPAWN_AT:
            return (bridge_spawn_at(w, &id, 1));
        case SWEPT_WRITE:
            return (write_one(s));
        case SWEPT_TAKE:
            return (take(s));
        case SWEPT_TAKE_FIRST:
            return (take_first(s));
        case SWEPT_RELAY:
            return (relay(s));
        default:
            return (bridge_unload(w, ID[1]));
    }
}

/*
** A take that is refused drops the marks of all rows, and the next one makes
** them: docs/intern/storage/storage_marks.c.md. So its delta holds each row,
** as a delta since the first tick does.
*/
bool swept_marks_anew(swept_t *s, rules_try_t *t)
{
    const rules_bytes_t is = rules_take(s->w.h.w, s->tick);
    const rules_bytes_t all = rules_take(s->w.h.w, 1);
    uint64_t at;
    const uint64_t len = rules_section(is, SWEPT_ROWS, &at);
    const bool ok = at && len == rules_section(all, SWEPT_ROWS, &at);

    free(is.at);
    free(all.at);
    return (ok || fail(s, "a delta after a refused take has not each row", t));
}

/*
** What shows the state: a frame, or the loads after a seed. A create that
** was refused has no world to show.
*/
bool swept_after(swept_t *s, bool did, rules_try_t *t)
{
    bool ok = true;

    if (s->call == SWEPT_CREATE && !did)
        return (!s->w.h.w || fail(s, "a refused create gives a world", t));
    if (s->call == SWEPT_CREATE || s->call == SWEPT_SEED)
        ok = load(&s->w, 0, 0, false) && load(&s->w, 1, 0, false);
    return ((ok && frame(&s->w)) || fail(s, "no frame", t));
}

void swept_drop(swept_t *s)
{
    free(s->image.at);
    free(s->delta.at);
    free(s->other.at);
    *s = (swept_t){};
}
