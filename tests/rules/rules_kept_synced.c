/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdlib.h>
#include <string.h>

#include "rules_kept.h"
#include "rules_spoiled.h"

/*
** The slices of a split module share the slots of their module. The module
** finds types in its phases, and its slices run after that. In half of the
** worlds the image is from before the finds, so the module has fewer slots
** again. In half of them the module that declares the types unloads then. A
** change that waits in the queue of any slice gets the answer that it gets in
** the queue of the module: it is taken if init declared or found its type,
** and the module may write it, and no other type is taken, also not one that
** is gone: docs/intern/storage/storage_restore_change.c.md.
*/
constexpr uint32_t SYNCED_TYPES = 3;
constexpr uint32_t SYNCED_NONE = UINT32_MAX;
constexpr uint32_t SYNCED_DETACH = 3;

static const char FIRST[] = "pa:one@0.1.0";
static const char SECOND[] = "pb:two@0.1.0";
static const char *const NAMES[SYNCED_TYPES + 1] = { "pa:T0", "pa:T1",
    "pa:T2", "pb:N" };

typedef struct {
    plan_world_t w;
    uint32_t split;
    uint32_t early;
    uint32_t writes;
    uint32_t ids[SYNCED_TYPES + 1];
    bool old;
    bool goes;
} synced_t;

static bool open_world(synced_t *s)
{
    const plan_module_t a = { .identity = FIRST, .file = "planned" };
    const plan_module_t b = { .identity = SECOND, .file = "planned-two",
        .reads = NAMES, .read_count = SYNCED_TYPES, .grants = NAMES,
        .grant_count = s->writes, .split = (uint8_t)s->split,
        .guarded = true };
    plan_t p = {};
    bool ok;

    s->w = (plan_world_t){ .wide = true };
    for (uint32_t i = 0; i < SYNCED_TYPES; i++)
        plan_add(&p, "t 1 %u 4 4 %s { uint32_t v; }", 1 + i % 2, NAMES[i]);
    ok = !plan_open(&s->w) && !plan_load(&s->w, &p, &a);
    p = (plan_t){};
    plan_add(&p, "t 1 1 4 4 pb:N { uint32_t v; }");
    for (uint32_t i = 0; i < SYNCED_TYPES; i++)
        if (s->early >> i & 1)
            plan_add(&p, "f %s 0", NAMES[i]);
    plan_add(&p, "g %u pa:T 0 1", SYNCED_TYPES);
    plan_add(&p, "s update 0.1.1 - -");
    plan_add(&p, "k present %u 0.1.1 - 0", BRIDGE_RUN_SPLIT);
    return (ok && !plan_load(&s->w, &p, &b));
}

static bool run(synced_t *s, uint32_t rounds)
{
    bool ok = true;

    for (uint32_t i = 0; ok && i < rounds; i++)
        ok = !bridge_run_phase(s->w.h.w, "update")
            && !bridge_run_phase(s->w.h.w, "present");
    return (ok && !plan_heard.error[0]);
}

/* The id of the type with this name in an image, or none. */
static uint32_t find_id(rules_bytes_t b, const char *name)
{
    const size_t size = strlen(name);
    uint32_t *at = spoil_find_types(b);

    for (uint32_t n = *at++; n; n--) {
        if (at[6] == size && !memcmp(at + 7, name, size))
            return (at[0]);
        at = spoil_pass_text(at + 6);
    }
    return (SYNCED_NONE);
}

/*
** The queue of a module, or of a slice, whose record is the last but some. The
** records of the slices of a module come after its own.
*/
static uint32_t *find_queue(uint32_t *body, const uint32_t *end,
    uint32_t back)
{
    uint32_t *at = body;
    uint32_t count = 0;

    while (at < end) {
        at += 8 + 2ull * at[6];
        at += 2 + 4ull * at[1] + at[0] / 4u;
        count++;
    }
    at = body + 8 + 2ull * body[6];
    for (uint32_t i = back; i < count; i++) {
        at += 2 + 4ull * at[1] + at[0] / 4u;
        at += 8 + 2ull * at[6];
    }
    return (at);
}

/* A copy of an image with a detach of the type in the queue of this record. */
static rules_bytes_t put_change(rules_bytes_t b, uint32_t back, uint32_t id)
{
    const uint32_t change[10] = { 0, 1, 0, 0, 1, 0, id, 0, 0,
        SYNCED_DETACH };
    rules_bytes_t bad = { malloc((size_t)b.len + sizeof(change)), b.len };
    uint64_t len;
    uint32_t *body;
    uint32_t *end;
    uint32_t *at;

    memcpy(bad.at, b.at, (size_t)b.len);
    body = spoil_body(bad, SPOIL_CHANGES, &len);
    end = body + len / 4u;
    at = find_queue(body, end, back);
    spoil_end(&bad, body, len, len / 4u + 10);
    memmove(at + 12, at + 2, (size_t)(end - at - 2) * 4u);
    memcpy(at + 2, change, sizeof(change));
    at[0] = 24;
    at[1] = 1;
    return (bad);
}

/* The module and each of its slices answer a change of type i alike. */
static bool judge_type(synced_t *s, rules_bytes_t b, uint32_t i,
    rules_try_t *t)
{
    static uint32_t seen[2];
    const bool want = i == SYNCED_TYPES || (s->early >> i & 1
        && i < s->writes);
    bool ok = true;
    int got;

    for (uint32_t k = 0; ok && k < s->split; k++) {
        rules_bytes_t bad = put_change(b, s->split - k, s->ids[i]);

        plan_forget();
        got = bridge_apply_image(s->w.h.w, bad.at, (uint64_t)bad.len);
        free(bad.at);
        ok = (!got == want && (want || plan_said("a queued change breaks a "
            "rule of its op"))) || kept_fail(t, "a change of %s in the queue "
            "of slice %u of %u gives %d: %s", NAMES[i], k, s->split, got,
            plan_heard.error);
        ok = ok && (got || !bridge_apply_image(s->w.h.w, b.at,
            (uint64_t)b.len) || kept_fail(t, "the image is refused: %s",
            plan_heard.error));
        seen[want]++;
    }
    rules_need("a change of a slice that is taken", seen[1]);
    rules_need("a change of a slice that names no declared type", seen[0]);
    return (ok);
}

static bool judge(synced_t *s, rules_bytes_t b, rules_try_t *t)
{
    bool ok = true;

    for (uint32_t i = 0; ok && i <= SYNCED_TYPES; i++)
        ok = judge_type(s, b, i, t);
    return (ok);
}

static bool try_world(synced_t *s, uint32_t rounds, rules_try_t *t)
{
    static uint32_t gone;
    rules_bytes_t b;
    bool ok = open_world(s);

    b = rules_take(s->w.h.w, -1);
    for (uint32_t i = 0; ok && i <= SYNCED_TYPES; i++)
        s->ids[i] = find_id(b, NAMES[i]);
    ok = (ok && run(s, rounds)) || kept_fail(t, "no world: %s",
        plan_heard.error);
    for (uint32_t i = !s->old; ok && i < 2 + s->goes; i++) {
        ok = i < 2 || !bridge_unload(s->w.h.w, FIRST)
            || kept_fail(t, "no unload: %s", plan_heard.error);
        if (i) {
            free(b.at);
            b = rules_take(s->w.h.w, -1);
        }
        ok = ok && judge(s, b, t);
        gone += i == 2 && find_id(b, NAMES[SYNCED_TYPES - 1]) == SYNCED_NONE;
    }
    free(b.at);
    rules_need("a change of a type that is gone", gone);
    return (ok && (run(s, 2) || kept_fail(t, "no phase after the images: %s",
        plan_heard.error)));
}

/*
** Half of the worlds have only types that a phase finds, and a grant for each
** of them, as has each world whose types can go. So a slice that uses old
** slots takes a change there, before it reads a type that is gone.
*/
bool rules_kept_synced(uint32_t draw, rules_try_t *t)
{
    static synced_t s;
    rules_rng_t r = { draw * 0x9e3779b97f4a7c15ull + 97 };
    const bool plain = draw % 8 > 3;
    bool ok;

    s = (synced_t){ .split = 2 + rules_below(&r, 3),
        .early = plain ? 0 : rules_below(&r, 1u << SYNCED_TYPES),
        .writes = plain || draw % 4 == 3 ? SYNCED_TYPES
            : rules_below(&r, SYNCED_TYPES + 1),
        .old = draw % 2, .goes = draw / 2 % 2 };
    ok = try_world(&s, 2 + rules_below(&r, 2), t);
    plan_close(&s.w);
    return (ok);
}
