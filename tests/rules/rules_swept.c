/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "rules_swept.h"

static const char *const SYSTEM[6] = { "malloc", "calloc", "realloc",
    "os_reserve", "os_event_create", "os_thread_start" };

constexpr unsigned MOST = 4000;

static uint32_t refusals;

/* What a world gives at its end: its image, and what it uses of the budget. */
typedef struct {
    rules_bytes_t image;
    bridge_budget_t used;
} swept_end_t;

static void end_world(const swept_t *s, swept_end_t *end)
{
    if (!s->w.h.w)
        return;
    end->image = rules_take(s->w.h.w, -1);
    (void)bridge_usage(s->w.h.w, &end->used, nullptr);
}

/* The end of a world that made the call as many times as did, and ran. */
static bool twin(const swept_t *peer, bool did, swept_end_t *end,
    rules_try_t *t)
{
    static swept_t s;
    bool ok = swept_open(&s, peer, t);

    if (ok && did && swept_do(&s))
        ok = kept_fail(t, "%s is refused with all its memory: %s",
            SWEPT_NAMES[s.call], plan_heard.error);
    ok = ok && swept_after(&s, did, t);
    if (ok)
        end_world(&s, end);
    plan_close(&s.w);
    return (ok);
}

/* A refused call names the memory, and the world is as its twin. */
static bool judge(swept_t *s, const char *call, unsigned at, bool did,
    const swept_end_t *want, rules_try_t *t)
{
    char what[96];
    swept_end_t is = {};
    bool ok;

    snprintf(what, sizeof(what), "after %s with %s %u refused, %s",
        SWEPT_NAMES[s->call], call, at, did ? "which works later"
        : "which is refused");
    if (!swept_after(s, did, t))
        return (false);
    end_world(s, &is);
    ok = !want->image.at || rules_same(want->image, is.image, t, what);
    free(is.image.at);
    return (ok && (!memcmp(&want->used, &is.used, sizeof(is.used))
        || kept_fail(t, "%s, the world uses %llu bytes of the columns and %llu "
            "of the heap, not %llu and %llu", what,
            (unsigned long long)is.used.columns,
            (unsigned long long)is.used.heap,
            (unsigned long long)want->used.columns,
            (unsigned long long)want->used.heap)));
}

/* The text of each record has no zero byte. */
static bool says_memory(void)
{
    for (uint32_t i = 0; i < plan_heard.count; i++)
        if (plan_heard.r[i].len != strlen(plan_heard.r[i].text)
            && plan_heard.r[i].len < PLAN_LINE)
            return (false);
    return (plan_said("memory") || plan_said("the operating system would "
        "not") || plan_said("thread"));
}

/*
** Refuses call at. In 1 trial of 2 the call runs again with all its memory
** at once, in the others the world is judged first. The libraries of a module
** share their globals. So after a refused reload, the module that stays has
** the plan of the refused one, and what it says of its terms is no claim.
*/
static bool refuse(const swept_t *peer, const char *call, unsigned at,
    const swept_end_t *want, bool *end, rules_try_t *t)
{
    static swept_t s;
    const bool again = at % 2 != 0;
    bool ok = swept_open(&s, peer, t);
    int refused;

    if (!ok)
        return (false);
    kept_refuse(call, at);
    refused = swept_do(&s);
    *end = !kept_is_refused();
    kept_refuse(call, 0);
    refusals += refused != 0;
    if (!refused && !*end)
        ok = kept_fail(t, "%s works with %s %u refused, and does not tell it",
            SWEPT_NAMES[s.call], call, at);
    if (refused && (*end || !says_memory()))
        ok = kept_fail(t, "%s with %s %u %s is refused: %s",
            SWEPT_NAMES[s.call], call, at, *end ? "allowed" : "refused",
            plan_heard.error);
    if (ok && refused && s.call == SWEPT_TAKE)
        ok = swept_marks_anew(&s, t);
    if (ok && refused && again) {
        refused = swept_do(&s);
        ok = !refused || kept_fail(t, "%s is refused again after %s %u: %s",
            SWEPT_NAMES[s.call], call, at, plan_heard.error);
    }
    ok = ok && judge(&s, call, at, !refused, &want[!refused], t);
    if (refused && s.call >= SWEPT_RELOAD && s.call <= SWEPT_RELOAD_BOTH)
        plan_heard.strange = 0;
    plan_close(&s.w);
    return (ok);
}

/* The seed names a pair: 1 call of the host, and 1 function. */
bool rules_swept(rules_try_t *t)
{
    static swept_t peer;
    const uint64_t pair = t->seed % (6 * SWEPT_CALLS);
    const char *call = SYSTEM[pair / SWEPT_CALLS];
    const bool lies = t->flag && !strcmp(t->flag, "twice");
    swept_end_t want[2] = {};
    bool end = false;
    unsigned at = 0;
    bool ok;

    peer = (swept_t){ .call = (enum swept_call)(pair % SWEPT_CALLS),
        .draw = t->seed * 0x9e3779b97f4a7c15ull };
    /* A refused load of the module of no use is no refused create. */
    plan_room.far &= peer.call != SWEPT_SEED && peer.call != SWEPT_CREATE;
    /* A law of the reload would take the refusal that is for the reload. */
    inputs_meet(false);
    inputs_be_calm(true);
    refusals = 0;
    ok = swept_peer(&peer, t) && twin(&peer, lies, &want[0], t)
        && twin(&peer, true, &want[1], t);
    while (ok && !end && ++at < MOST)
        ok = refuse(&peer, call, at, want, &end, t);
    if (ok && at == MOST)
        ok = kept_fail(t, "%s makes no end of %s", SWEPT_NAMES[peer.call],
            call);
    printf("swept: seed %llu: %s, %s: %u calls, %u refusals\n",
        (unsigned long long)t->seed, SWEPT_NAMES[peer.call], call,
        at ? at - 1 : 0, refusals);
    free(want[0].image.at);
    free(want[1].image.at);
    swept_drop(&peer);
    return (ok);
}
