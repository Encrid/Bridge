/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "rules_kept.h"

/*
** A reload moves components to other storage layouts, some with a field more.
** Each entity keeps its values, or the reload is refused and nothing moved:
** docs/extern/bridge_abi.h.md, *When a type changes*. That is also so for a
** module that stopped, and its reload lets a world that it stopped run again:
** *bridge_reload* of docs/extern/bridge.h.md. After a refused reload, that module
** and that world stay stopped, and the next good reload brings them back.
*/
constexpr uint32_t MOVED_TYPES = 4;
constexpr uint32_t MOVED_IDS = 6;
constexpr uint32_t MOVED_TURNS = 6;
constexpr uint32_t MOVED_WORLDS = 6;
constexpr uint32_t MOVED_LAYOUTS = BRIDGE_MESSAGE;

static const char ME[] = "pa:one@0.1.0";
static const char *const NAMES[MOVED_TYPES] = { "pa:T0", "pa:T1", "pa:T2",
    "pa:T3" };
static const char *const LAYOUTS[MOVED_LAYOUTS + 1] = { "", "a table",
    "a sparse set", "a toggle", "direct-indexed", "a singleton", "a message" };

/* A component has no bytes, 4, or 8 with the field that a reload added. */
typedef struct {
    enum bridge_storage storage;
    uint32_t size;
} moved_type_t;

/*
** The place 0 is the singleton, and the others the entities. With refs, the
** last type is a reference, which only 1 place holds at a time, and [budget]
** references is 1. So a move needs no more of them than there are. It is no
** message, since a message holds no reference that clears.
*/
typedef struct {
    plan_world_t w;
    moved_type_t type[MOVED_TYPES];
    uint64_t ids[MOVED_IDS + 1];
    bool has[MOVED_IDS + 1][MOVED_TYPES];
    bool off[MOVED_IDS + 1][MOVED_TYPES];
    uint32_t value[MOVED_IDS + 1][MOVED_TYPES][2];
    uint32_t sent;
    bool full;
    bool refs;
    bool bare;
    bool fatal;
    uint32_t moves;
} moved_t;

static bool is_ref(const moved_t *s, uint32_t k)
{
    return (s->refs && k + 1 == MOVED_TYPES);
}

static int load(moved_t *s, const moved_type_t *to, const char *const *losses,
    uint32_t loss_count, bool reload)
{
    static const char *const TEXT[3] = { "", "{ uint32_t a; }",
        "{ uint32_t a; uint32_t b; }" };
    const plan_module_t m = { .identity = ME, .file = "planned",
        .guarded = true, .reload = reload, .losses = losses,
        .loss_count = loss_count, .spawns = MOVED_IDS, .failures = 1,
        .fails = s->fatal };
    plan_t p = {};

    for (uint32_t k = 0; k < MOVED_TYPES; k++)
        plan_add(&p, "t %u %u %u %u %s %s", to[k].size ? BRIDGE_STRUCT
            : BRIDGE_TAG, to[k].storage, to[k].size, is_ref(s, k) ? 8
            : to[k].size ? 4 : 1, NAMES[k], is_ref(s, k)
            ? "{ bridge_ref_clear_t who; }" : TEXT[to[k].size / 4]);
    plan_add(&p, "y %s", NAMES[0]);
    plan_add(&p, "s update - - -");
    plan_add(&p, "s present - - -");
    plan_add(&p, "r 0 1 1");
    return (plan_load(&s->w, &p, &m));
}

static uint32_t count_held(const moved_t *s, uint32_t k, uint32_t *off)
{
    uint32_t n = 0;

    *off = 0;
    for (uint32_t e = 1; e <= MOVED_IDS; e++) {
        n += s->has[e][k];
        *off += s->has[e][k] && s->off[e][k];
    }
    return (n);
}

/* Gives and takes components at random, and turns toggles off. */
static bool edit(moved_t *s, rules_rng_t *r, uint32_t count)
{
    bridge_edit_t x;
    bool ok = true;

    for (uint32_t i = 0; ok && i < count; i++) {
        const uint32_t k = rules_below(r, MOVED_TYPES);
        const bool lone = s->type[k].storage == BRIDGE_SINGLETON;
        const uint32_t e = lone ? 0 : is_ref(s, k) ? 1
            : 1 + rules_below(r, MOVED_IDS);
        const uint32_t how = s->full ? 1 : rules_below(r, 4);

        x = (bridge_edit_t){ BRIDGE_EDIT_ATTACH, plan_find_type(s->w.h.w,
            NAMES[k]), s->ids[e], s->type[k].size ? s->value[e][k] : nullptr };
        if (s->type[k].storage == BRIDGE_MESSAGE) {
            x = (bridge_edit_t){ BRIDGE_EDIT_SEND, x.type, 0, nullptr };
            s->sent++;
        } else if (how == 0 && s->has[e][k]) {
            x.kind = BRIDGE_EDIT_DETACH;
            x.value = nullptr;
            s->has[e][k] = s->off[e][k] = false;
        } else if (how && s->has[e][k] && s->type[k].storage
            == BRIDGE_TOGGLE) {
            s->off[e][k] = !s->off[e][k];
            x.kind = BRIDGE_EDIT_TOGGLE;
            x.value = s->off[e][k] ? nullptr : "on";
        } else {
            s->off[e][k] = s->off[e][k] && s->has[e][k];
            s->has[e][k] = true;
            s->value[e][k][0] = s->type[k].size ? rules_below(r, 1000) : 0;
            s->value[e][k][1] = s->type[k].size > 4 ? rules_below(r, 1000)
                : 0;
            if (is_ref(s, k))
                memcpy(s->value[e][k], &s->ids[1 + rules_below(r,
                    MOVED_IDS)], sizeof(s->value[e][k]));
        }
        ok = !bridge_write(s->w.h.w, ME, &x, 1);
    }
    return (ok);
}

/* Gives a component to each entity in 1 barrier, so each of them changes. */
static bool give_all(moved_t *s)
{
    bridge_edit_t x[MOVED_IDS];
    uint32_t k = 0;

    while (k < MOVED_TYPES && (is_ref(s, k) || s->type[k].storage
        >= BRIDGE_SINGLETON))
        k++;
    if (s->bare || k == MOVED_TYPES)
        return (true);
    for (uint32_t i = 0; i < MOVED_IDS; i++) {
        s->has[i + 1][k] = true;
        x[i] = (bridge_edit_t){ BRIDGE_EDIT_ATTACH, plan_find_type(
            s->w.h.w, NAMES[k]), s->ids[i + 1], s->type[k].size
            ? s->value[i + 1][k] : nullptr };
    }
    return (!bridge_write(s->w.h.w, ME, x, MOVED_IDS));
}

/* The first refusal of the reload, or no text. */
static void judge_move(const moved_t *s, const moved_type_t *to,
    const char *const *losses, uint32_t loss_count, char why[PLAN_LINE])
{
    uint32_t off;

    why[0] = '\0';
    for (uint32_t k = 0; !why[0] && k < MOVED_TYPES; k++) {
        const enum bridge_storage from = s->type[k].storage;
        const uint32_t held = count_held(s, k, &off);
        bool named = false;

        for (uint32_t i = 0; i < loss_count; i++)
            named = named || losses[i] == NAMES[k];
        if (from == to[k].storage)
            continue;
        if (from == BRIDGE_SINGLETON)
            snprintf(why, PLAN_LINE, "type '%s' is a singleton, and is not "
                "moved to %s: there is no entity to carry it", NAMES[k],
                LAYOUTS[to[k].storage]);
        else if (to[k].storage == BRIDGE_SINGLETON && held > 1)
            snprintf(why, PLAN_LINE, "type '%s' is carried by %u entities, "
                "and is not moved to a singleton: nothing says which of them "
                "has its value", NAMES[k], held);
        else if (to[k].storage == BRIDGE_MESSAGE && held)
            snprintf(why, PLAN_LINE, "type '%s' is carried by %u entities, "
                "and is not moved to a message: no entity carries a message",
                NAMES[k], held);
        else if (off && !named)
            snprintf(why, PLAN_LINE, "type '%s' is a toggle that is off for "
                "%u rows, and as %s they are carried like the rest. That is "
                "a loss this reload does not accept: '%s'", NAMES[k], off,
                LAYOUTS[to[k].storage], NAMES[k]);
    }
}

/* Moves the components in the model. */
static void move(moved_t *s, const moved_type_t *to)
{
    for (uint32_t i = 0; i < MOVED_TYPES * (MOVED_IDS + 1); i++) {
        const uint32_t k = i % MOVED_TYPES;
        const uint32_t e = i / MOVED_TYPES;
        const enum bridge_storage from = s->type[k].storage;

        s->off[e][k] = s->off[e][k] && to[k].storage == from;
        if (to[k].storage != BRIDGE_SINGLETON || from == BRIDGE_SINGLETON
            || !s->has[e][k])
            continue;
        s->has[e][k] = false;
        s->has[0][k] = true;
        memcpy(s->value[0][k], s->value[e][k], sizeof(s->value[0][k]));
    }
    memcpy(s->type, to, sizeof(s->type));
}

/* The host reads each value of each entity, and of each singleton. */
static bool judge_values(const moved_t *s, const char *when, rules_try_t *t)
{
    for (uint32_t i = 0; i < MOVED_TYPES * (MOVED_IDS + 1); i++) {
        const uint32_t k = i % MOVED_TYPES;
        const uint32_t e = i / MOVED_TYPES;
        const bool lone = s->type[k].storage == BRIDGE_SINGLETON;
        const int want = s->type[k].storage == BRIDGE_MESSAGE || lone != !e
            ? -1 : !s->has[e][k] ? 0
            : s->off[e][k] ? BRIDGE_READ_OFF : 1;
        uint32_t got[2] = {};
        const int is = bridge_read_value(s->w.h.w, s->ids[e],
            plan_find_type(s->w.h.w, NAMES[k]), (bridge_buffer_t){ got,
            s->type[k].size });

        if (is != want || (want > 0 && memcmp(got, s->value[e][k],
            s->type[k].size)))
            return (kept_fail(t, "%s: the entity %u has '%s' as %d with %u "
                "%u, and the model as %d with %u %u in %s", when, e,
                NAMES[k], is, got[0], got[1], want, s->value[e][k][0],
                s->value[e][k][1], LAYOUTS[s->type[k].storage]));
    }
    return (true);
}

/* The module sees each entity at its place, and then the host reads them. */
static bool judge(const moved_t *s, const char *when, rules_try_t *t)
{
    plan_forget();
    if (bridge_run_phase(s->w.h.w, "update")
        || plan_count_said("strange memory", ME))
        return (kept_fail(t, "%s: the module sees an entity at a wrong place",
            when));
    return (judge_values(s, when, t));
}

/*
** A refused reload leaves a stopped module as it was, with each value. Its own
** version brings it back.
*/
static bool judge_refused(moved_t *s, bool stops, rules_try_t *t)
{
    if (!stops)
        return (judge(s, "after a refused reload", t));
    if (!plan_is_stopped(s->w.h.w, ME))
        return (kept_fail(t, "a refused reload runs a stopped module"));
    if (!judge_values(s, "after a refused reload of a stopped module", t))
        return (false);
    return ((!load(s, s->type, nullptr, 0, true) || kept_fail(t, "no way back "
        "for a stopped module: %s", plan_heard.error))
        && judge(s, "after its own version came back", t));
}

/* A type stays as it is, moves, or gets its second field. */
static uint32_t draw_move(const moved_t *s, rules_rng_t *r, moved_type_t *to,
    const char **losses)
{
    uint32_t count = 0;
    uint32_t off;

    for (uint32_t k = 0; k < MOVED_TYPES; k++) {
        const bool stays = rules_below(r, 2);

        to[k] = s->type[k];
        if (!stays && (to[k].storage != BRIDGE_SINGLETON || !rules_below(r,
            8)))
            to[k].storage = 1 + (s->type[k].storage - 1
                + rules_below(r, MOVED_LAYOUTS)) % (MOVED_LAYOUTS
                - is_ref(s, k));
        (void)count_held(s, k, &off);
        if (to[k].size && !rules_below(r, off && stays ? 1 : 4))
            to[k].size = 8;
        if (off && to[k].storage != s->type[k].storage && rules_below(r, 2))
            losses[count++] = NAMES[k];
    }
    if (s->bare)
        to[0].storage = BRIDGE_MESSAGE;
    return (count);
}

/* No message of a type that moved is left: the world takes its own image. */
static bool take_own(const moved_t *s, rules_try_t *t)
{
    rules_bytes_t image = rules_take(s->w.h.w, -1);
    const bool ok = image.at && !bridge_apply_image(s->w.h.w, image.at,
        (uint64_t)image.len);

    free(image.at);
    for (uint32_t k = 0; ok && k < MOVED_TYPES; k++)
        if (s->type[k].storage != BRIDGE_MESSAGE && bridge_read_messages(
            s->w.h.w, plan_find_type(s->w.h.w, NAMES[k]), nullptr, 0) != -1)
            return (kept_fail(t, "'%s' is %s, and it has messages", NAMES[k],
                LAYOUTS[s->type[k].storage]));
    return (ok || kept_fail(t, "the world refuses its own image: %s",
        plan_heard.error));
}

/*
** The world takes its image, changes, and goes back to the image. The delta
** then gives it the changes again.
*/
static bool go_back(moved_t *s, rules_rng_t *r, rules_try_t *t)
{
    bridge_world_t *w = s->w.h.w;
    rules_bytes_t b[4] = { rules_take(w, -1) };
    bool ok = !bridge_apply_image(w, b[0].at, (uint64_t)b[0].len);
    const int64_t tick = bridge_read_tick(w);

    ok = ok && !bridge_run_phase(w, "update") && edit(s, r, 40);
    b[1] = rules_take(w, tick);
    b[2] = rules_take(w, -1);
    ok = ok && !bridge_apply_image(w, b[0].at, (uint64_t)b[0].len)
        && !bridge_apply_image(w, b[1].at, (uint64_t)b[1].len);
    ok = ok || kept_fail(t, "no way back: %s", plan_heard.error);
    b[3] = rules_take(w, -1);
    ok = ok && rules_same(b[2], b[3], t, "the world after its delta");
    for (uint32_t i = 0; i < 4; i++)
        free(b[i].at);
    return (ok);
}

/* The world says each loss that it took, with the rows that were off. */
static bool says_losses(const moved_t *s, const char *const *losses,
    uint32_t count, rules_try_t *t)
{
    char text[PLAN_LINE];
    uint32_t off;

    for (uint32_t i = 0; i < count; i++) {
        uint32_t k = 0;

        while (NAMES[k] != losses[i])
            k++;
        (void)count_held(s, k, &off);
        snprintf(text, sizeof(text), "module '%s' is reloaded, and '%s' is "
            "lost from %u rows, as it accepted", ME, NAMES[k], off);
        if (plan_count_said(text, ME) != 1)
            return (kept_fail(t, "no record says \"%s\"", text));
    }
    return (true);
}

static void set_batch(host_t *h, void *ud)
{
    const moved_t *s = ud;

    h->cfg.budget.references = s->refs ? 1 : 1024;
    h->cfg.budget.messages = 4096;
}

/*
** A new world takes the image from before the reload, and makes the same one.
** It is then the same world: a move depends on nothing that no image has. A
** type that moved has a new number, so only the first move of a world has a twin.
*/
static bool judge_twin(const moved_t *s, const moved_type_t *to,
    const char *const *losses, uint32_t count, rules_bytes_t was,
    rules_try_t *t)
{
    static moved_t twin;
    rules_bytes_t is[2] = {};
    bool ok;

    if (s->moves)
        return (true);
    twin = *s;
    twin.w = (plan_world_t){ .wide = true, .roomy = true, .set = set_batch,
        .ud = &twin };
    ok = !plan_open(&twin.w) && !load(&twin, s->type, nullptr, 0, false)
        && !bridge_apply_image(twin.w.h.w, was.at, (uint64_t)was.len)
        && !load(&twin, to, losses, count, true);
    if (ok) {
        is[0] = rules_take(s->w.h.w, -1);
        is[1] = rules_take(twin.w.h.w, -1);
        ok = rules_same(is[0], is[1], t, "a world that makes the same move");
    } else {
        kept_fail(t, "no twin: %s", plan_heard.error);
    }
    plan_close(&twin.w);
    free(is[0].at);
    free(is[1].at);
    return (ok);
}

/*
** The system of the phase present fails, so its module stops, and the world
** with it if it is fatal. A stopped world runs no phase.
*/
static bool stop(const moved_t *s, rules_try_t *t)
{
    char text[PLAN_LINE];

    snprintf(text, sizeof(text), "module '%s' is stopped: its system 'sb' "
        "reached its max_system_failures of 1", ME);
    plan_forget();
    return ((!bridge_run_phase(s->w.h.w, "present")
        && plan_count_said(text, ME) == 1
        && !bridge_run_phase(s->w.h.w, "update") != s->fatal)
        || kept_fail(t, "the module does not stop: %s", plan_heard.error));
}

static bool turn(moved_t *s, rules_rng_t *r, uint32_t seen[9], rules_try_t *t)
{
    moved_type_t to[MOVED_TYPES];
    const char *losses[MOVED_TYPES];
    const uint32_t count = draw_move(s, r, to, losses);
    rules_bytes_t was = {};
    char why[PLAN_LINE];
    uint32_t off;
    int got;
    bool same;
    bool stops;

    judge_move(s, to, losses, count, why);
    stops = !rules_below(r, 3);
    if (stops && !stop(s, t))
        return (false);
    if (!stops || !s->fatal)
        was = rules_take(s->w.h.w, -1);
    plan_forget();
    got = load(s, to, losses, count, true);
    same = (!got == !why[0] && (!got || plan_said(why))) || kept_fail(t, "the "
        "reload gives %d and says \"%s\", and the model says \"%s\"", got,
        plan_heard.error, why);
    same = same && (plan_count_said("acts", ME) == !got || kept_fail(t, "the "
        "reload gives %d, and the module goes on %u times", got,
        plan_count_said("acts", ME)));
    for (uint32_t k = 0; k < MOVED_TYPES; k++)
        seen[3] += !got && s->sent && s->type[k].storage == BRIDGE_MESSAGE
            && to[k].storage != BRIDGE_MESSAGE;
    seen[0] += got != 0;
    seen[6] += got && stops;
    seen[7] += !got && stops;
    seen[8] += !got && stops && s->fatal;
    seen[1] += !got && count;
    same = same && (got || (says_losses(s, losses, count, t)
        && (!was.at || judge_twin(s, to, losses, count, was, t))));
    free(was.at);
    if (got || !same)
        return (same && judge_refused(s, stops, t));
    for (uint32_t k = 0; k < MOVED_TYPES; k++)
        if (s->type[k].size < to[k].size) {
            seen[2] += s->has[0][k];
            seen[4] += count_held(s, k, &off) && off
                && to[k].storage == BRIDGE_TOGGLE;
        }
    move(s, to);
    s->moves++;
    return (judge(s, "after a reload", t) && take_own(s, t));
}

/*
** The entity that a reference names goes, right after the reload that moved
** the reference. The field of its holder is 0 then: *bridge_ref_clear_t*.
*/
static bool drop_target(moved_t *s, uint32_t *dropped, rules_try_t *t)
{
    const uint32_t k = MOVED_TYPES - 1;
    const uint32_t e = s->type[k].storage != BRIDGE_SINGLETON;
    uint32_t to = MOVED_IDS;
    bridge_edit_t gone = { .kind = BRIDGE_EDIT_DESTROY };

    while (to > e && memcmp(s->value[e][k], &s->ids[to], sizeof(s->ids[to])))
        to--;
    if (!s->refs || !s->has[e][k] || to == e)
        return (true);
    gone.id = s->ids[to];
    if (bridge_write(s->w.h.w, ME, &gone, 1) || bridge_spawn(s->w.h.w, ME,
        &s->ids[to], 1))
        return (kept_fail(t, "no destroy: %s", plan_heard.error));
    for (uint32_t i = 0; i < MOVED_TYPES; i++)
        s->has[to][i] = s->off[to][i] = false;
    memset(s->value[e][k], 0, sizeof(s->value[e][k]));
    (*dropped)++;
    return (judge(s, "after its target went", t));
}

/*
** The world 0 starts with sparse sets only, which take no component away. The
** worlds 1 to 3 have a type with a reference. In the last one, a type that no
** entity carries becomes a message first.
*/
static bool try_world(moved_t *s, rules_rng_t *r, uint32_t i, uint32_t seen[9],
    rules_try_t *t)
{
    bool ok;

    *s = (moved_t){ .w = { .wide = true, .roomy = true, .set = set_batch,
        .ud = s }, .full = !i, .refs = i && i < 4,
        .bare = i + 1 == MOVED_WORLDS, .fatal = rules_below(r, 2) };
    for (uint32_t k = 0; k < MOVED_TYPES; k++)
        s->type[k] = (moved_type_t){ !i ? BRIDGE_SPARSE_SET
            : 1 + rules_below(r, MOVED_LAYOUTS - is_ref(s, k)),
            4 * (rules_below(r, 4) != 0) };
    if (s->bare)
        s->type[0].storage = 1 + rules_below(r, BRIDGE_SINGLETON - 1);
    if (s->refs)
        s->type[MOVED_TYPES - 1].size = 8;
    ok = (!plan_open(&s->w) && !load(s, s->type, nullptr, 0, false)
        && !bridge_spawn(s->w.h.w, ME, s->ids + 1, MOVED_IDS) && give_all(s))
        || kept_fail(t, "no world: %s", plan_heard.error);
    for (uint32_t k = 0; ok && k < MOVED_TURNS; k++) {
        ok = edit(s, r, s->bare ? 0 : 8)
            || kept_fail(t, "no write: %s", plan_heard.error);
        ok = ok && judge(s, "after the writes", t)
            && (s->bare || go_back(s, r, t)) && turn(s, r, seen, t)
            && drop_target(s, &seen[5], t);
        s->bare = false;
    }
    plan_close(&s->w);
    return (ok);
}

bool rules_moved(rules_try_t *t)
{
    static moved_t s;
    static uint32_t seen[9];
    rules_rng_t r = { t->seed ^ 0xa54ff53a5f1d36f1ull };
    bool ok = true;

    for (uint32_t i = 0; ok && i < MOVED_WORLDS; i++)
        ok = try_world(&s, &r, i, seen, t);
    rules_need("a refused move", seen[0]);
    rules_need("a move that loses which rows are off", seen[1]);
    rules_need("a message that moves", seen[3]);
    rules_need("a toggle with rows off and a field more", seen[4]);
    rules_need("a singleton with a value and a field more", seen[2]);
    rules_need("a target that goes after a move of its reference", seen[5]);
    rules_need("a refused reload of a stopped module", seen[6]);
    rules_need("a stopped module that a reload moves", seen[7]);
    rules_need("a stopped world that a reload runs again", seen[8]);
    return (ok);
}
