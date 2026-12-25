/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdlib.h>
#include <string.h>

#include "rules_area_load.h"

/*
** The rule of the bytes of the arena: alloc gives zero bytes, whoever had
** them before. 2 worlds whose arena held other bytes have the same image
** after the same calls, with the rest of a range and the whole range that an alloc passes over.
** A refused bridge_alloc leaves the image as it was.
*/

static const char USER[] = "game:ticker@0.1.0";
static const char *const NEXT[2][2] = { { "game:namer@0.1.0", "namer" },
    { "game:fp@0.1.0", "fp-game" } };

constexpr uint32_t ALLOC_ARENA = 512;
constexpr uint32_t ALLOC_NEXT = 32;

typedef struct {
    uint32_t first;
    uint32_t middle;
    uint32_t more;
    uint32_t odd;
} ral_alloc_t;

static void state_user(bridge_artifact_t *a, uint32_t persistent)
{
    ral_state(a, USER, "ticker");
    a->cfg.spawns = 8;
    a->cfg.persistent = persistent;
    a->cfg.reloadable = BRIDGE_TRUE;
    a->cfg.hot_reload = BRIDGE_TRUE;
}

/* Fills the whole arena with the byte with, and gives it back. */
static bool fill(host_t *h, int with, rules_try_t *t)
{
    uint8_t bytes[ALLOC_ARENA];
    bridge_artifact_t a;

    memset(bytes, with, sizeof(bytes));
    state_user(&a, ALLOC_ARENA);
    if (bridge_load(h->w, &a)
        || bridge_alloc(h->w, USER, bytes, ALLOC_ARENA) < 0
        || bridge_unload(h->w, USER))
        return (ral_why(t, "the arena was not filled: %s", ral_last_error()));
    return (true);
}

/* Gives the user a share of 3 ranges, with a neighbour after 2 of them. */
static bool split_share(host_t *h, const ral_alloc_t *p, rules_try_t *t)
{
    const uint32_t grows[2] = { p->middle, p->more };
    bridge_artifact_t a;
    bridge_artifact_t n;

    state_user(&a, p->first);
    if (bridge_load(h->w, &a))
        return (ral_why(t, "no load: %s", ral_last_error()));
    for (uint32_t i = 0; i < 2; i++) {
        ral_state(&n, NEXT[i][0], NEXT[i][1]);
        n.cfg.spawns = 8;
        n.cfg.persistent = ALLOC_NEXT;
        a.cfg.persistent += grows[i];
        if (bridge_load(h->w, &n) || bridge_reload(h->w, &a, 1)
            || ral_frame(h->w))
            return (ral_why(t, "no larger share: %s", ral_last_error()));
    }
    return (true);
}

static bool use(host_t *h, const ral_alloc_t *p, rules_try_t *t)
{
    uint8_t bytes[ALLOC_ARENA];
    rules_bytes_t was = rules_take(h->w, -1);
    rules_bytes_t now;

    memset(bytes, 0x3C, sizeof(bytes));
    if (bridge_alloc(h->w, USER, bytes, p->more + 8) >= 0)
        (void)ral_why(t, "%u bytes fit in a range of %u", p->more + 8,
            p->more);
    now = rules_take(h->w, -1);
    (void)rules_same(was, now, t, "after a refused bridge_alloc");
    free(was.at);
    free(now.at);
    if (!t->why[0] && (bridge_alloc(h->w, USER, bytes, p->odd) < 0
        || bridge_alloc(h->w, USER, bytes, p->more - 3) < 0
        || ral_frame(h->w)))
        (void)ral_why(t, "no alloc: %s", ral_last_error());
    return (!t->why[0]);
}

bool rules_alloc(rules_try_t *t)
{
    rules_rng_t r = { t->seed * 0x9e3779b97f4a7c15ull ^ 0xa110cull };
    ral_alloc_t p = { .first = 16 + 8 * rules_below(&r, 6),
        .middle = 8 + 8 * rules_below(&r, 6),
        .more = 72 + 8 * rules_below(&r, 20), .odd = 1 + rules_below(&r, 7) };
    rules_bytes_t image[2] = {};
    host_t h;
    bool ok = true;

    for (uint32_t i = 0; ok && i < 2; i++) {
        ral_init(&h);
        h.cfg.budget.persistent = ALLOC_ARENA;
        ok = ral_create(&h, t) && fill(&h, i ? 0xA5 : 0, t)
            && split_share(&h, &p, t) && use(&h, &p, t);
        if (ok)
            image[i] = rules_take(h.w, -1);
        ral_close(&h);
    }
    if (ok)
        (void)rules_same(image[0], image[1], t, "over a used arena");
    free(image[0].at);
    free(image[1].at);
    return (!t->why[0]);
}
