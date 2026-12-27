/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>

#include "played.h"
#include "rules_kept.h"
#include "rules_spoiled.h"

constexpr uint32_t ROOM_TYPES = 3;
constexpr uint32_t ROOM_IDS = 48;
constexpr uint32_t ROOM_WORLDS = 16;
constexpr uint32_t ROOM_FRAMES = 6;
constexpr uint32_t ROOM_CLONES = 12;
constexpr uint32_t ROOM_REFS = 60;
constexpr uint32_t ROOM_OLD = 8;
constexpr uint32_t ROOM_LISTS = 4;
constexpr uint32_t ROOM_BLOCK = 16;

static const char ME[] = "pa:one@0.1.0";
static const char *const NAMES[ROOM_TYPES] = { "pa:Row", "pa:Near",
    "pa:Far" };

typedef struct {
    plan_world_t w;
    uint32_t words[ROOM_TYPES];
    uint32_t wants[ROOM_IDS];
    uint32_t types[ROOM_TYPES];
    uint64_t ids[ROOM_IDS];
    bool clones;
    bool lists;
    uint32_t refs;
    uint32_t heap;
} room_world_t;

static uint32_t left;
static uint32_t placed;
static uint32_t uncloned;
static uint32_t unlinked;
static uint32_t unsized;
static uint32_t unheaped;
static uint32_t kept;

static void set_refs(host_t *h, void *ud)
{
    const room_world_t *s = ud;

    h->cfg.budget.references = s->refs ? s->refs : BRIDGE_NONE;
    if (s->heap)
        h->cfg.budget.heap = s->heap;
}

/*
** A system makes 1 entity with 16 bytes, or with references to itself, then
** 12 clones of it in a frame.
*/
static void state_clones(plan_t *p, bool refs)
{
    char line[PLAN_LINE] = "";

    for (uint32_t i = 0; i < ROOM_CLONES; i++)
        snprintf(line + strlen(line), 16, "%s%u,1,1,1", i ? "," : "",
            (uint32_t)PLAYED_CLONE);
    if (refs)
        plan_add(p, "t %u 1 24 8 %s { uint32_t a; bridge_ref_clear_t b[2]; }",
            1 + 128 * 5, NAMES[0]);
    else
        plan_add(p, "t %u 1 16 8 %s { uint64_t a; uint8_t b; }",
            1 + 128 * 2, NAMES[0]);
    plan_add(p, "a 1 0");
    plan_add(p, "c 0 1 %u,0,0,1,%u,1,0,1", (uint32_t)PLAYED_SPAWN,
        (uint32_t)PLAYED_ATTACH);
    for (uint32_t i = 2; i <= ROOM_FRAMES; i++)
        plan_add(p, "c 0 %u %s", i, line);
}

/*
** A system makes 4 entities in each frame, gives each one a list, and resizes
** it. An entity that has no room has 2 changes that are not applied.
*/
static void state_lists(plan_t *p)
{
    char line[PLAN_LINE];
    uint32_t turn = 0;
    int len;

    plan_add(p, "t %u 1 16 8 %s { uint64_t a; bridge_text_t t; }",
        1 + 128 * 6, NAMES[0]);
    plan_add(p, "a 1 0");
    for (uint32_t i = 1; i <= ROOM_FRAMES; i++) {
        len = 0;
        for (uint32_t k = 0; k < ROOM_LISTS; k++) {
            turn++;
            len += snprintf(line + len, sizeof(line) - (size_t)len,
                "%s%u,0,0,1,%u,%u,0,1,%u,%u,0,3", k ? "," : "",
                (uint32_t)PLAYED_SPAWN, (uint32_t)PLAYED_ATTACH, turn,
                (uint32_t)PLAYED_RESIZE, turn);
        }
        plan_add(p, "c 0 %u %s", i, line);
    }
}

/* How many changes the records say that the barrier did not apply. */
static uint32_t read_unapplied(void)
{
    static const char KEY[] = "Not applied, of the changes it asked: ";
    const char *at;
    uint32_t sum = 0;
    uint32_t n;

    for (uint32_t k = 0; k < plan_heard.count && k < PLAN_HEARD; k++) {
        at = strstr(plan_heard.r[k].text, KEY);
        sum += at && sscanf(at + sizeof(KEY) - 1, "%u", &n) == 1 ? n : 0;
    }
    return (sum);
}

/* A world of 1 table type and 2 sparse sets, with that much of columns. */
static bool open_with(room_world_t *s, uint64_t columns)
{
    plan_t p = {};
    plan_module_t m = { .identity = ME, .file = "planned",
        .failures = BRIDGE_NO_LIMIT };

    s->w = (plan_world_t){ .columns = columns, .sets = 2, .set = set_refs,
        .ud = s };
    if (s->lists)
        state_lists(&p);
    else if (s->clones)
        state_clones(&p, s->refs != 0);
    for (uint32_t k = 0; !s->clones && !s->lists && k < ROOM_TYPES; k++)
        plan_add(&p, "t 1 %u %u 4 %s { uint32_t v[%u]; }", k ? 2 : 1,
            4 * s->words[k], NAMES[k], s->words[k]);
    if (!plan_open(&s->w) && !plan_load(&s->w, &p, &m)
        && !bridge_spawn(s->w.h.w, ME, s->ids, ROOM_IDS))
        return (true);
    plan_close(&s->w);
    return (false);
}

/* The least columns with which the world opens, near enough. */
static uint64_t find_least(room_world_t *s)
{
    uint64_t low = 0;
    uint64_t high = 1 << 20;
    uint64_t mid;

    while (high - low > 64) {
        mid = low + (high - low) / 2u;
        if (open_with(s, mid)) {
            plan_close(&s->w);
            high = mid;
        } else {
            low = mid;
        }
    }
    return (high);
}

/* Attaches to entity i each type that it wants, in the edits from e. */
static uint32_t ask(const room_world_t *s, uint32_t i, bridge_edit_t *e)
{
    static const uint32_t zero[16];
    uint32_t n = 0;

    for (uint32_t k = 0; k < ROOM_TYPES; k++)
        if (s->wants[i] >> k & 1)
            e[n++] = (bridge_edit_t){ BRIDGE_EDIT_ATTACH, s->types[k],
                s->ids[i], zero };
    return (n);
}

static uint32_t read_carried(const room_world_t *s, uint32_t i)
{
    uint32_t has = 0;

    for (uint32_t k = 0; k < ROOM_TYPES; k++)
        if (bridge_read_value(s->w.h.w, s->ids[i], s->types[k],
            (bridge_buffer_t){}) % 3 != 0)
            has |= 1u << k;
    return (has);
}

/* Entity i has all that it wants, or nothing and no room for it alone. */
static bool check_one(room_world_t *s, uint32_t i, rules_try_t *t)
{
    bridge_edit_t e[ROOM_TYPES];
    uint32_t has = read_carried(s, i);

    if (has == s->wants[i]) {
        placed++;
        return (true);
    }
    left++;
    if (has)
        snprintf(t->why, sizeof(t->why), "entity %u wants the types %x and "
            "has %x of them", i, s->wants[i], has);
    (void)bridge_write(s->w.h.w, ME, e, ask(s, i, e));
    if (!has && read_carried(s, i))
        snprintf(t->why, sizeof(t->why), "the write left entity %u, which "
            "wants the types %x, for want of room, and it fits right after",
            i, s->wants[i]);
    return (!t->why[0]);
}

/*
** Gives the last ids of the world back, until new ones take their places. The
** edits of the old ids name no entity, so no budget counts them.
*/
static bool renew(room_world_t *s, bridge_edit_t *e)
{
    static const uint32_t zero[16];
    uint64_t *last = s->ids + ROOM_IDS - ROOM_OLD;
    bridge_edit_t gone[ROOM_OLD] = {};
    bool taken = false;

    for (uint32_t i = 0; i < ROOM_OLD; i++)
        e[i] = (bridge_edit_t){ BRIDGE_EDIT_ATTACH, s->types[i % ROOM_TYPES],
            last[i], zero };
    for (uint32_t k = 0; !taken && k < ROOM_IDS; k++) {
        for (uint32_t i = 0; i < ROOM_OLD; i++)
            gone[i] = (bridge_edit_t){ .kind = BRIDGE_EDIT_DESTROY,
                .id = last[i] };
        if (bridge_write(s->w.h.w, ME, gone, ROOM_OLD)
            || bridge_spawn(s->w.h.w, ME, last, ROOM_OLD))
            return (false);
        for (uint32_t i = 0; i < ROOM_OLD * ROOM_OLD; i++)
            taken = taken || (uint32_t)last[i / ROOM_OLD]
                == (uint32_t)e[i % ROOM_OLD].id;
    }
    return (taken);
}

/*
** Each entity gets a new value of what it has, and a type more, in 1 write. One
** that has no room for that type stays as it was, with its old values.
*/
static bool judge_values(const room_world_t *s, rules_try_t *t)
{
    static const uint32_t ones[16] = { 1 };
    static bridge_edit_t e[ROOM_IDS * ROOM_TYPES];
    uint32_t had[ROOM_IDS];
    uint32_t n = 0;
    uint32_t v[16];

    for (uint32_t i = 0; i < ROOM_IDS; i++) {
        had[i] = read_carried(s, i);
        for (uint32_t k = 0; had[i] && k < ROOM_TYPES; k++)
            e[n++] = (bridge_edit_t){ BRIDGE_EDIT_ATTACH, s->types[k],
                s->ids[i], ones };
    }
    (void)bridge_write(s->w.h.w, ME, e, n);
    for (uint32_t i = 0; i < ROOM_IDS * ROOM_TYPES; i++) {
        const uint32_t was = had[i / ROOM_TYPES];
        const uint32_t is = read_carried(s, i / ROOM_TYPES);
        const uint32_t k = i % ROOM_TYPES;

        if (!(is >> k & 1))
            continue;
        (void)bridge_read_value(s->w.h.w, s->ids[i / ROOM_TYPES], s->types[k],
            (bridge_buffer_t){ v, sizeof(v) });
        kept += is == was && was != 7;
        if (v[0] != (is != was || was == 7))
            return (kept_fail(t, "entity %u had the types %x and has %x, and "
                "its value is %u", i / ROOM_TYPES, was, is, v[0]));
    }
    return (true);
}

static bool run_trial(room_world_t *s, rules_rng_t *r, rules_try_t *t)
{
    static bridge_edit_t e[ROOM_IDS * ROOM_TYPES + ROOM_OLD];
    uint32_t n = ROOM_OLD;
    uint32_t told;
    bool ok = true;

    for (uint32_t k = 0; k < ROOM_TYPES; k++)
        s->types[k] = plan_find_type(s->w.h.w, NAMES[k]);
    ok = renew(s, e) || kept_fail(t, "no new ids: %s", plan_heard.error);
    for (uint32_t i = 0; i < ROOM_IDS; i++) {
        s->wants[i] = i < ROOM_TYPES ? 1u << i : 1 + rules_below(r, 7);
        n += ask(s, i, e + n);
    }
    plan_forget();
    (void)bridge_write(s->w.h.w, ME, e, n);
    told = read_unapplied();
    for (uint32_t i = 0; ok && i < ROOM_IDS; i++) {
        told -= read_carried(s, i) ? 0 : ask(s, i, e);
        ok = check_one(s, i, t);
    }
    if (ok && told) {
        snprintf(t->why, sizeof(t->why), "the record counts %d edits more "
            "than those of the entities that the write left", (int)told);
        ok = false;
    }
    ok = ok && judge_values(s, t);
    if (ok && bridge_spawn(s->w.h.w, ME, s->ids, 1)) {
        snprintf(t->why, sizeof(t->why), "the module does not run: %s",
            plan_heard.error);
        ok = false;
    }
    return (ok);
}

/* A clone that the write left has no room: a row of its type has none too. */
static bool has_none(const room_world_t *s, rules_try_t *t)
{
    static const uint32_t zero[16];
    const uint32_t type = plan_find_type(s->w.h.w, NAMES[0]);
    const bridge_edit_t e = { BRIDGE_EDIT_ATTACH, type, s->ids[0], zero };

    (void)bridge_write(s->w.h.w, ME, &e, 1);
    return (bridge_read_value(s->w.h.w, s->ids[0], type, (bridge_buffer_t){})
        % 3 == 0 || kept_fail(t, "clones are left for want of room, and a "
        "row of their type fits right after"));
}

/* The clones of a frame are there, or the record counts them. */
static bool run_clones(room_world_t *s, rules_rng_t *r, rules_try_t *t)
{
    static const char TEXT[] = "[budget] references of";
    bridge_table_row_t rows[4];
    uint32_t want = 1;

    s->clones = true;
    if (!open_with(s, s->refs ? 1 << 20 : find_least(s) + 24
        * rules_below(r, 60)))
        return (s->clones = false, s->refs == 0);
    for (uint32_t i = 1; !t->why[0] && i <= ROOM_FRAMES; i++) {
        uint32_t has = 0;

        plan_forget();
        (void)bridge_run_phase(s->w.h.w, "update");
        want -= i > 1 ? read_unapplied() : 0;
        want += i > 1 ? ROOM_CLONES : 0;
        uncloned += i > 1 && read_unapplied();
        if (s->refs && read_unapplied() && !strstr(plan_heard.error, TEXT))
            snprintf(t->why, sizeof(t->why), "clones are left for want of "
                "references, and the record says: %s", plan_heard.error);
        unlinked += s->refs && read_unapplied();
        for (int k = bridge_list_tables(s->w.h.w, rows, 4); k > 0; k--)
            has += rows[k - 1].rows;
        if (has != want)
            snprintf(t->why, sizeof(t->why), "frame %u: %u entities, and %u "
                "with the clones that the record does not count: %s", i, has,
                want, plan_heard.error);
        if (!t->why[0] && !s->refs && i > 1 && read_unapplied()
            && !has_none(s, t))
            break;
    }
    plan_close(&s->w);
    s->clones = false;
    return (!t->why[0]);
}

/* Each entity has its list, or the record counts its 2 changes. */
static bool run_lists(room_world_t *s, rules_rng_t *r, rules_try_t *t)
{
    bridge_table_row_t rows[4];
    uint32_t want = 0;
    uint32_t has;

    s->lists = true;
    if (!open_with(s, find_least(s) + 16 * rules_below(r, 24)))
        return (s->lists = false, true);
    for (uint32_t i = 1; !t->why[0] && i <= ROOM_FRAMES; i++) {
        plan_forget();
        (void)bridge_run_phase(s->w.h.w, "update");
        want += 2 * ROOM_LISTS - read_unapplied();
        unsized += read_unapplied() != 0;
        has = 0;
        for (int k = bridge_list_tables(s->w.h.w, rows, 4); k > 0; k--)
            has += 2 * rows[k - 1].rows;
        if (has != want)
            snprintf(t->why, sizeof(t->why), "frame %u: %u changes of lists "
                "are applied, and %u by the record: %s", i, has, want,
                plan_heard.error);
    }
    plan_close(&s->w);
    s->lists = false;
    return (!t->why[0]);
}

/*
** The attach of a list takes a block, and its resize another one. The first
** block is free again after the barrier. Gives the changes that get none.
*/
static uint32_t take_blocks(uint32_t *blocks)
{
    uint32_t lost = 0;
    uint32_t back = 0;

    for (uint32_t k = 0; k < ROOM_LISTS; k++) {
        const uint32_t takes = *blocks < 2 ? *blocks : 2;

        *blocks -= takes;
        lost += 2 - takes;
        back += takes == 2;
    }
    *blocks += back;
    return (lost);
}

/*
** The heap has a block for some of the lists. With none, an attach gives an
** empty list, and a resize changes nothing. The record counts both: *Lists* in
** docs/extern/bridge_abi.h.md.
*/
static bool run_heap(room_world_t *s, rules_rng_t *r, rules_try_t *t)
{
    uint32_t blocks = 1 + rules_below(r, ROOM_FRAMES * ROOM_LISTS - 1);
    uint32_t want;
    char text[64];
    uint32_t lost = 0;
    bool ok;

    s->lists = true;
    s->heap = blocks * ROOM_BLOCK;
    snprintf(text, sizeof(text), "[budget] heap of %u bytes is used up",
        s->heap);
    ok = open_with(s, 1 << 20) || kept_fail(t, "no world: %s",
        plan_heard.error);
    for (uint32_t i = 1; ok && i <= ROOM_FRAMES; i++) {
        plan_forget();
        want = take_blocks(&blocks);
        ok = (!bridge_run_phase(s->w.h.w, "update") && read_unapplied()
            == want && plan_said(text) == (want != 0)) || kept_fail(t,
            "frame %u: %u changes of lists get no block, and the record says: "
            "%s", i, want, plan_heard.error);
        lost += want;
    }
    plan_close(&s->w);
    unheaped += lost;
    s->lists = false;
    s->heap = 0;
    return (ok);
}

/*
** A barrier that has no room for all the rows of an entity leaves the entity
** as it was, and takes no room for it: docs/extern/bridge.h.md, *The tables
** of storage*. So no entity that a write left for want of room fits when the
** same edits of it come alone right after. The first 3 entities give each
** table of the write a row, so no empty table gives its room back. The record
** counts each change that the barrier did not apply, and a clone is 1.
*/
bool rules_room(rules_try_t *t)
{
    static room_world_t s;
    rules_rng_t r = { t->seed ^ 0x3c6ef372fe94f82bull };
    uint64_t least;
    uint32_t bytes;
    bool ok = true;

    for (uint32_t i = 0; ok && i < ROOM_WORLDS; i++) {
        bytes = 0;
        for (uint32_t k = 0; k < ROOM_TYPES; k++) {
            s.words[k] = 1 + rules_below(&r, 16);
            bytes += 4 * s.words[k] + 8;
        }
        least = i ? least : find_least(&s);
        if (!open_with(&s, least + rules_below(&r, bytes * ROOM_IDS / 2)))
            continue;
        ok = run_trial(&s, &r, t);
        plan_close(&s.w);
    }
    s.refs = 0;
    ok = ok && run_clones(&s, &r, t);
    s.refs = 2 + rules_below(&r, ROOM_REFS - 1);
    ok = ok && run_clones(&s, &r, t);
    s.refs = 0;
    ok = ok && run_lists(&s, &r, t) && run_heap(&s, &r, t)
        && room_left(t);
    rules_need("a list that the heap has no block for", unheaped);
    rules_need("a list that is left for want of room", unsized);
    rules_need("a clone that is left for want of a reference", unlinked);
    rules_need("a clone that is left for want of room", uncloned);
    rules_need("an entity that is placed", placed);
    rules_need("an entity that keeps its old value for want of room", kept);
    rules_need("an entity that is left for want of room", left);
    return (ok);
}
