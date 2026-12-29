/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdlib.h>
#include <string.h>

#include "rules_kept.h"
#include "rules_spoiled.h"

/* The ranges of the shares, which section 8 states after its 2 regions. */
static uint32_t count_ranges(rules_bytes_t whole)
{
    uint64_t len;
    uint32_t *space = spoil_body(whole, SPOIL_SPACE, &len);

    return (spoil_region(&space, 2)[-2]);
}

/*
** The references go in parts only where these are shorter than the whole. The
** heap and the shares do too, and each has 8 bytes that tell of it. A range of
** a share has 8 bytes for the count of its runs, and 8 for the first run:
** docs/intern/storage/storage_image_share_part.c.md, *The form*.
*/
static bool is_short(rules_bytes_t delta, rules_bytes_t whole, rules_try_t *t)
{
    const uint32_t more[2] = { 0, 16 + 16 * count_ranges(whole) };
    uint64_t part;
    uint64_t most;
    uint64_t at;

    for (uint32_t i = 0; i < 2; i++) {
        part = rules_section(delta, 6 + i, &at);
        most = rules_section(whole, 6 + i, &at) + more[i];
        if (part > most)
            return (kept_fail(t, "section %u of the delta has %llu bytes, "
                "and that of the image %llu", 6 + i, (unsigned long long)part,
                (unsigned long long)most));
    }
    return (true);
}

/*
** The peer has the messages of the image. A peak of it is not less than its
** use, and not less than it was. The ones of the ids and of the tables are no
** more than the larger one of the two worlds.
*/
static uint64_t with_messages;

static bool judge_peaks(const bridge_budget_t *was, bridge_world_t *w,
    bridge_world_t *peer, rules_try_t *t)
{
    bridge_budget_t from;
    bridge_budget_t high;
    bridge_budget_t used;
    bridge_budget_t most;

    if (bridge_usage(w, &from, &high) || bridge_usage(peer, &used, &most))
        return (kept_fail(t, "no usage"));
    if (most.entities < was->entities || most.columns < was->columns
        || most.heap < was->heap || most.references < was->references
        || most.persistent < was->persistent || most.tables < was->tables
        || most.messages < was->messages)
        return (kept_fail(t, "an apply makes a peak of use less"));
    if ((most.entities > was->entities && most.entities > high.entities)
        || (most.tables > was->tables && most.tables > high.tables))
        return (kept_fail(t, "an apply makes a peak of ids or of tables that "
            "no world had"));
    with_messages += used.messages != 0;
    return ((used.messages == from.messages && most.entities >= used.entities
        && most.columns >= used.columns && most.messages >= used.messages
        && most.tables >= used.tables && most.heap >= used.heap
        && most.references >= used.references) || kept_fail(t, "an apply "
        "leaves a peak below the use: %llu messages, %llu used, %llu most",
        (unsigned long long)from.messages, (unsigned long long)used.messages,
        (unsigned long long)most.messages));
}

/*
** How many images or deltas with messages a peer took, in all parts of this run.
** A part counts its own ones: those that its seeds add.
*/
uint64_t kept_count_messages(void)
{
    return (with_messages);
}

/* The peer takes an image, or what changed since a tick, and is the same. */
bool kept_carry(plan_world_t *w, plan_world_t *peer, int64_t since,
    rules_try_t *t)
{
    rules_bytes_t b = rules_take(w->h.w, since);
    rules_bytes_t own;
    rules_bytes_t other;
    bridge_budget_t used;
    bridge_budget_t most = {};
    bool ok;

    (void)bridge_usage(peer->h.w, &used, &most);
    ok = b.len > 0 && !bridge_apply_image(peer->h.w, b.at, (uint64_t)b.len);

    if (!ok)
        ok = kept_fail(t, "the peer took no %s: %s", since < 0 ? "image"
            : "delta", plan_heard.error);
    ok = ok && judge_peaks(&most, w->h.w, peer->h.w, t);
    own = rules_take(w->h.w, -1);
    other = rules_take(peer->h.w, -1);
    ok = ok && rules_same(own, other, t, "the peer after a delta")
        && (since < 0 || is_short(b, own, t));
    free(b.at);
    free(own.at);
    free(other.at);
    return (ok);
}

/* A world takes the image of another one, or its own. */
bool kept_give(const plan_world_t *from, const plan_world_t *to,
    rules_try_t *t)
{
    const rules_bytes_t b = rules_take(from->h.w, -1);
    const bool ok = b.len > 0 && !bridge_apply_image(to->h.w, b.at,
        (uint64_t)b.len);

    free(b.at);
    return (ok || kept_fail(t, "a world does not take its own image, or that "
        "of its peer: %s", plan_heard.error));
}

/* The least columns with which the world opens, near enough. */
uint64_t kept_least(bool (*opens)(void *ud, uint64_t columns), void *ud,
    plan_world_t *w)
{
    uint64_t low = 0;
    uint64_t high = 1 << 20;
    uint64_t mid;

    while (high - low > 16) {
        mid = low + (high - low) / 2u;
        if (opens(ud, mid)) {
            plan_close(w);
            high = mid;
        } else {
            low = mid;
        }
    }
    return (high);
}

/*
** Nothing changes for almost 2^29 ticks: the world takes its own image, with
** the tick just before a multiple of 2^29. In seen, the part keeps how often its
** worlds passed 2^31, and how often their tick wrapped after that.
*/
bool kept_age(plan_world_t *w, rules_rng_t *r, uint32_t seen[2],
    rules_try_t *t)
{
    const uint32_t now = (uint32_t)bridge_read_tick(w->h.w);
    const uint32_t next = (now | 0x1fffffffu) - rules_below(r, 4);
    rules_bytes_t image = rules_take(w->h.w, -1);
    uint64_t at;
    bool ok;

    w->aged |= next - now <= 0x1fffffffu && next > 1u << 31;
    seen[0] += next - now <= 0x1fffffffu && next > 1u << 31;
    seen[1] += next - now <= 0x1fffffffu && w->aged && next < 1u << 30;
    rules_need("a tick past 2^31", seen[0]);
    rules_need("a tick that wrapped", seen[1]);
    if (next - now > 0x1fffffffu)
        return (free(image.at), true);
    (void)rules_section(image, 1, &at);
    memcpy(image.at + 16, &next, 4);
    memcpy(image.at + at + 20, &next, 4);
    ok = !bridge_apply_image(w->h.w, image.at, (uint64_t)image.len)
        || kept_fail(t, "no jump: %s", plan_heard.error);
    free(image.at);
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
