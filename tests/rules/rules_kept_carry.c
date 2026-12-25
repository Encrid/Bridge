/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdlib.h>
#include <string.h>

#include "rules_kept.h"

/*
** The references go in parts only where these are shorter than the whole. The
** heap and the shares do too, and each has 8 bytes that tell of it.
*/
static bool is_short(rules_bytes_t delta, rules_bytes_t whole, rules_try_t *t)
{
    static const uint32_t MORE[2] = { 0, 16 };
    uint64_t part;
    uint64_t most;
    uint64_t at;

    for (uint32_t i = 0; i < 2; i++) {
        part = rules_section(delta, 6 + i, &at);
        most = rules_section(whole, 6 + i, &at) + MORE[i];
        if (part > most)
            return (kept_fail(t, "section %u of the delta has %llu bytes, "
                "and that of the image %llu", 6 + i, (unsigned long long)part,
                (unsigned long long)most));
    }
    return (true);
}

/* The peer takes an image, or what changed since a tick, and is the same. */
bool kept_carry(plan_world_t *w, plan_world_t *peer, int64_t since,
    rules_try_t *t)
{
    rules_bytes_t b = rules_take(w->h.w, since);
    rules_bytes_t own;
    rules_bytes_t other;
    bool ok = b.len > 0 && !bridge_apply_image(peer->h.w, b.at,
        (uint64_t)b.len);

    if (!ok)
        ok = kept_fail(t, "the peer took no %s: %s", since < 0 ? "image"
            : "delta", plan_heard.error);
    own = rules_take(w->h.w, -1);
    other = rules_take(peer->h.w, -1);
    ok = ok && rules_same(own, other, t, "the peer after a delta")
        && (since < 0 || is_short(b, own, t));
    free(b.at);
    free(own.at);
    free(other.at);
    return (ok);
}

/*
** Nothing changes for almost 2^29 ticks: the world takes its own image, with
** the tick just before a multiple of 2^29.
*/
bool kept_age(plan_world_t *w, rules_rng_t *r, rules_try_t *t)
{
    static uint32_t late;
    static uint32_t wrapped;
    const uint32_t now = (uint32_t)bridge_read_tick(w->h.w);
    const uint32_t next = (now | 0x1fffffffu) - rules_below(r, 4);
    rules_bytes_t image = rules_take(w->h.w, -1);
    uint64_t at;
    bool ok;

    if (next - now > 0x1fffffffu)
        return (free(image.at), true);
    (void)rules_section(image, 1, &at);
    memcpy(image.at + 16, &next, 4);
    memcpy(image.at + at + 20, &next, 4);
    ok = !bridge_apply_image(w->h.w, image.at, (uint64_t)image.len)
        || kept_fail(t, "no jump: %s", plan_heard.error);
    free(image.at);
    late += next > 1u << 31;
    wrapped += late && next < 1u << 30;
    rules_need("a tick past 2^31", late);
    rules_need("a tick that wrapped", wrapped);
    return (ok);
}

/* Puts another tick in an image: the header and the section of the world. */
static bool raise(plan_world_t *w, uint32_t tick, rules_try_t *t)
{
    rules_bytes_t b = rules_take(w->h.w, -1);
    uint64_t at;
    bool ok = rules_section(b, 1, &at) >= 8 && at;

    if (ok) {
        memcpy(b.at + 16, &tick, 4);
        memcpy(b.at + at + 20, &tick, 4);
        ok = !bridge_apply_image(w->h.w, b.at, (uint64_t)b.len)
            && bridge_read_tick(w->h.w) == tick;
    }
    free(b.at);
    return (ok || kept_fail(t, "no tick %u: %s", tick, plan_heard.error));
}

/* Takes the tick there, and runs each multiple of 2^29 between as a world. */
bool kept_pass(plan_world_t *w, uint32_t tick, rules_try_t *t)
{
    uint32_t last = (uint32_t)bridge_read_tick(w->h.w) | 0x1fffffffu;
    bool ok = true;

    while (ok && last < tick) {
        ok = raise(w, last, t) && !bridge_run_phase(w->h.w, "update");
        last += 1u << 29;
    }
    return (ok && raise(w, tick, t));
}
