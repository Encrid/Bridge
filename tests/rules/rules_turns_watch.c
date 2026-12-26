/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "rules_kept.h"

/*
** Three modules have an observer of the same type. The first one writes the
** type before the others read it, so it runs beside none of them. A begin waits
** some time for the other kind, so that 2 calls that can meet do so.
*/
constexpr uint32_t WATCH_MODULES = 3;
constexpr uint32_t WATCH_TURNS = 4;
constexpr uint32_t WATCH_WAIT = 400'000;

static const char *const ID[WATCH_MODULES] = { "pa:one@0.1.0",
    "pb:two@0.1.0", "pc:three@0.1.0" };
static const char *const READS[1] = { "pa:T" };

/* The open calls that read and that write, the calls, and the wrong steps. */
static _Atomic uint32_t open[2];
static _Atomic uint32_t calls;
static _Atomic uint32_t met;
static _Atomic uint32_t named;

static void hear_step([[maybe_unused]] void *ud, const bridge_trace_t *t)
{
    const bool writes = !t->barrier && t->name[1] == 'a';
    uint32_t i = 0;

    named += t->observer != (t->barrier == 0);
    if (t->barrier)
        return;
    if (t->step != BRIDGE_TRACE_BEGIN) {
        open[writes]--;
        return;
    }
    calls++;
    open[writes]++;
    while (i < WATCH_WAIT && !open[!writes])
        i++;
    met += i < WATCH_WAIT;
}

static void set_threads(host_t *h, void *ud)
{
    h->cfg.threads = *(const uint32_t *)ud;
}

static bool open_world(plan_world_t *w, rules_try_t *t)
{
    static const char *const FILES[WATCH_MODULES] = { "planned",
        "planned-two", "planned-three" };
    bool ok = !plan_open(w);

    for (uint32_t i = 0; ok && i < WATCH_MODULES; i++) {
        const plan_module_t m = { .identity = ID[i], .file = FILES[i],
            .reads = READS, .read_count = i != 0 };
        plan_t p = {};

        plan_add(&p, i ? "f pa:T 4" : "t 1 1 4 4 pa:T { uint32_t v; }");
        plan_add(&p, "o %u 0.%u.%u - - -", (uint32_t)BRIDGE_ON_ENTER,
            (uint32_t)(i ? BRIDGE_READ : BRIDGE_WRITE), (uint32_t)BRIDGE_AND);
        ok = !plan_load(w, &p, &m);
    }
    ok = ok && !bridge_set_trace(w->h.w, hear_step, nullptr);
    return (ok || kept_fail(t, "no world: %s", plan_heard.error));
}

bool rules_turns_watch(uint32_t threads, rules_try_t *t)
{
    static const uint32_t zero;
    static const bridge_order_t order[2] = { { "pa:one:oa", "pb:two:oa" },
        { "pa:one:oa", "pc:three:oa" } };
    plan_world_t w = { .set = set_threads, .ud = &threads, .order = order,
        .order_count = 2 };
    bridge_edit_t e = { .kind = BRIDGE_EDIT_ATTACH, .value = &zero };
    bool ok = open_world(&w, t);

    calls = 0;
    met = 0;
    named = 0;
    if (ok)
        e.type = plan_find_type(w.h.w, READS[0]);
    for (uint32_t i = 0; ok && i < WATCH_TURNS; i++)
        ok = (!bridge_spawn(w.h.w, ID[0], &e.id, 1)
            && !bridge_write(w.h.w, ID[0], &e, 1)) || kept_fail(t,
            "no entity: %s", plan_heard.error);
    plan_close(&w);
    if (ok && (calls != WATCH_TURNS * WATCH_MODULES || met || named))
        return (kept_fail(t, "of %u calls of observers, %u run beside one "
            "that they must not, and %u steps have a wrong flag", calls, met,
            named));
    return (ok);
}
