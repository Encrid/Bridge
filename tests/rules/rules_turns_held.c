/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>
#include <time.h>

#include "rules_kept.h"

/*
** Three modules have 1 system each, in 1 level and in the order of the modules.
** A pinned system waits for a step of another one, so a call on a wrong thread
** or beside another one comes in each run, and not by chance.
** The world of the pins has 2 pinned systems and then a shared one. A pinned one
** waits on the thread of the host until the shared one ended, and a worker runs
** that one. If a worker can run a pinned one too, it gets 1 of the 2 first.
** The world of validate has a shared system before a pinned one, which waits
** until the shared one began. That one ran before it. If they run beside each
** other, the host begins with the pinned one, and a worker runs the shared one.
** A call on a worker waits until the pinned one began, so the 2 calls meet.
*/
constexpr uint32_t HELD_MODULES = 3;
constexpr uint32_t HELD_FRAMES = 2;
constexpr uint32_t HELD_SECONDS = 20;

static const char *const ID[HELD_MODULES] = { "pa:one@0.1.0",
    "pb:two@0.1.0", "pc:three@0.1.0" };

/* Whether the system of a module is pinned, in the 2 worlds. */
static const bool PINS[2][HELD_MODULES] = { { true, true, false },
    { false, true, false } };

typedef struct {
    uint32_t threads;
    bool validates;
} held_world_t;

static held_world_t world;
static uint32_t host;
static _Atomic uint32_t begun[HELD_MODULES];
static _Atomic uint32_t ended[HELD_MODULES];
static _Atomic uint32_t open;
static _Atomic uint32_t strays;
static _Atomic uint32_t beside;
static _Atomic uint32_t late;

/*
** Waits until another thread brings the count to least. The limit is only for a
** fault that would wait for good. It is shorter than CUT_SECONDS.
*/
bool rules_turns_wait(const _Atomic uint32_t *count, uint32_t least)
{
    const time_t from = time(nullptr);

    while (*count < least && time(nullptr) - from < HELD_SECONDS)
        host_wait_seconds(0);
    return (*count >= least);
}

static void hear_step([[maybe_unused]] void *ud, const bridge_trace_t *t)
{
    const uint32_t n = t->barrier ? 0 : (uint32_t)(t->name[1] - 'a');
    bool here;

    if (t->barrier)
        return;
    if (t->step != BRIDGE_TRACE_BEGIN) {
        open--;
        ended[n]++;
        return;
    }
    here = host_get_thread_id() == host;
    beside += open++ && world.validates;
    begun[n]++;
    if (world.validates && !here)
        late += !rules_turns_wait(&begun[1], 1);
    if (!PINS[world.validates][n])
        return;
    strays += !here;
    if (here)
        late += !rules_turns_wait(world.validates ? &begun[0] : &ended[2], 1);
}

static void set_world(host_t *h, void *ud)
{
    const held_world_t *k = ud;

    h->cfg.threads = k->threads;
    h->cfg.validate = k->validates ? BRIDGE_TRUE : BRIDGE_FALSE;
}

static bool open_world(plan_world_t *w, bool shared, rules_try_t *t)
{
    static const char *const FILES[HELD_MODULES] = { "planned",
        "planned-two", "planned-three" };
    bool ok = !plan_open(w);

    for (uint32_t i = 0; ok && i < HELD_MODULES; i++) {
        const plan_module_t m = { .identity = ID[i], .file = FILES[i] };
        plan_t p = {};

        plan_add(&p, "t 1 1 4 4 %.2s:T { uint32_t v; }", ID[i]);
        plan_add(&p, "k update %u 0.1.1 - -",
            (uint32_t)(PINS[world.validates][i] && !shared
            ? BRIDGE_RUN_PINNED : BRIDGE_RUN_SHARED));
        ok = !plan_load(w, &p, &m);
    }
    ok = ok && !bridge_set_trace(w->h.w, hear_step, nullptr);
    return (ok || kept_fail(t, "no world: %s", plan_heard.error));
}

/* With the flag shared, each system is told as shared, against the claim. */
static bool run_world(uint32_t threads, bool validates, rules_try_t *t)
{
    plan_world_t w = { .set = set_world, .ud = &world };
    bool ok;

    world = (held_world_t){ threads, validates };
    host = host_get_thread_id();
    strays = 0;
    beside = 0;
    late = 0;
    plan_forget();
    ok = open_world(&w, t->flag && !strcmp(t->flag, "shared"), t);
    for (uint32_t i = 0; ok && i < HELD_FRAMES; i++) {
        for (uint32_t k = 0; k < HELD_MODULES; k++) {
            begun[k] = 0;
            ended[k] = 0;
        }
        ok = !bridge_run_phase(w.h.w, "update") || kept_fail(t,
            "a held phase failed: %s", plan_heard.error);
        for (uint32_t k = 0; ok && k < HELD_MODULES; k++)
            ok = (begun[k] == 1 && ended[k] == 1) || kept_fail(t,
                "held system %u has %u calls", k, begun[k]);
    }
    plan_close(&w);
    return (ok && ((!strays && !beside && !late) || kept_fail(t, "with "
        "validate %d, %u pinned calls are on a wrong thread, %u calls are "
        "beside another one, and %u waits had no end", validates, strays,
        beside, late)));
}

bool rules_turns_held(uint32_t threads, rules_try_t *t)
{
    return (run_world(threads, false, t) && run_world(threads, true, t));
}
