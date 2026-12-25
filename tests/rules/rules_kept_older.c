/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "rules_kept.h"

static const char ME[] = "pa:one@0.1.0";
static const char OLDER[] = "the image is refused: an older build made it, "
    "which kept no stamp of the sparse sets";
static const char OTHER[] = "the image is refused: its budget, its knobs or "
    "its phases differ from this world";

constexpr uint32_t OLDER_IDS = 8;
constexpr uint32_t OLDER_MORE = 50;

/*
** A world with 2 types in tables, sets sparse sets, a direct-indexed type, a
** type that holds a reference, and random entities.
*/
static bool open_world(plan_world_t *w, uint32_t sets, rules_rng_t *r,
    rules_try_t *t)
{
    const plan_module_t m = { .identity = ME, .file = "planned" };
    bridge_edit_t e[3 * OLDER_IDS];
    uint64_t ids[OLDER_IDS];
    char name[16];
    plan_t p = {};

    for (uint32_t k = 0; k < 2 + sets; k++)
        plan_add(&p, "t 1 %u 4 4 pa:T%u { uint32_t v; }", k < 2 ? 1 : 2, k);
    plan_add(&p, "t 1 %u 4 4 pa:D { uint32_t v; }",
        (uint32_t)BRIDGE_DIRECT_INDEXED);
    plan_add(&p, "t 1 1 8 8 pa:R { bridge_ref_clear_t to; }");
    w->wide = true;
    if (plan_open(w) || plan_load(w, &p, &m) || bridge_spawn(w->h.w, ME, ids,
        OLDER_IDS))
        return (kept_fail(t, "no world: %s", plan_heard.error));
    for (uint32_t i = 0; i < OLDER_IDS; i++) {
        (void)snprintf(name, sizeof(name), "pa:T%u", rules_below(r, 2
            + sets));
        e[i] = (bridge_edit_t){ BRIDGE_EDIT_ATTACH, plan_find_type(w->h.w,
            name), ids[i], &ids[i] };
        e[OLDER_IDS + i] = (bridge_edit_t){ BRIDGE_EDIT_ATTACH,
            plan_find_type(w->h.w, "pa:D"), ids[i], &ids[i] };
        e[2 * OLDER_IDS + i] = (bridge_edit_t){ BRIDGE_EDIT_ATTACH,
            plan_find_type(w->h.w, "pa:R"), ids[i], &ids[(i + 1)
            % OLDER_IDS] };
    }
    return (!bridge_write(w->h.w, ME, e, 3 * OLDER_IDS) || kept_fail(t,
        "a write was refused: %s", plan_heard.error));
}

/* Leaves out the mark and the stamps of the sets, as an older build did. */
static void make_older(rules_bytes_t *b, uint32_t sets)
{
    const uint64_t gone = sets ? 4ull + 4ull * sets : 0;
    uint64_t at;
    uint64_t len = rules_section(*b, 3, &at);
    const uint64_t next = at + 16 + ((len + 7) & ~7ull);
    const uint64_t kept = (len - gone + 7) & ~7ull;
    const uint64_t rest = (uint64_t)b->len - next;

    len -= gone;
    memcpy(b->at + at + 8, &len, 8);
    memmove(b->at + at + 16, b->at + at + 16 + gone, (size_t)len);
    memset(b->at + at + 16 + len, 0, (size_t)(kept - len));
    memmove(b->at + at + 16 + kept, b->at + next, (size_t)rest);
    len = at + 16 + kept + rest;
    memcpy(b->at + 24, &len, 8);
    b->len = (int64_t)len;
}

/* The world refuses the image with want, or takes it if want is null. */
static bool judge(plan_world_t *w, rules_bytes_t image, const char *want,
    rules_try_t *t)
{
    rules_bytes_t was = rules_take(w->h.w, -1);
    rules_bytes_t now;
    int got;
    bool ok;

    plan_forget();
    got = bridge_apply_image(w->h.w, image.at, (uint64_t)image.len);
    now = rules_take(w->h.w, -1);
    ok = got == (want != nullptr) && !strcmp(plan_heard.error, want ? want
        : "");
    if (!ok)
        (void)kept_fail(t, "the apply gave %d and '%s', and the rule says "
            "'%s'", got, plan_heard.error, want ? want : "");
    ok = ok && rules_same(want ? was : image, now, t, "after the apply");
    free(was.at);
    free(now.at);
    return (ok);
}

/*
** A world goes on and gets more entities, each with a direct-indexed value,
** and refuses its image of before, which has a fault in the section late. It
** keeps each value.
*/
static bool try_late(uint32_t late, rules_rng_t *r, rules_try_t *t)
{
    static const uint32_t ALL = UINT32_MAX;
    plan_world_t w = {};
    bridge_edit_t e[OLDER_MORE];
    uint64_t ids[OLDER_MORE];
    rules_bytes_t was[3] = {};
    uint64_t at;
    bool ok = open_world(&w, 1, r, t);

    was[0] = ok ? rules_take(w.h.w, -1) : was[0];
    for (uint32_t i = 0; ok && i < 3 * OLDER_MORE; i++) {
        const uint32_t k = i % OLDER_MORE;

        ok = k || !bridge_spawn(w.h.w, ME, ids, OLDER_MORE);
        e[k] = (bridge_edit_t){ BRIDGE_EDIT_ATTACH, plan_find_type(w.h.w,
            "pa:D"), ids[k], &ids[k] };
        if (ok && k == OLDER_MORE - 1)
            ok = !bridge_write(w.h.w, ME, e, OLDER_MORE);
    }
    if (ok) {
        (void)rules_section(was[0], late, &at);
        memcpy(was[0].at + at + 16, &ALL, sizeof(ALL));
        was[1] = rules_take(w.h.w, -1);
        ok = bridge_apply_image(w.h.w, was[0].at, (uint64_t)was[0].len) == 1;
        was[2] = rules_take(w.h.w, -1);
    }
    ok = (ok || kept_fail(t, "the fault in section %u is taken: %s", late,
        plan_heard.error)) && rules_same(was[1], was[2], t, "a world that "
        "refused its image of before");
    for (uint32_t i = 0; i < 3; i++)
        free(was[i].at);
    plan_close(&w);
    return (ok);
}

/* A world with 1 type of words in an array of that name. */
static bool open_typed(plan_world_t *w, uint32_t storage, uint32_t words,
    char name)
{
    const plan_module_t m = { .identity = ME, .file = "planned" };
    plan_t p = {};

    *w = (plan_world_t){ .wide = true };
    plan_add(&p, "t 1 %u %u 4 pa:T { uint32_t %c[%u]; }", storage, 4 * words,
        name, words);
    return (!plan_open(w) && !plan_load(w, &p, &m));
}

/*
** A type of the image has another size here, or the same size and another
** field, or another storage. The refusal says which:
** docs/extern/bridge.h.md, *bridge_apply_image*.
*/
static bool try_typed(uint32_t turn, rules_rng_t *r, rules_try_t *t)
{
    const uint32_t storage = 1 + turn / 3;
    const uint32_t words = 1 + rules_below(r, 3);
    const uint32_t more = turn % 3 ? 0 : 1 + rules_below(r, 3);
    char want[160] = "the image is refused: type 'pa:T' has other fields or "
        "another storage in the image";
    plan_world_t from = {};
    plan_world_t to = {};
    rules_bytes_t image = {};
    bool ok = open_typed(&from, storage, words, 'v') && open_typed(&to,
        turn % 3 == 2 ? storage % 4 + 1 : storage, words + more,
        turn % 3 == 1 ? 'w' : 'v');

    if (more)
        snprintf(want, sizeof(want), "the image is refused: type 'pa:T' is "
            "%u bytes in the image and %u bytes in this world", 4 * words,
            4 * (words + more));
    ok = ok || kept_fail(t, "no world: %s", plan_heard.error);
    image = ok ? rules_take(from.h.w, -1) : image;
    ok = ok && judge(&to, image, want, t);
    free(image.at);
    plan_close(&from);
    plan_close(&to);
    return (ok);
}

/*
** An image of an older build, which has no stamp of the sparse sets, is
** refused for each count of sets that is not 0. An image crosses no change
** of track_changes. The world keeps its state: docs/extern/bridge.h.md,
** *bridge_apply_image*.
*/
bool rules_older(rules_try_t *t)
{
    rules_rng_t r = { t->seed ^ 0xa0761d6478bd642full };
    plan_world_t from;
    plan_world_t to;
    rules_bytes_t image;
    bool ok = true;

    for (uint32_t i = 0; ok && i < 15; i++) {
        from = (plan_world_t){ .untracked = i / 5 == 1 };
        to = (plan_world_t){ .untracked = i / 5 == 2 };
        ok = open_world(&from, i % 5, &r, t) && open_world(&to, i % 5, &r, t);
        image = ok ? rules_take(from.h.w, -1) : (rules_bytes_t){};
        if (ok && i < 5)
            make_older(&image, i);
        ok = ok && judge(&to, image, i >= 5 ? OTHER : i ? OLDER : nullptr, t);
        free(image.at);
        plan_close(&from);
        plan_close(&to);
    }
    for (uint32_t late = 6; ok && late < 11; late++)
        ok = try_late(late, &r, t);
    for (uint32_t turn = 0; ok && turn < 12; turn++)
        ok = try_typed(turn, &r, t);
    return (ok);
}
