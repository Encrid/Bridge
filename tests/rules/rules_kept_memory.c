/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "rules_kept.h"
#include "sweep.h"

static const char *const SEEN[1] = { "seen:Seen" };
static const char *const CALLS[3] = { "malloc", "calloc", "realloc" };
static const char *const ROOMS[3] = { "the gaps of its free space",
    "the ranges of a share", "the marks of a queue" };

static const char FORGED[] = "the free entities do not form one list";

static uint32_t reached[3];
static uint32_t finds;
static uint32_t unasked;
static uint32_t forged;

/* The turns of the refusals are counted in this file: sweep.h. */
void kept_refuse(const char *call, unsigned at)
{
    sweep_refuse(call, at);
}

bool kept_is_refused(void)
{
    return (sweep_is_refused());
}

static void state(bridge_artifact_t *a, const char *name, int64_t share)
{
    static char identity[2][40];
    char *own = identity[name[0] == 't'];

    snprintf(own, sizeof(identity[0]), "%s:%s@0.1.0", name[0] == 't' ? "game"
        : name, name);
    host_state_plain(a, own, nullptr);
    host_name_module(a, name);
    a->cfg.spawns = 64;
    a->cfg.persistent = share;
    a->cfg.reloadable = BRIDGE_TRUE;
    a->cfg.hot_reload = BRIDGE_TRUE;
    a->cfg.read = SEEN;
    a->cfg.read_count = name[0] == 'q';
}

/* The second module declares nothing, and finds a type in a phase. */
static bool load_finder(host_t *h)
{
    static const char *const READS[1] = { "pa:T0" };
    const plan_module_t m[2] = { { .identity = "pa:one@0.1.0",
        .file = "planned" }, { .identity = "pb:two@0.1.0",
        .file = "planned-two", .reads = READS, .read_count = 1 } };
    const plan_world_t none = {};
    bool ok = true;

    for (uint32_t i = 0; ok && i < 2; i++) {
        plan_stated_t s;
        plan_t p = {};

        plan_add(&p, i ? "g 1 pa:T" : "t 1 1 4 4 pa:T0 { uint32_t v; }");
        if (i)
            plan_add(&p, "s update - - -");
        plan_state(&s, &none, &p, &m[i]);
        ok = !bridge_load(h->w, &s.a);
    }
    return (ok);
}

/* The share of ticker is after the one of queued, so a reload gives a range. */
static bool open_world(host_t *h, int64_t grown)
{
    bridge_artifact_t a;
    bool ok;

    host_init(h);
    h->cfg.budget.sparse_sets = 2;
    h->cfg.track_changes = BRIDGE_TRUE;
    h->w = bridge_create(&h->cfg, rules_hear, nullptr);
    state(&a, "queued", 16);
    ok = h->w && !bridge_load(h->w, &a);
    state(&a, "ticker", 16);
    ok = ok && !bridge_load(h->w, &a) && load_finder(h);
    state(&a, "queued", grown);
    return (ok && (!grown || !bridge_reload(h->w, &a, 1)));
}

/*
** Three shares between the growths of the one of queued go again, so the
** arena has more gaps than a new world has room for.
*/
static bool leave_gaps(host_t *h, int64_t grown)
{
    static const char *const SPARE[3] = { "test:ok@0.1.0", "test:ok2@0.1.0",
        "test:ok3@0.1.0" };
    bridge_artifact_t a;
    bool ok = true;

    for (uint32_t i = 0; ok && i < 3; i++) {
        host_state_plain(&a, SPARE[i], nullptr);
        host_name_module(&a, "ok");
        a.cfg.persistent = 16;
        ok = !bridge_load(h->w, &a);
        state(&a, "queued", grown + 16 * (i + 1));
        ok = ok && !bridge_reload(h->w, &a, 1);
    }
    for (uint32_t i = 0; ok && i < 3; i++)
        ok = !bridge_unload(h->w, SPARE[i]);
    return (ok);
}

/*
** The free entities of the image begin at another place, or there are none. An
** apply sees that only after it wrote the world, so it puts the world back.
*/
static void forge(rules_bytes_t image)
{
    uint64_t at;
    uint32_t head;

    if (rules_section(image, 2, &at) < 8)
        return;
    memcpy(&head, image.at + at + 20, 4);
    head = !head;
    memcpy(image.at + at + 20, &head, 4);
}

/*
** A refused apply names the memory, or what is wrong in the image, and leaves
** the world as it was. The world runs its next phase.
*/
static bool judge(host_t *h, rules_bytes_t was, int got, rules_try_t *t)
{
    rules_bytes_t now = rules_take(h->w, -1);
    bool ok = rules_same(was, now, t, "after the refusal");
    const bool wrong = strstr(rules_last_say(), FORGED) != nullptr;

    free(now.at);
    for (uint32_t i = 0; i < 3; i++)
        reached[i] += strstr(rules_last_say(), ROOMS[i]) != nullptr;
    forged += wrong;
    if (got == 1 && (wrong || strstr(rules_last_say(),
        "there is no memory for ")))
        return (ok && (!bridge_run_phase(h->w, "update") || kept_fail(t,
            "no phase after the refusal: %.300s", rules_last_say())));
    return (kept_fail(t, "with no memory the apply gave %d: %.300s", got,
        rules_last_say()));
}

/*
** Refuses call at of a function in 1 apply. Tells if there was such a call. A
** world that waits ran a phase, so it found a type, and its queue has marks.
*/
static bool refuse(rules_bytes_t image, bool waits, const char *call,
    unsigned at, rules_try_t *t)
{
    static host_t h;
    rules_bytes_t was = {};
    bool refused = false;
    int got;

    if (open_world(&h, 0) && (!waits || !bridge_run_phase(h.w, "update"))) {
        was = rules_take(h.w, -1);
        rules_forget();
        sweep_refuse(call, at);
        got = bridge_apply_image(h.w, image.at, (uint64_t)image.len);
        refused = sweep_is_refused();
        sweep_refuse(call, 0);
        if (refused || waits ? !judge(&h, was, got, t) : got)
            (void)kept_fail(t, "%s %u: the apply gave %d: %.300s", call, at,
                got, rules_last_say());
    } else
        (void)kept_fail(t, "no world: %.300s", rules_last_say());
    free(was.at);
    if (h.w)
        (void)bridge_destroy(h.w);
    return (refused);
}

/*
** A phase takes no memory: docs/extern/bridge.h.md, *Out of memory*. So the
** finds of a phase succeed while each call for memory is refused, and the next
** phase gives each slot.
*/
static bool find_later(rules_try_t *t)
{
    static const char *const GRANTS[4] = { "pa:T0", "pa:T1", "pa:T2",
        "pa:T3" };
    const plan_module_t a = { .identity = "pa:one@0.1.0", .file = "planned" };
    const plan_module_t b = { .identity = "pb:two@0.1.0",
        .file = "planned-two", .reads = GRANTS, .read_count = 4 };
    plan_world_t w = {};
    plan_t p[2] = {};
    bool refused;
    bool ok;

    for (uint32_t k = 0; k < 4; k++)
        plan_add(&p[0], "t 1 1 4 4 %s { uint32_t v; }", GRANTS[k]);
    plan_add(&p[1], "g 4 pa:T");
    plan_add(&p[1], "s update - - -");
    ok = !plan_open(&w) && !plan_load(&w, &p[0], &a)
        && !plan_load(&w, &p[1], &b);
    plan_forget();
    for (uint32_t i = 0; ok && i < 2; i++) {
        sweep_plan("malloc=1 calloc=1 realloc=1");
        ok = !bridge_run_phase(w.h.w, "update");
        refused = sweep_is_refused();
        sweep_refuse("malloc", 0);
        ok = (ok && !refused) || kept_fail(t, "a find in a phase asks for "
            "memory: %s", plan_heard.error);
    }
    finds += plan_count_said("found", b.identity) == 2;
    plan_close(&w);
    return (ok || t->why[0] || kept_fail(t, "no finder: %s",
        plan_heard.error));
}

/*
** Refuses each calloc of the load of a singleton of these numbers in turn.
** Gives how many of them were for the type.
*/
static uint32_t count_asked(uint32_t numbers, rules_try_t *t)
{
    const plan_module_t m = { .identity = "pa:one@0.1.0", .file = "planned" };
    uint32_t asked = 0;
    bool refused = true;

    for (unsigned at = 1; refused && !t->why[0]; at++) {
        plan_world_t w = {};
        plan_t p = {};

        plan_add(&p, "t %u %u %u 4 pa:Row { uint32_t v[%u]; }", BRIDGE_STRUCT,
            BRIDGE_SINGLETON, 4 * numbers, numbers);
        if (plan_open(&w))
            (void)kept_fail(t, "no world: %s", plan_heard.error);
        plan_forget();
        sweep_refuse("calloc", at);
        (void)(!t->why[0] && plan_load(&w, &p, &m));
        refused = sweep_is_refused();
        sweep_refuse("calloc", 0);
        asked += refused && plan_said("there was none for type 'pa:Row'");
        plan_close(&w);
    }
    return (asked);
}

/*
** A type that has no room in the columns is refused before Bridge asks for the
** memory of its zero value: docs/intern/abi/abi_make.c.md. That is the 1 call
** that a type with room makes more. So a module that states 2^31 bytes or more
** does not take them from the machine.
*/
static bool ask_less(rules_rng_t *r, rules_try_t *t)
{
    const uint32_t numbers = (1u << 29) + rules_below(r, 1 << 20);
    const uint32_t fits = count_asked(1 + rules_below(r, 64), t);
    const uint32_t less = count_asked(numbers, t);

    unasked += fits == less + 1;
    return (!t->why[0] && (fits == less + 1 || kept_fail(t, "a type of %u "
        "numbers has no room, and asks for %u pieces of memory, and one that "
        "has room for %u", numbers, less, fits)));
}

/* The regions of the private memory end at the byte of ud: bridge_abi.h.md. */
static void end_at(bridge_module_config_t *cfg, void *ud)
{
    const uint32_t ring = (BRIDGE_HEADER_SPLIT + cfg->scratch + 7) & ~7u;

    cfg->spans = *(const uint32_t *)ud - ((ring + cfg->log_ring + 7) & ~7u);
}

/*
** The private memory is the least whole number of granules that holds its
** regions: docs/extern/bridge_backend.h.md, *memory_adopt*. A load that does not
** get it tells its bytes. The regions end with a granule, 1 byte before the end,
** or 1 byte after it.
*/
static bool ask_granules(rules_rng_t *r, rules_try_t *t)
{
    const uint32_t granules = 2 + rules_below(r, 6);
    bool ok = true;

    for (uint32_t i = 0; ok && i < 3; i++) {
        uint32_t end = granules * (uint32_t)HOST_TESTS_GRANULE + i - 1;
        const plan_module_t m = { .identity = "pa:one@0.1.0",
            .file = "planned", .guarded = true, .state = end_at,
            .ud = &end };
        plan_world_t w = {};
        plan_t p = {};
        char want[96];

        snprintf(want, sizeof(want), "not give its private memory of %llu "
            "bytes", (unsigned long long)(granules + (i > 1))
            * HOST_TESTS_GRANULE);
        ok = !plan_open(&w);
        plan_forget();
        sweep_refuse("os_reserve", 1);
        ok = ok && plan_load(&w, &p, &m) && plan_said(want);
        sweep_refuse("os_reserve", 0);
        ok = ok || kept_fail(t, "regions that end at the byte %u: %s, and the "
            "text is no \"%s\"", end, plan_heard.error, want);
        plan_close(&w);
    }
    return (ok);
}

/*
** An image that Bridge has no memory for is refused with a reason that names
** the memory, and not a fault of the image. The rule refuses each call of an
** allocation of the apply in turn, and the world keeps its state. It does the
** same with an image that is wrong and has no mark of a queue. Bridge then
** needs no memory to put back a world whose queues have marks.
*/
static bool sweep(rules_bytes_t image, bool waits, rules_try_t *t)
{
    unsigned at;

    for (uint32_t i = 0; i < 3 && !t->why[0]; i++) {
        at = 1;
        while (refuse(image, waits, CALLS[i], at, t) && !t->why[0])
            at++;
        printf("memory: %u calls of %s refused\n", at - 1, CALLS[i]);
    }
    return (!t->why[0]);
}

bool rules_memory(rules_try_t *t)
{
    static host_t h;
    rules_rng_t r = { t->seed ^ 0xa0761d6478bd642full };
    const uint32_t frames = 1 + rules_below(&r, 3);
    const int64_t grown = 64 + 16 * rules_below(&r, 8);
    rules_bytes_t image[2] = {};

    /* The gate refuses the memory of each call, also of a take. */
    inputs_stay();
    if (!open_world(&h, grown) || !leave_gaps(&h, grown))
        (void)kept_fail(t, "no server: %.300s", rules_last_say());
    if (h.w) {
        image[1] = rules_take(h.w, -1);
        forge(image[1]);
    }
    for (uint32_t i = 0; h.w && i < frames; i++)
        (void)bridge_run_phase(h.w, "update");
    if (h.w) {
        image[0] = rules_take(h.w, -1);
        (void)bridge_destroy(h.w);
    }
    for (uint32_t i = 0; i < 2; i++) {
        (void)(!t->why[0] && sweep(image[i], i, t));
        free(image[i].at);
    }
    if (!t->why[0])
        (void)(find_later(t) && ask_less(&r, t) && ask_granules(&r, t));
    rules_need("a find in a phase with no memory", finds);
    rules_need("a type with no room that asks for no value", unasked);
    rules_need("a wrong image that a written world refuses", forged);
    for (uint32_t i = 0; i < 3 && !t->why[0]; i++)
        if (!reached[i])
            (void)kept_fail(t, "no refusal was for %s", ROOMS[i]);
    return (!t->why[0]);
}
