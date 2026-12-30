/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define INPUTS_OWN
#include "rules_plan.h"

/*
** The images of tracked worlds from before their last reloads. A world can get
** the types of before again, at the same ids, with other values in between.
*/
constexpr uint32_t KEPT = 8;
constexpr uint32_t AT_TICK = 16;

typedef struct {
    const void *w;
    uint8_t *at;
    int64_t len;
    uint32_t reloads;
    inputs_stated_t stated;
} since_t;

static since_t kept[KEPT];
static uint32_t next;
static bool calm;
static bool pairs;
static const void *rests;
static bool rested;
static uint64_t calms;

/* The deltas over 1 reload, over more, and the images that no new world takes. */
static uint64_t ends[3];

/*
** Each take brings the marks of a world up to date, and the laws of a reload take
** images. So a fault of the marks that 2 reloads make shows only if no take is
** between them. A part says that its next reload is such a one. In a seed with
** pairs, the first reload of each 2 of a world is one too. If no other follows
** it, the laws judge it at the end of the world: inputs_ends_calm.
*/
void inputs_be_calm(bool is)
{
    calm = is;
}

void inputs_start_calm(bool with_pairs)
{
    calm = false;
    pairs = with_pairs;
    rests = nullptr;
}

/*
** How many deltas since an image went over 2 reloads or more, the last 2 of them
** with no take between, in the program.
*/
uint64_t inputs_count_calms(void)
{
    return (calms);
}

/* Whether the last reload of the world is the first half of a pair. */
bool inputs_ends_calm(const bridge_world_t *w)
{
    return (pairs && w && rests == w);
}

/*
** A refused reload changes nothing, so it is no half of a pair. Gives whether the
** part still wants no law after it.
*/
bool inputs_end_calm(void)
{
    rests = nullptr;
    return (calm);
}

/* The world is a new one, or its next image gives it another past. */
void inputs_drop_since(const bridge_world_t *w)
{
    rests = rests == w ? nullptr : rests;
    for (uint32_t i = 0; i < KEPT; i++) {
        if (kept[i].w != w)
            continue;
        free(kept[i].at);
        kept[i] = (since_t){};
    }
}

/* Before an apply of the part: the image of now keeps the past of the world. */
void inputs_leave_since(bridge_world_t *w, const void *at, uint64_t len)
{
    int64_t now_len = 0;
    bool keeps = false;
    uint8_t *now = nullptr;

    for (uint32_t i = 0; i < KEPT; i++)
        keeps |= kept[i].w == w;
    if (!keeps)
        return;
    now = at && inputs_reads(w) ? inputs_take(w, &now_len) : nullptr;
    if (!now || (uint64_t)now_len != len || memcmp(now, at, len))
        inputs_drop_since(w);
    free(now);
}

/*
** Before a reload: a world that stopped gives no image, and one that had a calm
** reload takes none yet. A part that no new world meets needs none. Gives whether
** the reload is a calm one.
*/
bool inputs_keep_since(bridge_world_t *w, bool reads)
{
    since_t *s = &kept[next % KEPT];
    const bool is = calm || (pairs && rests != w);

    rested = rests == w;
    for (uint32_t i = 0; i < KEPT; i++)
        kept[i].reloads += kept[i].w == w;
    rests = is ? w : nullptr;
    if (rested || !inputs_meets() || !inputs_tracks(w) || !reads)
        return (is);
    next++;
    free(s->at);
    *s = (since_t){ .w = w, .reloads = 1 };
    inputs_read_stated(w, &s->stated);
    s->at = inputs_take(w, &s->len);
    if (!s->at)
        *s = (since_t){};
    return (is);
}

static uint8_t *take_delta(bridge_world_t *w, uint32_t since, int64_t *len)
{
    uint8_t *at;

    *len = bridge_take_delta(w, since, (bridge_buffer_t){});
    at = *len > 0 ? malloc((size_t)*len) : nullptr;
    if (at)
        *len = bridge_take_delta(w, since, (bridge_buffer_t){ at,
            (uint64_t)*len });
    return (at);
}

/* Whether the new world gives the bytes of an image that it took. */
static bool is_same(bridge_world_t *peer, const uint8_t *at, int64_t len)
{
    int64_t got_len = 0;
    uint8_t *got = inputs_take_due(peer, &got_len);
    const bool same = got && got_len == len && !memcmp(got, at, (size_t)len);

    free(got);
    return (same);
}

/*
** The new world has the last version of the modules. It refuses the image of
** before only for a reason of inputs_judge_refusal. If its systems have other
** terms than those of the image, it gives other bytes, but it takes the delta too.
*/
static bool takes_old(bridge_world_t *w, bridge_world_t *peer,
    const since_t *s, const char *said)
{
    static const char REFUSED[] = "the image is refused: ";
    static inputs_stated_t now;
    const bool refused = bridge_apply_image(peer, s->at, (uint64_t)s->len);

    inputs_read_stated(w, &now);
    if (refused)
        inputs_judge_refusal(w, &s->stated, &now, strncmp(said, REFUSED,
            sizeof(REFUSED) - 1) ? said : said + sizeof(REFUSED) - 1);
    if (!refused && now.terms == s->stated.terms && !is_same(peer, s->at,
        s->len))
        inputs_break("reloads, and a new world with the same terms gives "
            "another image of before", s->reloads, 0);
    return (!refused);
}

static void judge(bridge_world_t *w, bridge_world_t *peer, const since_t *s,
    const uint8_t *is, int64_t is_len, const char *said)
{
    int64_t len = 0;
    uint8_t *delta;

    if (!takes_old(w, peer, s, said)) {
        ends[2]++;
        return;
    }
    delta = take_delta(w, rules_u32(s->at + AT_TICK), &len);
    if (!delta)
        inputs_break("reloads, and gives no delta since the image of before",
            s->reloads, 0);
    else if (bridge_apply_image(peer, delta, (uint64_t)len))
        inputs_break("reloads, and a new world refuses the delta since the "
            "image of before, over reloads", s->reloads, 0);
    else if (!is_same(peer, is, is_len))
        inputs_break("reloads, and a new world has another state after the "
            "delta, over reloads", s->reloads, 0);
    free(delta);
    ends[s->reloads > 1]++;
    calms += rested && s->reloads > 1;
}

/*
** A new world that has the types of an image from before the reloads takes it,
** and then the delta since. It has the state of now: docs/extern/bridge.h.md,
** *bridge_take_delta*. The bytes are the image of the world of now, and said is
** where the last error of the new world comes.
*/
void inputs_judge_since(bridge_world_t *w, bridge_world_t *peer,
    const uint8_t *at, int64_t len, const char *said)
{
    for (uint32_t i = 0; i < KEPT; i++)
        if (kept[i].w == w && rules_u32(kept[i].at + AT_TICK)
            != rules_u32(at + AT_TICK) && !memcmp(at + INPUTS_SHAPE,
            kept[i].at + INPUTS_SHAPE, 8))
            judge(w, peer, &kept[i], at, len, said);
}

/* How many deltas over reloads were judged. */
void inputs_tell_since(const char *name)
{
    if (name)
        printf("%s: deltas over reloads: %llu over 1 reload, %llu over more, "
            "%llu images of before that no new world takes\n", name,
            (unsigned long long)ends[0], (unsigned long long)ends[1],
            (unsigned long long)ends[2]);
    memset(ends, 0, sizeof(ends));
}
