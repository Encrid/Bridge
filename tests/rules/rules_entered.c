/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "rules_kept.h"
#include "rules_texts.h"

/*
** A host calls a random function of the library while a call of the world
** runs: from the sink, or from a second thread that the trace starts. Such
** a call does nothing, writes no record and leaves the rooms of the host.
** docs/extern/bridge.h.md, *The library* and *bridge_sink_fn_t*, state its
** result. Between 2 phases each function answers, a function that reads
** gives 1 answer 2 times, and a wrong place gives -1. At the end the world
** equals its twin, which got none of these calls.
*/
constexpr uint32_t ENTERED_ROOM = 256;
constexpr uint32_t ENTERED_FRAMES = 12;
constexpr uint8_t ENTERED_FILL = 0xA5;
constexpr uint32_t ENTERED_SPARSE = 1;
constexpr char ENTERED_ME[] = "pa:one@0.1.0";

/* What a function gives while another call runs. */
enum entered_kind { GIVES_1, GIVES_LESS, LISTS };

typedef struct {
    alignas(8) uint8_t room[2][ENTERED_ROOM];
    int64_t got[2];
} entered_out_t;

typedef struct {
    const char *name;
    enum entered_kind kind;
    int64_t (*call)(bridge_world_t *w, uint8_t *room, uint32_t at);
} entered_fn_t;

typedef struct {
    plan_world_t w;
    const entered_fn_t *f;
    entered_out_t out;
    bool armed;
    uint32_t records;
    uint32_t inside;
} entered_t;

static entered_t *now;
static const uint8_t ZERO[64];

static int64_t load(bridge_world_t *w, [[maybe_unused]] uint8_t *room,
    [[maybe_unused]] uint32_t at)
{
    bridge_artifact_t a;

    host_state_plain(&a, "test:ok@0.1.0", nullptr);
    host_name_module(&a, "ok");
    return (bridge_load(w, &a));
}

static int64_t reload(bridge_world_t *w, [[maybe_unused]] uint8_t *room,
    uint32_t at)
{
    bridge_artifact_t a[2];

    host_state_plain(&a[0], ENTERED_ME, nullptr);
    host_name_module(&a[0], "planned");
    a[1] = a[0];
    return (bridge_reload(w, a, 1 + (at & 1)));
}

static int64_t unload(bridge_world_t *w, [[maybe_unused]] uint8_t *room,
    [[maybe_unused]] uint32_t at)
{
    return (bridge_unload(w, ENTERED_ME));
}

static int64_t run_phase(bridge_world_t *w, [[maybe_unused]] uint8_t *room,
    [[maybe_unused]] uint32_t at)
{
    return (bridge_run_phase(w, "update"));
}

static int64_t set_order(bridge_world_t *w, [[maybe_unused]] uint8_t *room,
    [[maybe_unused]] uint32_t at)
{
    return (bridge_set_order(w, nullptr, 0));
}

static int64_t set_trace(bridge_world_t *w, [[maybe_unused]] uint8_t *room,
    [[maybe_unused]] uint32_t at)
{
    return (bridge_set_trace(w, nullptr, nullptr));
}

static int64_t set_system(bridge_world_t *w, [[maybe_unused]] uint8_t *room,
    [[maybe_unused]] uint32_t at)
{
    return (bridge_set_system(w, 0, false));
}

static int64_t spawn(bridge_world_t *w, uint8_t *room,
    [[maybe_unused]] uint32_t at)
{
    return (bridge_spawn(w, ENTERED_ME, (uint64_t *)room, 1));
}

static int64_t spawn_at(bridge_world_t *w, [[maybe_unused]] uint8_t *room,
    [[maybe_unused]] uint32_t at)
{
    const uint64_t id = (1ull << 32) + 300;

    return (bridge_spawn_at(w, &id, 1));
}

static int64_t spawn_in(bridge_world_t *w, uint8_t *room,
    [[maybe_unused]] uint32_t at)
{
    return (bridge_spawn_in(w, 0, (uint64_t *)room, 1));
}

static int64_t write_none(bridge_world_t *w, [[maybe_unused]] uint8_t *room,
    [[maybe_unused]] uint32_t at)
{
    const bridge_edit_t e = { BRIDGE_EDIT_DESTROY, 0, 1ull << 32, nullptr };

    return (bridge_write(w, ENTERED_ME, &e, 1));
}

static int64_t alloc(bridge_world_t *w, [[maybe_unused]] uint8_t *room,
    [[maybe_unused]] uint32_t at)
{
    return (bridge_alloc(w, ENTERED_ME, ZERO, 8));
}

static int64_t relay(bridge_world_t *w, uint8_t *room,
    [[maybe_unused]] uint32_t at)
{
    const bridge_relay_t r = { .out = { room, ENTERED_ROOM } };

    return (bridge_relay(w, &r));
}

static int64_t apply(bridge_world_t *w, [[maybe_unused]] uint8_t *room,
    [[maybe_unused]] uint32_t at)
{
    return (bridge_apply_image(w, ZERO, sizeof(ZERO)));
}

static int64_t seed(bridge_world_t *w, [[maybe_unused]] uint8_t *room,
    [[maybe_unused]] uint32_t at)
{
    return (bridge_seed_image(w, ZERO, sizeof(ZERO)));
}

static int64_t list_modules(bridge_world_t *w, uint8_t *room,
    [[maybe_unused]] uint32_t at)
{
    return (bridge_list_modules(w, (void *)room, 4));
}

static int64_t profile(bridge_world_t *w, uint8_t *room,
    [[maybe_unused]] uint32_t at)
{
    return (bridge_profile(w, (void *)room, 4));
}

static int64_t usage(bridge_world_t *w, uint8_t *room,
    [[maybe_unused]] uint32_t at)
{
    return (bridge_usage(w, (void *)room, nullptr));
}

static int64_t module_usage(bridge_world_t *w, uint8_t *room,
    [[maybe_unused]] uint32_t at)
{
    return (bridge_module_usage(w, (void *)room, 1));
}

static int64_t describe(bridge_world_t *w, uint8_t *room, uint32_t at)
{
    return (bridge_describe(w, nullptr, at, (bridge_buffer_t){ room,
        ENTERED_ROOM }));
}

static int64_t count_types(bridge_world_t *w, [[maybe_unused]] uint8_t *room,
    [[maybe_unused]] uint32_t at)
{
    return (bridge_count_types(w));
}

static int64_t list_tables(bridge_world_t *w, uint8_t *room,
    [[maybe_unused]] uint32_t at)
{
    return (bridge_list_tables(w, (void *)room, 4));
}

static int64_t table_types(bridge_world_t *w, uint8_t *room, uint32_t at)
{
    bridge_table_row_t first = {};

    (void)bridge_list_tables(w, &first, 1);
    return (bridge_table_types(w, at ? at : first.table, (void *)room, 4));
}

static int64_t read_column(bridge_world_t *w, uint8_t *room, uint32_t at)
{
    bridge_table_row_t first = {};

    (void)bridge_list_tables(w, &first, 1);
    return (bridge_read_column(w, at ? at : first.table, 0, (void *)room));
}

static int64_t read_cells(bridge_world_t *w, uint8_t *room, uint32_t at)
{
    return (bridge_read_cells(w, at ? at : ENTERED_SPARSE, (void *)room, 4));
}

static int64_t read_value(bridge_world_t *w, uint8_t *room, uint32_t at)
{
    return (bridge_read_value(w, 1ull << 32 | 1, at, (bridge_buffer_t){
        room, ENTERED_ROOM }));
}

static int64_t read_tick(bridge_world_t *w, [[maybe_unused]] uint8_t *room,
    [[maybe_unused]] uint32_t at)
{
    return (bridge_read_tick(w));
}

static int64_t read_changes(bridge_world_t *w, uint8_t *room, uint32_t at)
{
    return (bridge_read_changes(w, at, (void *)room, 8));
}

static int64_t take_image(bridge_world_t *w, uint8_t *room,
    [[maybe_unused]] uint32_t at)
{
    return (bridge_take_image(w, (bridge_buffer_t){ room, ENTERED_ROOM }));
}

static int64_t take_delta(bridge_world_t *w, uint8_t *room,
    [[maybe_unused]] uint32_t at)
{
    return (bridge_take_delta(w, 0, (bridge_buffer_t){ room,
        ENTERED_ROOM }));
}

static int64_t checksum(bridge_world_t *w, uint8_t *room,
    [[maybe_unused]] uint32_t at)
{
    return (bridge_checksum(w, (void *)room));
}

static int64_t list_systems(bridge_world_t *w, uint8_t *room,
    [[maybe_unused]] uint32_t at)
{
    return (bridge_list_systems(w, (void *)room, 4));
}

static int64_t system_terms(bridge_world_t *w, uint8_t *room, uint32_t at)
{
    return (bridge_system_terms(w, at, (void *)room, 4));
}

static int64_t system_after(bridge_world_t *w, uint8_t *room, uint32_t at)
{
    return (bridge_system_after(w, at, (void *)room, 4));
}

static int64_t system_on(bridge_world_t *w, [[maybe_unused]] uint8_t *room,
    uint32_t at)
{
    return (bridge_system_on(w, at));
}

static int64_t match(bridge_world_t *w, uint8_t *room, uint32_t at)
{
    const bridge_system_term_t term = { .type = at, .access = BRIDGE_READ,
        .oper = BRIDGE_AND };
    const bridge_match_t query = { &term, 1, 0 };

    return (bridge_match(w, &query, (void *)room, 4));
}

/* The functions that change the world come first, then those that read. */
static const entered_fn_t FUNCTIONS[] = {
    { "bridge_load", GIVES_1, load }, { "bridge_reload", GIVES_1, reload },
    { "bridge_unload", GIVES_1, unload },
    { "bridge_run_phase", GIVES_1, run_phase },
    { "bridge_set_order", GIVES_1, set_order },
    { "bridge_set_trace", GIVES_1, set_trace },
    { "bridge_set_system", GIVES_1, set_system },
    { "bridge_spawn", GIVES_1, spawn },
    { "bridge_spawn_at", GIVES_1, spawn_at },
    { "bridge_spawn_in", GIVES_1, spawn_in },
    { "bridge_write", GIVES_1, write_none },
    { "bridge_alloc", GIVES_LESS, alloc },
    { "bridge_apply_image", GIVES_LESS, apply },
    { "bridge_seed_image", GIVES_LESS, seed },
    { "bridge_relay", GIVES_LESS, relay },
    { "bridge_describe", GIVES_LESS, describe },
    { "bridge_count_types", GIVES_LESS, count_types },
    { "bridge_list_tables", GIVES_LESS, list_tables },
    { "bridge_table_types", GIVES_LESS, table_types },
    { "bridge_read_column", GIVES_LESS, read_column },
    { "bridge_read_cells", GIVES_LESS, read_cells },
    { "bridge_read_value", GIVES_LESS, read_value },
    { "bridge_read_tick", GIVES_LESS, read_tick },
    { "bridge_read_changes", GIVES_LESS, read_changes },
    { "bridge_take_image", GIVES_LESS, take_image },
    { "bridge_take_delta", GIVES_LESS, take_delta },
    { "bridge_checksum", GIVES_LESS, checksum },
    { "bridge_list_systems", GIVES_LESS, list_systems },
    { "bridge_system_terms", GIVES_LESS, system_terms },
    { "bridge_system_after", GIVES_LESS, system_after },
    { "bridge_system_on", GIVES_LESS, system_on },
    { "bridge_match", GIVES_LESS, match },
    { "bridge_list_modules", LISTS, list_modules },
    { "bridge_profile", LISTS, profile },
    { "bridge_usage", LISTS, usage },
    { "bridge_module_usage", LISTS, module_usage }
};
constexpr uint32_t ENTERED_READS = 15;
constexpr uint32_t ENTERED_ALL = sizeof(FUNCTIONS) / sizeof(*FUNCTIONS);

static void call(entered_t *s, uint32_t k, uint32_t at)
{
    memset(s->out.room[k], ENTERED_FILL, ENTERED_ROOM);
    s->out.got[k] = s->f->call(s->w.h.w, s->out.room[k], at);
}

/* Counts the records of the call that this record is inside of. */
static void hear(void *ud, const bridge_record_t *r)
{
    entered_t *s = now;

    plan_hear(ud, r);
    s->records++;
    if (!s->armed)
        return;
    s->armed = false;
    s->inside = s->records;
    call(s, 0, 0);
    s->inside = s->records - s->inside;
}

static void run_thread(void *arg)
{
    texts_call_here();
    call(arg, 0, 0);
}

static void hear_step(void *ud, [[maybe_unused]] const bridge_trace_t *t)
{
    entered_t *s = ud;
    host_thread_t thread = { .run = run_thread, .arg = s };

    if (!s->armed)
        return;
    s->armed = false;
    s->inside = s->records;
    host_thread_start(&thread);
    host_thread_join(&thread);
    s->inside = s->records - s->inside;
}

static bool is_filled(const uint8_t *room)
{
    uint32_t i = 0;

    while (i < ENTERED_ROOM && room[i] == ENTERED_FILL)
        i++;
    return (i == ENTERED_ROOM);
}

/* A function of the lists answers in the sink, and not in a 2nd thread. */
static bool judge_inside(const entered_t *s, bool thread, rules_try_t *t)
{
    const bool lists = s->f->kind == LISTS && !thread;
    const int64_t want = s->f->kind == GIVES_1 ? 1 : -1;

    if (s->armed)
        return (kept_fail(t, "no call from the %s", thread ? "thread"
            : "sink"));
    if (lists ? s->out.got[0] < 0 : s->out.got[0] != want
        || !is_filled(s->out.room[0]) || s->inside)
        return (kept_fail(t, "%s from the %s gives %lld, with %u records",
            s->f->name, thread ? "other thread" : "sink",
            (long long)s->out.got[0], s->inside));
    return (true);
}

/* Between 2 phases, a read answers 2 times the same, or a wrong place -1. */
static bool judge_free(entered_t *s, rules_rng_t *r, rules_try_t *t)
{
    const bool past = rules_below(r, 3) == 0;
    const uint32_t at = past ? 1000 + rules_below(r, 9) : 0;
    int64_t want = -1;
    const char *name;

    s->f = &FUNCTIONS[ENTERED_READS + rules_below(r, ENTERED_ALL
        - ENTERED_READS)];
    name = s->f->name;
    call(s, 0, at);
    call(s, 1, at);
    if (s->out.got[0] != s->out.got[1] || memcmp(s->out.room[0],
        s->out.room[1], ENTERED_ROOM))
        return (kept_fail(t, "%s gives 2 answers, %lld and %lld", name,
            (long long)s->out.got[0], (long long)s->out.got[1]));
    if (at && (s->f->call == describe || s->f->call == table_types
        || s->f->call == read_column || s->f->call == read_cells
        || s->f->call == read_value || s->f->call == system_terms
        || s->f->call == system_after || s->f->call == system_on
        || s->f->call == match)) {
        want = s->f->call == describe || s->f->call == read_column ? 0 : -1;
        return ((s->out.got[0] == want && is_filled(s->out.room[0]))
            || kept_fail(t, "%s of the place %u gives %lld", name, at,
            (long long)s->out.got[0]));
    }
    return (s->out.got[0] >= 0 || kept_fail(t, "%s gives %lld", name,
        (long long)s->out.got[0]));
}

static bool open_world(entered_t *s, rules_try_t *t)
{
    const plan_module_t m = { .identity = ENTERED_ME, .file = "planned" };
    const uint32_t value = 7;
    uint64_t id = 0;
    bridge_edit_t e = { BRIDGE_EDIT_ATTACH, 0, 0, &value };
    plan_t p = {};
    bool ok;

    now = s;
    s->w = (plan_world_t){ .wide = true };
    plan_add(&p, "t 1 1 4 4 pa:T { uint32_t v; }");
    plan_add(&p, "t 1 2 4 4 pa:U { uint32_t v; }");
    plan_add(&p, "s update 0.1.1 - -");
    plan_add(&p, "s update 0.1.1 0 -");
    ok = !plan_open(&s->w);
    if (ok) {
        (void)bridge_destroy(s->w.h.w);
        s->w.h.w = bridge_create(&s->w.h.cfg, hear, nullptr);
        ok = s->w.h.w && !plan_load(&s->w, &p, &m)
            && !bridge_spawn(s->w.h.w, ENTERED_ME, &id, 1);
        e.id = id;
        ok = ok && !bridge_write(s->w.h.w, ENTERED_ME, &e, 1)
            && !bridge_set_trace(s->w.h.w, hear_step, s);
    }
    return (ok || kept_fail(t, "no world: %s", plan_heard.error));
}

/* The other thread calls the world while no call of it runs: HOS-25. */
static bool run_apart(entered_t *s, rules_try_t *t)
{
    host_thread_t thread = { .run = run_thread, .arg = s };

    s->f = &FUNCTIONS[3];
    host_thread_start(&thread);
    host_thread_join(&thread);
    return (!s->out.got[0] || kept_fail(t, "a phase on another thread gives "
        "%lld", (long long)s->out.got[0]));
}

/* With the flag between, the judged call comes after the phase. */
bool rules_entered(rules_try_t *t)
{
    static entered_t s[2];
    rules_rng_t r = { t->seed * 0x9e3779b97f4a7c15ull + 61 };
    const uint32_t first = (uint32_t)(t->seed % ENTERED_ALL);
    const bool between = t->flag && !strcmp(t->flag, "between");
    uint64_t sums[2] = {};
    bool ok;

    memset(s, 0, sizeof(s));
    ok = open_world(&s[1], t) && open_world(&s[0], t);
    for (uint32_t i = 0; ok && i < ENTERED_FRAMES; i++) {
        const bool thread = i & 1;

        s[0].f = &FUNCTIONS[(first + i / 2) % ENTERED_ALL];
        now = &s[0];
        if (!thread)
            (void)bridge_set_trace(s[0].w.h.w, nullptr, nullptr);
        s[0].armed = true;
        ok = !bridge_run_phase(s[0].w.h.w, "update");
        if (ok && between)
            call(&s[0], 0, 0);
        ok = ok && judge_inside(&s[0], thread, t);
        if (!thread)
            (void)bridge_set_trace(s[0].w.h.w, hear_step, &s[0]);
        ok = ok && judge_free(&s[0], &r, t) && run_apart(&s[0], t);
        now = &s[1];
        for (uint32_t k = 0; ok && k < 2; k++)
            ok = !bridge_run_phase(s[1].w.h.w, "update");
    }
    for (uint32_t i = 0; i < 2; i++) {
        now = &s[i];
        if (s[i].w.h.w)
            (void)bridge_checksum(s[i].w.h.w, &sums[i]);
        plan_close(&s[i].w);
    }
    if (ok && sums[0] != sums[1])
        ok = kept_fail(t, "the world differs from its twin");
    printf("entered: seed %llu: %u frames\n", (unsigned long long)t->seed,
        ENTERED_FRAMES);
    return (ok);
}
