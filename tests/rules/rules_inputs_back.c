/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdlib.h>
#include <string.h>

#define INPUTS_OWN
#include "rules_inputs.h"

constexpr uint32_t BACK_EACH = 2;
constexpr uint32_t AT_TICK = 16;
constexpr uint32_t AT_SHAPE = 32;
constexpr uint32_t AT_LENGTH = 48;

/* The image of a world before a phase. */
static struct {
    uint8_t *at;
    int64_t len;
    uint32_t phases;
    bool off;
    bool stopped;
} before;

/* The last worlds that track changes, so that they give a delta. */
static const void *tracked[8];

void inputs_track(const bridge_world_t *w, bool tracks)
{
    static uint32_t made;

    for (uint32_t i = 0; i < 8; i++)
        tracked[i] = tracked[i] == w ? nullptr : tracked[i];
    if (tracks)
        tracked[made++ % 8] = w;
}

/* No phase goes back until the end of the seed. */
void inputs_stay(void)
{
    before.off = true;
}

/*
** The claims that move a world hold in 1 seed of 4. The other seeds run as a
** host runs them, so no claim of a part is held only for a world that moved.
*/
void inputs_go_on(uint64_t seed)
{
    before.off = seed % 4 != 2;
    before.stopped = false;
    before.phases = 0;
}

bool inputs_moves(void)
{
    return (!before.off);
}

/* A record tells a stop, and later the end of the stop. */
void inputs_hear_stop(const char *text)
{
    if (!strncmp(text, "the world has stopped", 21))
        before.stopped = true;
    if (!strncmp(text, "the world runs again", 20))
        before.stopped = false;
}

/*
** Keeps the image of a world before 1 phase of BACK_EACH. A world that stopped
** gives none, and says so.
*/
void inputs_keep(bridge_world_t *w)
{
    before.at = nullptr;
    if (!before.off && !before.stopped && before.phases++ % BACK_EACH == 0)
        before.at = inputs_take(w, &before.len);
}

static uint32_t read_at(const uint8_t *image, uint32_t at)
{
    uint32_t v;

    memcpy(&v, image + at, sizeof(v));
    return (v);
}

/* The count of barriers starts the second section, after the first one. */
static uint32_t read_barriers(const uint8_t *image)
{
    const uint32_t len = read_at(image, AT_LENGTH);

    return (read_at(image, AT_LENGTH + 8 + (len + 7) / 8 * 8 + 16));
}

/* The world takes an image or a delta, and then gives the image that is due. */
static void judge_apply(bridge_world_t *w, const uint8_t *at, int64_t len,
    const uint8_t *due, int64_t due_len)
{
    int64_t is_len = 0;
    uint8_t *is = nullptr;

    if (bridge_apply_image(w, at, (uint64_t)len))
        inputs_break("refuses an image that it gave", 1, 0);
    else
        is = inputs_take(w, &is_len);
    if (is && (is_len != due_len || memcmp(is, due, (size_t)is_len)))
        inputs_break("gives other bytes after it went back or on",
            (uint64_t)is_len, (uint64_t)due_len);
    free(is);
}

/* The delta since the image from before the phase, or null. */
static uint8_t *take_delta(bridge_world_t *w, int64_t *len)
{
    const uint32_t since = read_at(before.at, AT_TICK);
    bool tracks = false;
    uint8_t *at;

    for (uint32_t i = 0; i < 8; i++)
        tracks |= tracked[i] == w;
    *len = tracks ? bridge_take_delta(w, since, (bridge_buffer_t){}) : 0;
    at = *len > 0 ? malloc((size_t)*len) : nullptr;
    if (at)
        *len = bridge_take_delta(w, since,
            (bridge_buffer_t){ at, (uint64_t)*len });
    return (at);
}

/* The world goes back, and on by a delta if it can give one. */
static void judge_way(bridge_world_t *w, const uint8_t *after, int64_t len)
{
    int64_t size;
    uint8_t *delta = take_delta(w, &size);

    judge_apply(w, before.at, before.len, before.at, before.len);
    if (delta)
        judge_apply(w, delta, size, after, len);
    else
        judge_apply(w, after, len, after, len);
    free(delta);
}

/*
** After the phase, the world goes back to the image from before it, and on to
** the state from after it. Each time it gives the bytes that are due, and the
** part goes on as if nothing had happened: docs/extern/bridge.h.md,
** *bridge_apply_image*. A phase makes a barrier, and each barrier a tick.
*/
void inputs_go_back(bridge_world_t *w, bool ran)
{
    int64_t len = 0;
    uint8_t *after = before.at && ran
        && !before.stopped ? inputs_take(w, &len) : nullptr;
    const uint32_t ticks = after ? read_at(after, AT_TICK)
        - read_at(before.at, AT_TICK) : 0;
    const uint32_t barriers = after ? read_barriers(after)
        - read_barriers(before.at) : 0;

    if (after && (!barriers || ticks < barriers))
        inputs_break("has fewer ticks than barriers", ticks, barriers);
    if (after && !memcmp(after + AT_SHAPE, before.at + AT_SHAPE, 8))
        judge_way(w, after, len);
    free(after);
    free(before.at);
    before.at = nullptr;
}
