/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "rules_area_world.h"
#include "rules_plan.h"
#include "rules_spoiled.h"

constexpr uint32_t STEPS = 3;
constexpr uint32_t UNNAMED = 2;
constexpr uint32_t FILLED = 64;

/* The place of the module with slices: refused_open loads 3 before it. */
constexpr uint32_t SPLIT_AT = 3;

static const char DRIFT[] = "drift:drift@0.1.0";

/* The libraries stay open, since each world that is used loads them again. */
constexpr uint32_t HELD = 8;

static const char *const HOLDS[HELD] = { "shown", "queued", "refuser-a",
    "refuser-b", "sliced-keep", "drift-refs", "drift-lists-bag", "beats" };

/* Holds each library, or lets each one go. */
static void hold_libraries(bool hold)
{
    static void *held[HELD];
    bridge_artifact_t a;

    for (uint32_t i = 0; i < HELD; i++) {
        host_drop_library(held[i]);
        held[i] = nullptr;
        if (!hold)
            continue;
        host_name_module(&a, HOLDS[i]);
        held[i] = host_hold_library(a.bytes);
    }
}

/*
** Loads 300 entities with references, or with lists and a singleton. A
** second module writes its share in each phase. The share of the first one is
** used to the end of a chunk.
*/
bool spoil_load_drift(rules_world_t *s, uint64_t seed)
{
    static const uint8_t CHUNK[64];
    rules_rng_t r = { seed ^ 0xbf58476d1ce4e5b9ull };
    bridge_artifact_t a;
    bridge_artifact_t b;

    host_state_guarded(&a, DRIFT, rules_below(&r, 2) ? "drift-refs"
        : "drift-lists-bag");
    a.cfg.spawns = 150;
    a.cfg.changes = 1 << 18;
    a.cfg.persistent = 1 << 16;
    host_state_guarded(&b, "beats:beats@0.1.0", "beats");
    b.cfg.persistent = 1024;
    return (!bridge_load(s->h.w, &a) && !bridge_load(s->h.w, &b)
        && bridge_alloc(s->h.w, DRIFT, CHUNK, sizeof(CHUNK)) > 0);
}

/*
** Writes or takes a type of 1 entity of the module, so that its part is
** short. A block of a list that went is dying until the next barrier. The
** value of a Link is a reference to the last entity of the table, but for 1 row
** whose Link names nothing.
*/
void spoil_write_one(rules_world_t *s, const char *name, uint32_t row,
    enum bridge_edit_kind kind)
{
    uint64_t value[2] = {};
    const uint32_t type = plan_find_type(s->h.w, name);
    static bridge_table_row_t rows[REFUSED_TABLES];
    int n = bridge_list_tables(s->h.w, rows, REFUSED_TABLES);
    bridge_edit_t e = { kind, type, 0, value };

    for (int i = 0; type != BRIDGE_NO_SLOT && i < n; i++)
        if (rows[i].rows > row && bridge_read_value(s->h.w, rows[i].ids[row],
            type, (bridge_buffer_t){}) == 1) {
            e.id = rows[i].ids[row];
            if (!strcmp(name, "drift:Link") && row != UNNAMED)
                value[0] = rows[i].ids[rows[i].rows - 1];
            (void)bridge_write(s->h.w, DRIFT, &e, 1);
            return;
        }
}

/*
** Gives each 1 and each 2 of 4 types to an entity, and destroys them all. So
** storage keeps empty tables, and more than 1 has as many types.
*/
static void leave_empty(rules_world_t *s)
{
    static const uint32_t TYPES[4] = { RULES_POS, RULES_MARK, RULES_LIT,
        RULES_ZONE };
    bridge_edit_t e[16];
    uint64_t ids[10];
    uint32_t n = 0;
    uint32_t k = 0;

    rules_find_types(s);
    if (bridge_spawn(s->h.w, REFUSED_ME, ids, 10))
        return;
    for (uint32_t i = 0; i < 4; i++)
        for (uint32_t j = i; j < 4; j++, k++) {
            e[n++] = (bridge_edit_t){ BRIDGE_EDIT_ATTACH, s->types[TYPES[i]],
                ids[k], nullptr };
            if (j > i)
                e[n++] = (bridge_edit_t){ BRIDGE_EDIT_ATTACH,
                    s->types[TYPES[j]], ids[k], nullptr };
        }
    (void)bridge_write(s->h.w, REFUSED_ME, e, n);
    for (k = 0; k < 10; k++)
        e[k] = (bridge_edit_t){ BRIDGE_EDIT_DESTROY, 0, ids[k], nullptr };
    (void)bridge_write(s->h.w, REFUSED_ME, e, 10);
}

/*
** The server does its valid work, then runs 1 phase of 2. A phase has 1
** barrier, so the changes of an observer wait in the queues of its image. A
** quiet step loads and allocates nothing, so each section of the delta comes
** in parts.
*/
static void advance(refused_t *x, uint32_t step, bool quiet)
{
    if (!quiet)
        refused_step(x, 6 * step + 1);
    spoil_write_one(&x->s, "drift:Link", step, BRIDGE_EDIT_ATTACH);
    spoil_write_one(&x->s, "drift:Spot", step, BRIDGE_EDIT_ATTACH);
    if (step == 2 * STEPS - 1)
        spoil_write_one(&x->s, "drift:Link", 0, BRIDGE_EDIT_DETACH);
    rules_frame(&x->s);
    leave_empty(&x->s);
    (void)bridge_run_phase(x->s.h.w, "update");
}

typedef struct {
    uint32_t images[2];
    uint32_t deltas[2];
    uint32_t used;
    bool facts[2][SPOIL_FACTS];
    uint32_t missed[2];
    uint32_t types;
} spoil_seen_t;

static spoil_seen_t seen;

/* The room for the image that the world has after each trial. */
static uint8_t *room;

/* The base has no module with slices. */
static bool unsliced;

static bool fail(rules_try_t *t, const char *what, const spoil_t *p)
{
    char was[256];

    snprintf(was, sizeof(was), "%s", t->why);
    snprintf(t->why, sizeof(t->why), "%s, by %s of the %s in section %u at "
        "%u, value %u: %s", what, spoil_name(p), p->image ? "image" : "delta",
        p->section + 1, p->word, (uint32_t)p->value, was);
    return (false);
}

/*
** Loads each module again, in the order of the base. So each type has the id
** that it had.
*/
static bool load_again(refused_t *x, uint64_t seed, bool gone)
{
    return (!rules_load_shown(&x->s) && refused_load(x)
        && spoil_load_drift(&x->s, seed)
        && (!gone || !bridge_unload(x->s.h.w, "sliced:sliced@0.1.0")));
}

/*
** A delta states the checksum of its end, so a spoiled one that applies gives
** that state. A spoiled image can state another world. That world is valid:
** it takes its own image, and it runs.
*/
static bool judge_applied(refused_t *x, const rules_bytes_t *b,
    const spoil_t *p, rules_bytes_t bad, rules_try_t *t)
{
    bridge_world_t *w = x->s.h.w;
    rules_bytes_t own = rules_take(w, -1);
    bool ok = own.len > 0 && rules_same(p->image ? bad : b[2], own, t,
        "after it") && !bridge_apply_image(w, own.at, (uint64_t)own.len);

    free(own.at);
    t->merged++;
    (p->image ? seen.images : seen.deltas)[1]++;
    if (!ok)
        return (fail(t, "the world that took it is not valid", p));
    if (p->image) {
        seen.used++;
        ok = p->section != SPOIL_CHANGES || spoil_find_work(w, bad, t);
        ok = spoil_use_world(x, t) && ok;
        if (!load_again(x, t->seed, unsliced) && ok)
            ok = kept_fail(t, "its modules do not load again: %.300s",
                rules_last_say());
        if (!ok)
            return (fail(t, "the world that took it does not work", p));
    }
    if (bridge_apply_image(w, b[0].at, (uint64_t)b[0].len)) {
        snprintf(t->why, sizeof(t->why), "%.300s", rules_last_say());
        return (fail(t, "the world that took it refuses the base", p));
    }
    ok = rules_has(w, b[0], room, t, "after the base again");
    return (ok || fail(t, "the base does not give the world back", p));
}

static bool judge(refused_t *x, const spoil_t *p, const rules_bytes_t *b,
    rules_bytes_t bad, rules_try_t *t)
{
    bridge_world_t *w = x->s.h.w;
    bridge_budget_t use[4] = {};
    int got;
    bool ok;

    refused_forget(x);
    (void)bridge_usage(w, &use[0], &use[1]);
    got = bridge_apply_image(w, bad.at, (uint64_t)bad.len);
    if (got == 0 && p->wrong)
        return (fail(t, "the world takes a wrong fact", p));
    if (got == 0)
        return (judge_applied(x, b, p, bad, t));
    if (t->flag && !strcmp(t->flag, "tick"))
        rules_frame(&x->s);
    ok = got == 1 && rules_has(w, b[0], room, t, "after it");
    t->refused++;
    (p->image ? seen.images : seen.deltas)[0]++;
    if (!ok)
        return (fail(t, "the refused bytes changed the world", p));
    (void)bridge_usage(w, &use[2], &use[3]);
    if (memcmp(use, use + 2, 2 * sizeof(*use)))
        return (fail(t, "the refused bytes changed the use or its peaks",
            p));
    if (p->text && !strstr(x->heard, p->text))
        return (fail(t, "it was refused with the text of another check", p));
    return (x->heard[0] || fail(t, "it was refused with no text", p));
}

/*
** The entities that fill the last page of the entity index: the free ones go
** first, and then the index grows.
*/
static uint32_t count_missing(const refused_t *x)
{
    rules_bytes_t b = rules_take(x->s.h.w, -1);
    uint64_t len;
    const uint32_t *index = b.at ? spoil_body(b, 2, &len) : nullptr;
    const uint32_t high = index ? index[0] : 0;
    uint32_t n = (64u - high % 64u) % 64u;

    for (uint32_t e = n ? index[1] : 0; e; e = index[3 + 3ull * e])
        n++;
    free(b.at);
    return (n);
}

/*
** Spawns until the entity index ends at the end of a page of the delta. The
** module takes new ids for those that it gave at each write.
*/
static bool fill_page(refused_t *x)
{
    static uint64_t ids[FILLED];
    bridge_edit_t e = { .kind = BRIDGE_EDIT_ATTACH };
    uint32_t n = count_missing(x);
    bool ok = true;

    rules_find_types(&x->s);
    e.type = x->s.types[RULES_POS];
    for (uint32_t i = 0; ok && n && i < FILLED; i++) {
        n = n < FILLED ? n : FILLED;
        ok = !bridge_spawn(x->s.h.w, REFUSED_ME, ids, n);
        e.id = ids[0];
        ok = ok && !bridge_write(x->s.h.w, REFUSED_ME, &e, 1);
        n = count_missing(x);
    }
    e.kind = BRIDGE_EDIT_DESTROY;
    return (ok && !n && (!e.id || !bridge_write(x->s.h.w, REFUSED_ME, &e, 1)));
}

/* An entity with a cell of shown:Cell, or 0. */
static uint64_t find_given(const refused_t *x)
{
    static bridge_table_row_t rows[REFUSED_TABLES];
    bridge_world_t *w = x->s.h.w;
    const uint32_t type = x->s.types[RULES_CELL];
    const int n = bridge_list_tables(w, rows, REFUSED_TABLES);

    for (int i = 0; i < n; i++)
        for (uint32_t k = 0; k < rows[i].rows; k++)
            if (bridge_read_value(w, rows[i].ids[k], type,
                (bridge_buffer_t){}) == 1)
                return (rows[i].ids[k]);
    return (0);
}

/*
** Finds the bits of shown:Cell by a write that takes 1 cell. The write before
** it applies the changes that wait.
*/
static void mark(refused_t *x, spoil_marks_t *m)
{
    bridge_world_t *w = x->s.h.w;
    bridge_edit_t e = { BRIDGE_EDIT_DETACH, 0, 0, nullptr };
    rules_bytes_t was;
    rules_bytes_t now;

    m->columns = (uint32_t)x->s.h.cfg.budget.columns;
    m->types = x->s.h.cfg.budget.types;
    rules_find_types(&x->s);
    e.id = find_given(x);
    e.type = x->s.types[RULES_MARK];
    (void)bridge_write(w, REFUSED_ME, &e, 1);
    was = rules_take(w, -1);
    e.type = x->s.types[RULES_CELL];
    (void)bridge_write(w, REFUSED_ME, &e, 1);
    now = rules_take(w, -1);
    spoil_mark(was, now, (uint32_t)e.id, m);
    free(was.at);
    free(now.at);
}

/* Each wrong fact is refused with the text of its check, or it is taken. */
static bool try_facts(refused_t *x, const rules_bytes_t *b, rules_try_t *t,
    const spoil_marks_t *m, bool image)
{
    spoil_t p = { .image = image, .how = SPOIL_RECORD };
    const uint32_t *applied = image ? seen.images : seen.deltas;
    const char *text = "";
    rules_bytes_t bad;
    rules_bytes_t guarded;
    uint64_t taken;
    bool ok = true;

    seen.missed[image] = 0;
    for (uint32_t i = 0; ok && text; i++) {
        if (i == SPOIL_FACTS)
            return (kept_fail(t, "there are more than %u facts", i));
        text = image ? spoil_fact(i, b[2], m, &bad)
            : spoil_delta_fact(i, b, &bad);
        guarded = text && text[0] ? rules_guard(bad.at, bad.len)
            : (rules_bytes_t){};
        free(bad.at);
        seen.missed[image] += text && !text[0] && !seen.facts[image][i];
        if (!text || !text[0])
            continue;
        taken = applied[1];
        p.wrong = strcmp(text, SPOIL_TAKEN) != 0;
        ok = guarded.at && judge(x, &p, b, guarded, t);
        taken = applied[1] - taken;
        rules_unguard(guarded);
        if (ok && (strcmp(text, SPOIL_TAKEN) ? !strstr(x->heard, text)
            : !taken)) {
            snprintf(t->why, sizeof(t->why), "the fact %u of the %s is not "
                "answered with '%s': %.200s", i, image ? "image" : "delta",
                text, x->heard);
            return (false);
        }
        seen.facts[image][i] = true;
    }
    return (ok);
}

/* The first queued attach gets each type, also those it may not write. */
static bool try_types(refused_t *x, const rules_bytes_t *b, rules_try_t *t)
{
    const spoil_t p = { .image = true, .section = SPOIL_CHANGES,
        .how = SPOIL_RECORD, .turn = 1 };
    rules_bytes_t bad;
    uint64_t at = 0;
    uint64_t len;
    bool ok = true;

    for (uint32_t i = 0; ok && i < SPOIL_TYPES; i++) {
        bad = rules_guard(b[2].at, b[2].len);
        len = rules_section(bad, SPOIL_CHANGES, &at);
        if (bad.at && spoil_queued_type(bad.at + at + 16, len, i))
            ok = judge(x, &p, b, bad, t);
        rules_unguard(bad);
    }
    return (ok);
}

/* The cells of the delta end before each of their 8 bytes. */
static bool try_cuts(refused_t *x, const rules_bytes_t *b, rules_try_t *t)
{
    const spoil_t p = { .how = SPOIL_SHORT, .section = SPOIL_CELLS };
    rules_bytes_t bad = { calloc(1, (size_t)b[1].len), 0 };
    rules_bytes_t guarded;
    uint64_t len = 8;
    bool ok = bad.at != nullptr;

    for (uint64_t i = 0; ok && i < len / 8u; i++) {
        bad.len = b[1].len;
        memcpy(bad.at, b[1].at, (size_t)bad.len);
        uint32_t *at = spoil_body(bad, SPOIL_CELLS, &len);

        spoil_end(&bad, at, len, 2 * i);
        guarded = rules_guard(bad.at, bad.len);
        ok = guarded.at && judge(x, &p, b, guarded, t);
        rules_unguard(guarded);
    }
    free(bad.at);
    return (ok);
}

/* Judges 1 fault. A word can already have the value that it gets. */
static bool try_fault(refused_t *x, const rules_bytes_t *b, rules_rng_t *r,
    spoil_t p, rules_try_t *t)
{
    const rules_bytes_t good = b[p.image ? 2 : 1];
    rules_bytes_t bad = spoil_make(good, r, &p);
    rules_bytes_t guarded = rules_guard(bad.at, bad.len);
    bool ok = guarded.at;

    if (ok && (bad.len != good.len || memcmp(bad.at, good.at,
        (size_t)good.len)))
        ok = judge(x, &p, b, guarded, t);
    free(bad.at);
    rules_unguard(guarded);
    return (ok);
}

/* The text for each other value of a word of the world that has 1 right one. */
static const char *get_text(const spoil_t *p)
{
    if (p->section == SPOIL_WORLD && p->word == 1)
        return ("its header holds other ticks than its world");
    if (p->section == SPOIL_WORLD && p->word == 5)
        return ("it holds another count of id ranges");
    return (nullptr);
}

/*
** Changes each word of the heads. 2 seeds in a row give each value to each
** word.
*/
static bool try_heads(refused_t *x, const rules_bytes_t *b, rules_rng_t *r,
    rules_try_t *t)
{
    static spoil_place_t heads[SPOIL_HEADS];
    const uint32_t n = spoil_find_heads(b[2], r, heads);
    spoil_t p = { .image = true, .how = SPOIL_HEAD };
    bool ok = true;

    for (uint32_t i = 0; ok && i < 4 * n; i++) {
        p.section = heads[i / 4].section;
        p.word = heads[i / 4].word;
        p.value = (enum spoil_value)(SPOIL_ZERO + i % 4);
        p.text = get_text(&p);
        p.wrong = p.text != nullptr;
        if ((i / 4 + i + t->seed) % 2 == 0)
            ok = try_fault(x, b, r, p, t);
    }
    return (ok);
}

/* Applies each spoiled delta or image to a world that holds the base. */
static bool try_each(refused_t *x, const rules_bytes_t *b, rules_try_t *t)
{
    spoil_marks_t m;
    rules_rng_t r = { t->seed ^ 0xc2b2ae3d27d4eb4full };
    const uint32_t first = rules_below(&r, 1 << 20);
    spoil_t p;
    bool ok;

    mark(x, &m);
    m.sliced = unsliced ? 0 : SPLIT_AT;
    ok = spoil_find_work(x->s.h.w, b[2], t)
        && spoil_find_work(x->s.h.w, b[0], t)
        && spoil_find_change(x->s.h.w, b[0], t)
        && (unsliced || spoil_find_slice(x->s.h.w, b[0], SPLIT_AT, t));
    if (ok && bridge_apply_image(x->s.h.w, b[0].at, (uint64_t)b[0].len))
        ok = kept_fail(t, "the world refuses its own base: %.300s",
            rules_last_say());
    ok = ok && try_facts(x, b, t, &m, true)
        && try_facts(x, b, t, &m, false) && try_cuts(x, b, t)
        && (t->seed % 8 != 1 || try_types(x, b, t));
    seen.types += ok && t->seed % 8 == 1;
    for (uint32_t i = 0; ok && i < SPOIL_TRIALS; i++) {
        p = spoil_pick(&r, first + i);
        ok = try_fault(x, b, &r, p, t);
    }
    return (ok && try_heads(x, b, &r, t));
}

/* As many new entities with no value as 2 words of the bits of a type hold. */
static bool spawn_bare(refused_t *x)
{
    uint64_t ids[128];

    return (!bridge_spawn(x->s.h.w, REFUSED_ME, ids, 128));
}

/*
** A delta or an image comes from outside, so no byte of it is trusted:
** docs/extern/bridge.h.md, *bridge_apply_image*. A spoiled one is refused
** with a text and the world keeps its image, or it gives a valid world. After
** all of them, the good delta still gives the image of the server.
*/
bool rules_spoiled(rules_try_t *t)
{
    static refused_t x;
    rules_bytes_t b[4] = {};
    bool ok;

    hold_libraries(true);
    ok = refused_open(&x, t->seed, REFUSED_WIDE)
        && spoil_load_drift(&x.s, t->seed);
    unsliced = t->seed % 4 != 2;
    /* It judges the marks of the rows, which an apply drops. */
    inputs_stay();
    if (!ok) {
        snprintf(t->why, sizeof(t->why), "no world: %.300s",
            rules_last_say());
        refused_close(&x);
        hold_libraries(false);
        return (false);
    }
    for (uint32_t i = 0; i < STEPS; i++)
        advance(&x, i, false);
    if (unsliced)
        (void)bridge_unload(x.s.h.w, "sliced:sliced@0.1.0");
    b[0] = rules_take(x.s.h.w, -1);
    room = malloc(b[0].len > 0 ? (size_t)b[0].len : 1);
    ok = room != nullptr;
    x.s.since = (uint32_t)bridge_read_tick(x.s.h.w);
    ok = ok && spawn_bare(&x);
    for (uint32_t i = 0; ok && i < STEPS; i++)
        advance(&x, STEPS + i, unsliced);
    if (ok && t->seed % 4 == 1 && !fill_page(&x))
        ok = kept_fail(t, "no full page of the index: %.300s",
            rules_last_say());
    spoil_write_one(&x.s, "drift:Load", 0, BRIDGE_EDIT_DETACH);
    b[1] = rules_take(x.s.h.w, x.s.since);
    b[2] = rules_take(x.s.h.w, -1);
    ok = ok && try_each(&x, b, t) && rules_join(&x.s, b[1], t);
    b[3] = rules_take(x.s.h.w, -1);
    ok = ok && rules_same(b[2], b[3], t, "after the good delta");
    refused_close(&x);
    hold_libraries(false);
    free(room);
    for (uint32_t i = 0; i < 4; i++)
        free(b[i].at);
    rules_need("an image that is refused", seen.images[0]);
    rules_need("an image that is taken", seen.images[1]);
    rules_need("a delta that is refused", seen.deltas[0]);
    rules_need("a delta that is taken", seen.deltas[1]);
    rules_need("a world that is used after a spoiled image", seen.used);
    rules_need("a queued attach of each type", seen.types);
    rules_need("each fact of an image", !seen.missed[1]);
    rules_need("each fact of a delta", !seen.missed[0]);
    return (ok);
}
