/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "rules_spoiled.h"

constexpr uint32_t RANGES = 4;
constexpr uint32_t CHUNK = 128;
constexpr uint32_t MODULES = 16;

static const char BEATS[] = "beats:beats@0.1.0";
static const char QUEUED[] = "queued:queued@0.1.0";

/*
** Writes to a world: it spawns, attaches, detaches, destroys and runs a
** frame.
*/
static void write_world(refused_t *x)
{
    bridge_world_t *w = x->s.h.w;
    static const uint32_t VALUE[4] = {};
    const uint32_t *types = x->s.types;
    uint64_t ids[4] = {};

    rules_find_types(&x->s);
    if (!bridge_spawn(w, REFUSED_ME, ids, 4)) {
        const bridge_edit_t e[6] = { { BRIDGE_EDIT_ATTACH, types[RULES_NEAR],
            ids[0], VALUE }, { BRIDGE_EDIT_ATTACH, types[RULES_CELL],
            ids[1], VALUE }, { BRIDGE_EDIT_ATTACH, types[RULES_MARK],
            ids[2], nullptr }, { BRIDGE_EDIT_DETACH, types[RULES_NEAR],
            ids[0], nullptr }, { BRIDGE_EDIT_DESTROY, 0, ids[1], nullptr },
            { BRIDGE_EDIT_ATTACH, types[RULES_LIT], ids[3], VALUE } };

        (void)bridge_write(w, REFUSED_ME, e, 3);
        spoil_write_one(&x->s, "drift:Link", 1, BRIDGE_EDIT_ATTACH);
        (void)bridge_write(w, REFUSED_ME, e + 3, 3);
    }
    rules_frame(&x->s);
}

/* The world takes the image that it gives. */
static bool take_own(bridge_world_t *w, rules_try_t *t, const char *when)
{
    rules_bytes_t own = rules_take(w, -1);
    const bool ok = own.len > 0 && !bridge_apply_image(w, own.at,
        (uint64_t)own.len);

    free(own.at);
    return (ok || kept_fail(t, "%s, it refuses its own image: %.200s", when,
        rules_last_say()));
}

/* The ids that the module holds for its next spawns. */
static uint32_t count_ready(bridge_world_t *w, const char *identity)
{
    bridge_module_usage_row_t rows[MODULES];
    const int n = bridge_module_usage(w, rows, MODULES);

    for (int i = 0; i < n && i < (int)MODULES; i++)
        if (!strcmp(rows[i].identity, identity))
            return (rows[i].entities);
    return (0);
}

/*
** The module that spawns in the common space. An image can stop a module, so
** the first one gives way to the second one.
*/
static const char *find_spawner(bridge_world_t *w)
{
    bridge_module_info_t rows[MODULES];
    const int n = bridge_list_modules(w, rows, MODULES);

    for (int i = 0; i < n && i < (int)MODULES; i++)
        if (!strcmp(rows[i].identity, REFUSED_ME)
            && rows[i].state == BRIDGE_RUNNING)
            return (REFUSED_ME);
    return (QUEUED);
}

/* Each id has a generation from 1 to the one before the largest number. */
static uint32_t count_good(const uint64_t *ids, uint32_t count)
{
    uint32_t good = 0;

    for (uint32_t i = 0; i < count; i++)
        good += ids[i] >> 32 && ids[i] >> 32 < UINT32_MAX;
    return (good);
}

/* Takes each id of a range, or of the common space for a module. */
static uint32_t take_range(bridge_world_t *w, uint32_t range,
    const char *spawner)
{
    uint64_t ids[CHUNK];
    uint32_t taken = 0;
    uint32_t n = CHUNK;

    while (n) {
        if (range < RANGES ? bridge_spawn_in(w, range, ids, n)
            : bridge_spawn(w, spawner, ids, n)) {
            n /= 2;
            continue;
        }
        taken += count_good(ids, n);
    }
    return (taken);
}

/*
** Takes each free id of the world. The count is what the usage told: each id
** that no entity had, and those that the module held for its spawns.
*/
static bool take_all(refused_t *x, rules_try_t *t)
{
    bridge_world_t *w = x->s.h.w;
    const char *spawner = find_spawner(w);
    bridge_budget_t used[2] = {};
    uint32_t ready[2];
    uint32_t taken = 0;
    uint64_t due;

    (void)bridge_usage(w, &used[0], nullptr);
    ready[0] = count_ready(w, spawner);
    for (uint32_t i = 0; i <= RANGES; i++)
        taken += take_range(w, i, spawner);
    (void)bridge_usage(w, &used[1], nullptr);
    ready[1] = count_ready(w, spawner);
    due = REFUSED_ENTITIES - 1u - (uint64_t)used[0].entities + ready[0];
    if (taken + ready[1] == due && used[1].entities == REFUSED_ENTITIES - 1)
        return (take_own(w, t, "with each id taken"));
    return (kept_fail(t, "of %llu free ids %u are taken with a good "
        "generation, and it uses %lld",
        (unsigned long long)due, taken, (long long)used[1].entities));
}

/*
** Unloads each module, the last one first. The module beats holds no
** reference, so its unload counts the references again and gives the same
** count. A world with no module holds no byte of the arena, and no reference.
*/
static bool unload_all(bridge_world_t *w, rules_try_t *t)
{
    bridge_module_info_t rows[MODULES];
    bridge_budget_t used[2] = {};
    int n = bridge_list_modules(w, rows, MODULES);
    bool counts;

    while (n > 0 && n <= (int)MODULES) {
        n--;
        counts = !strcmp(rows[n].identity, BEATS);
        (void)bridge_usage(w, &used[0], nullptr);
        if (bridge_unload(w, rows[n].identity))
            return (kept_fail(t, "a module does not go: %.200s",
                rules_last_say()));
        (void)bridge_usage(w, &used[1], nullptr);
        if (counts && used[0].references != used[1].references)
            return (kept_fail(t, "references %lld, then %lld",
                (long long)used[0].references,
                (long long)used[1].references));
        n = bridge_list_modules(w, rows, MODULES);
    }
    if (!n && !used[1].references && !used[1].persistent)
        return (true);
    return (kept_fail(t, "with no module, it uses %lld references and %lld "
        "bytes of the arena", (long long)used[1].references,
        (long long)used[1].persistent));
}

/* The image of the world after it takes an image and has 1 barrier. */
static rules_bytes_t pass_barrier(bridge_world_t *w, rules_bytes_t image)
{
    if (bridge_apply_image(w, image.at, (uint64_t)image.len)
        || bridge_write(w, find_spawner(w), nullptr, 0))
        return ((rules_bytes_t){});
    return (rules_take(w, -1));
}

/*
** The next barrier visits each module that has work, also if the image tells
** that it has none. So the same image that tells of work in each module gives
** the same world: also a visit of a module with no work changes nothing.
*/
bool spoil_find_work(bridge_world_t *w, rules_bytes_t image, rules_try_t *t)
{
    rules_bytes_t noted = { malloc((size_t)image.len), image.len };
    rules_bytes_t after[2] = {};
    bool ok;

    if (!noted.at)
        return (kept_fail(t, "out of memory"));
    memcpy(noted.at, image.at, (size_t)image.len);
    spoil_note_work(noted);
    after[0] = pass_barrier(w, noted);
    after[1] = pass_barrier(w, image);
    ok = after[0].at && after[1].at && rules_same(after[0], after[1], t,
        "after a barrier that finds the work");
    free(noted.at);
    free(after[0].at);
    free(after[1].at);
    return (ok || t->why[0] || kept_fail(t, "no barrier: %.200s",
        rules_last_say()));
}

bool spoil_find_change(bridge_world_t *w, rules_bytes_t image, rules_try_t *t)
{
    rules_bytes_t rest = pass_barrier(w, image);
    rules_bytes_t after[2] = {};
    bool ok = rest.at;

    for (int works = 0; ok && works < 2; works++) {
        spoil_note_change(rest, works);
        after[works] = pass_barrier(w, rest);
        ok = after[works].at && (spoil_has_failures(after[works], 1)
            || kept_fail(t, "a barrier leaves the failures of a module"));
    }
    ok = ok && rules_same(after[0], after[1], t,
        "after a barrier that finds the changes");
    free(rest.at);
    free(after[0].at);
    free(after[1].at);
    return (ok || t->why[0] || kept_fail(t, "no barrier: %.200s",
        rules_last_say()));
}

/*
** The queue of a slice belongs to its module, so its good change takes 1 of the
** 2 failures of the module. The image tells of the work of the module, of its
** slice, of both or of none, and each time the next image is the same.
*/
bool spoil_find_slice(bridge_world_t *w, rules_bytes_t image, uint32_t main,
    rules_try_t *t)
{
    rules_bytes_t b = { malloc((size_t)image.len + SPOIL_QUEUED), image.len };
    rules_bytes_t after[4] = {};
    bool ok = b.at != nullptr;

    if (ok)
        memcpy(b.at, image.at, (size_t)image.len);
    ok = (ok && spoil_queue_slice(&b, main)) || kept_fail(t, "no slice gets a "
        "change");
    for (uint32_t works = 0; ok && works < 4; works++) {
        spoil_note_slice(b, main, 3u ^ works);
        after[works] = pass_barrier(w, b);
        ok = after[works].at || kept_fail(t, "no barrier: %.200s",
            rules_last_say());
        ok = ok && (spoil_get_failures(after[works], main) == 1 || kept_fail(t,
            "a module has %u failures after the change of its slice, and its "
            "work is %u", spoil_get_failures(after[works], main), 3u ^ works));
        ok = ok && rules_same(after[0], after[works], t,
            "after a barrier that finds the work of a slice");
    }
    for (uint32_t works = 0; works < 4; works++)
        free(after[works].at);
    free(b.at);
    return (ok);
}

bool spoil_use_world(refused_t *x, rules_try_t *t)
{
    bridge_world_t *w = x->s.h.w;
    rules_bytes_t was;
    bool ok;

    rules_frame(&x->s);
    write_world(x);
    was = rules_take(w, -1);
    ok = take_all(x, t);
    if (bridge_apply_image(w, was.at, (uint64_t)was.len) && ok)
        ok = kept_fail(t, "it refuses its image of before: %.200s",
            rules_last_say());
    free(was.at);
    ok = unload_all(w, t) && ok;
    return (ok && take_own(w, t, "with no module"));
}
