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

/* The calls that ran. A case holds them against the headers. */
static char tried[256];

typedef struct {
    uint64_t now;
    uint64_t reads;
    uint64_t told;
    uint64_t from;
    bool rises;
} clock_run_t;

static clock_run_t clock_run;

/* Each read after the first one gives an earlier time, or a later one. */
static uint64_t read_time(void *ud)
{
    clock_run_t *c = ud;

    c->reads++;
    return (c->now += c->rises ? 1000 : -1000ull);
}

/* Adds the reads that a line of the clock tells. */
static void add_told(const bridge_record_t *r)
{
    static const char LINE[] = "the clock of the host went back";
    unsigned long long n[2] = {};
    char text[256];

    snprintf(text, sizeof(text), "%.*s", (int)r->len, r->text);
    if (strncmp(text, LINE, sizeof(LINE) - 1))
        return;
    if (!sscanf(text + sizeof(LINE) - 1, ": %llu", &n[0]))
        (void)sscanf(text + sizeof(LINE) - 1, " on %llu reads, so Bridge "
            "kept its last time, and %llu more", &n[0], &n[1]);
    clock_run.told += n[0] + n[1];
}

/* Adds a call at the place that makes it. */
static void note(const char *name, size_t len)
{
    const size_t end = strlen(tried);
    char word[64];

    snprintf(word, sizeof(word), " %.*s ", (int)len, name);
    if (!strstr(tried, word) && end + len + 2 < sizeof(tried))
        snprintf(tried + end, sizeof(tried) - end, "%s%.*s ", end ? "" : " ",
            (int)len, name);
}

static void hear(void *ud, const bridge_record_t *r)
{
    static const char TRIED[] = "tried ";
    const size_t head = sizeof(TRIED) - 1;

    rules_hear(ud, r);
    add_told(r);
    if (r->len > head && !memcmp(r->text, TRIED, head))
        note(r->text + head, r->len - head);
}

static void set(host_t *h)
{
    clock_run = (clock_run_t){ .now = 1ull << 40, .rises = clock_run.rises };
    h->sink = hear;
    h->cfg.clock = read_time;
    h->cfg.clock_ud = &clock_run;
    h->cfg.failure_gap = 1000;
    h->cfg.budget.entities = ENTITIES;
    h->cfg.budget.sparse_sets = 4;
    h->cfg.budget.direct_indexed = 4;
    h->cfg.budget.references = 1024;
}

static bool load(rules_world_t *s, uint64_t seed, int64_t twin)
{
    rules_rng_t r = { seed * 0x9e3779b97f4a7c15ull };
    bridge_setting_t given[2] = { { .key = "twin", .kind = BRIDGE_INT,
        .v = { .i = twin } }, { .key = "seed", .kind = BRIDGE_INT,
        .v = { .i = rules_below(&r, 1000) } } };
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
** Gives the section of the index, the tables, the rows, the cells, the references or the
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

    note("bridge_write", 12);
    for (uint32_t i = 0; i < 4; i++) {
        rules_forget();
        if (!bridge_write(s->h.w, ME, &e[i], 1) || !*rules_last_say())
            return ("bridge_write");
    }
    note("bridge_read_value", 17);
    if (bridge_read_value(s->h.w, id, s->types[RULES_POS],
        (bridge_buffer_t){}) != BRIDGE_READ_DEAD)
        return ("bridge_read_value");
    note("bridge_read_list", 16);
    if (bridge_read_list(s->h.w, (bridge_list_ref_t){ id, bag, 0 }, &items,
        &room) >= 0)
        return ("bridge_read_list");
    note("bridge_spawn_at", 15);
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

/*
** The first read of a clock can go back from nothing. Each other one is told.
** A clock that rises goes back only from the end of the world on.
*/
static bool tells_clock(rules_try_t *t)
{
    const uint64_t back = clock_run.reads > clock_run.from
        ? clock_run.reads - clock_run.from : 0;

    if (clock_run.told == back)
        return (true);
    snprintf(t->why, sizeof(t->why), "the clock went back on %llu reads, "
        "and the lines tell %llu", (unsigned long long)back,
        (unsigned long long)clock_run.told);
    return (false);
}

/* The first line comes at the end of a batch, and not at the end of the world. */
static bool tells_early(rules_try_t *t)
{
    if (clock_run.rises || clock_run.reads < 2 || clock_run.told)
        return (true);
    snprintf(t->why, sizeof(t->why), "the clock went back on %llu reads, and "
        "no batch tells it", (unsigned long long)clock_run.reads - 1u);
    return (false);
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
    ok = ok && tells_early(t) && host_keeps(&s, t);
    clock_run.from = clock_run.rises ? clock_run.reads : 1;
    clock_run.rises = false;
    if (s.h.w)
        rules_close(&s, t);
    return (ok && tells_clock(t));
}

/*
** The line of the clock takes the time that Bridge read last, and reads the
** clock no more: docs/intern/bridge/bridge_clock.c.md. So the same work reads a
** clock that rises as often as one that falls.
*/
static bool reads_once(rules_try_t *t, int64_t twin, rules_bytes_t *b)
{
    const uint64_t fell = clock_run.reads;
    bool ok;

    clock_run.rises = true;
    ok = run(t, twin, b);
    clock_run.rises = false;
    if (ok && clock_run.reads != fell)
        snprintf(t->why, sizeof(t->why), "a clock that falls is read %llu "
            "times, and one that rises %llu times", (unsigned long long)fell,
            (unsigned long long)clock_run.reads);
    return (ok && clock_run.reads == fell);
}

/*
** An id of a module or a host can name no live entity: a dead one, another
** generation, or an index past the world. Each call that takes an id then
** does what docs/extern/bridge_abi.h.md says of a dead id. So the world is
** the same as its twin, whose module does that in place of the call.
** The clock of the host goes back at each read, also at the last call of the
** module, in its shutdown. The lines tell each of these reads, and add none.
*/
bool rules_stray(rules_try_t *t)
{
    static rules_bytes_t b[3][FRAMES];
    const bool live = t->flag && !strcmp(t->flag, "live");
    bool ok;

    inputs_run_once(true);
    memset(b, 0, sizeof(b));
    ok = run(t, live ? 2 : 0, b[0]) && reads_once(t, live ? 2 : 0, b[2])
        && run(t, 1, b[1]);
    for (uint32_t i = 0; ok && i < FRAMES; i++) {
        ok = !find_other(b[0][i], b[1][i], 2);
        if (!ok)
            snprintf(t->why, sizeof(t->why), "the call %u of the module "
                "with the stray id %u did not act as for a dead id", i % 7,
                i / 7);
    }
    for (uint32_t i = 0; i < 3 * FRAMES; i++)
        free(b[i / FRAMES][i % FRAMES].at);
    if (t->seed == t->first)
        printf("stray: tried%s\n", tried);
    return (ok);
}
