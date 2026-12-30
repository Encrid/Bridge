/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdlib.h>
#include <string.h>

#define INPUTS_OWN
#include "rules.h"

constexpr uint32_t BACK_EACH = 2;
constexpr uint32_t AT_TICK = 16;
constexpr int CHANGES = 256;

/* The image of a world before a phase, and how many phases it waits. */
static struct {
    const void *w;
    uint8_t *at;
    int64_t len;
    uint32_t kept;
    bool waits;
    bool renews;
    uint32_t phases;
    bool early;
    bool off;
    bool stays;
    bool stopped;
    bool dead;
    uint32_t doubt;
} before;

/*
** The last worlds that track changes, so that they give a delta, and those of
** them that no part gave an image. After an image of an older tick, the stamps
** of later ticks stay until the world is past them.
*/
static const void *tracked[8];
static const void *stamped[8];

/*
** A load, a reload, an unload and an image of the part end the wait: the world
** has other modules then, or another past.
*/
void inputs_drop(const bridge_world_t *w)
{
    if (before.w != w)
        return;
    free(before.at);
    before.at = nullptr;
    before.w = nullptr;
    before.early = false;
}

void inputs_note_apply(const bridge_world_t *w)
{
    inputs_drop(w);
    for (uint32_t i = 0; i < 8; i++)
        stamped[i] = stamped[i] == w ? nullptr : stamped[i];
}

void inputs_track(const bridge_world_t *w, bool tracks)
{
    static uint32_t made;

    for (uint32_t i = 0; i < 8; i++)
        tracked[i] = tracked[i] == w ? nullptr : tracked[i];
    inputs_note_apply(w);
    inputs_drop_since(w);
    if (!tracks)
        return;
    tracked[made % 8] = w;
    stamped[made % 8] = w;
    made++;
}

/* How often the worlds of a part did each of the ways, since the last call. */
static uint64_t ways[INPUTS_WAYS];

void inputs_count_way(enum inputs_way way)
{
    ways[way]++;
}

uint64_t inputs_get_ways(enum inputs_way way)
{
    return (ways[way]);
}

uint64_t inputs_take_ways(enum inputs_way way)
{
    const uint64_t n = ways[way];

    ways[way] = 0;
    return (n);
}

/*
** No phase goes back until the end of the seed. A seed stays as a whole if the
** call comes before its first phase.
*/
void inputs_stay(void)
{
    before.off = true;
    before.stays |= !before.phases;
}

/* Whether a whole seed stays, since the last call. */
bool inputs_take_stay(void)
{
    const bool stays = before.stays;

    before.stays = false;
    return (stays);
}

/*
** A part calls it when it writes references to dead entities. Such a write
** makes all references of its holder again, so a delta holds them all:
** docs/intern/storage/storage_ref_same.c.md.
*/
void inputs_name_dead(void)
{
    before.dead = true;
}

/* A model tells if a holder named a dead entity in the last phase. */
void inputs_settle_doubt(bool dead)
{
    if (before.doubt && !dead)
        inputs_break("gives a delta with a reference that stays, of",
            before.doubt, 0);
    before.doubt = 0;
}

/* A delta holds a reference of the holder, which did not change. */
void inputs_doubt(uint32_t holder)
{
    before.doubt = holder;
    if (!before.dead)
        inputs_settle_doubt(false);
}

/*
** The claims that move a world hold in 1 seed of 4. The other seeds run as a
** host runs them, so no claim of a part is held only for a world that moved.
*/
void inputs_go_on(bool back)
{
    before.off = !back;
    inputs_run_once(false);
    before.stopped = false;
    before.dead = false;
    before.doubt = 0;
    before.phases = 0;
    before.kept = 0;
    inputs_drop(before.w);
}

bool inputs_moves(void)
{
    return (!before.off);
}

/* A world that stopped gives no image, and says so. */
bool inputs_stopped(void)
{
    return (before.stopped);
}

/* A record tells a stop, and later the end of the stop. */
void inputs_hear_stop(const char *text)
{
    if (!strncmp(text, "the world has stopped", 21))
        before.stopped = true;
    if (!strncmp(text, "the world runs again", 20))
        before.stopped = false;
}

/* The image of a world that runs. It gives one at any place of a part. */
uint8_t *inputs_take_due(bridge_world_t *w, int64_t *len)
{
    uint8_t *at = inputs_take(w, len);

    if (!at && !before.stopped)
        inputs_break("runs and gives no image", 0, 1);
    return (at);
}

/*
** Keeps the image of a world before 1 phase of BACK_EACH. A world that stopped
** gives none, and says so. 1 image of 4 waits for 1 phase more, and 1 of 4 ends
** its wait here, before the next phase: a delta since it holds what the host
** did too. Of the images that wait, each second one gives way to a new image
** after the first phase: the marks of the world are then those of 2 takes.
*/
void inputs_keep(bridge_world_t *w)
{
    const bool due = before.phases++ % BACK_EACH == 0;

    if (before.early && before.w == w) {
        before.early = false;
        inputs_go_back(w, true);
    }
    if (!due || before.at || before.off || before.stopped)
        return;
    before.w = w;
    before.at = inputs_take_due(w, &before.len);
    before.waits = before.kept % 4 == 3;
    before.renews = before.kept % 8 == 3;
    before.early = before.kept++ % 4 == 1;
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
        is = inputs_take_due(w, &is_len);
    if (is && (is_len != due_len || memcmp(is, due, (size_t)is_len)))
        inputs_break("gives other bytes after it went back or on",
            (uint64_t)is_len, (uint64_t)due_len);
    free(is);
}

static bool holds(const void *const *list, const bridge_world_t *w)
{
    bool found = false;

    for (uint32_t i = 0; i < 8; i++)
        found |= list[i] == w;
    return (found && !before.stopped);
}

bool inputs_tracks(const bridge_world_t *w)
{
    return (holds(tracked, w));
}

/*
** A barrier stamps what it changes with the tick, and then the tick grows. So
** after a phase, a write or an unload no table has a change at the tick of now:
** docs/extern/bridge.h.md, *bridge_read_tick*.
*/
void inputs_judge_tick(bridge_world_t *w)
{
    static bridge_changed_t list[CHANGES];
    const int64_t now = holds(stamped, w) ? bridge_read_tick(w) : -1;
    const int n = now < 0 ? 0 : bridge_read_changes(w, (uint32_t)now, list,
        CHANGES);

    for (int i = 0; i < n && i < CHANGES; i++)
        if (list[i].table)
            inputs_break("has a change at the tick of now in table",
                list[i].table, 0);
}

/* The delta since the image from before the phase, or null. */
static uint8_t *take_delta(bridge_world_t *w, int64_t *len)
{
    const uint32_t since = rules_u32(before.at + AT_TICK);
    uint8_t *at;

    *len = holds(tracked, w) ? bridge_take_delta(w, since,
        (bridge_buffer_t){}) : 0;
    at = *len > 0 ? malloc((size_t)*len) : nullptr;
    if (at)
        *len = bridge_take_delta(w, since,
            (bridge_buffer_t){ at, (uint64_t)*len });
    if (holds(tracked, w) && *len <= 0)
        inputs_break("gives no delta since its tick", since, 0);
    return (at);
}

/* The world goes back, and on by a delta if it can give one. */
static void judge_way(bridge_world_t *w, uint8_t *after, int64_t len)
{
    int64_t size;
    uint8_t *delta = take_delta(w, &size);

    before.doubt = 0;
    if (delta)
        inputs_judge_delta((rules_bytes_t){ before.at, before.len },
            (rules_bytes_t){ after, len }, (rules_bytes_t){ delta, size });
    judge_apply(w, before.at, before.len, before.at, before.len);
    inputs_count_way(INPUTS_BACK);
    if (delta)
        inputs_count_way(INPUTS_ON);
    if (delta)
        judge_apply(w, delta, size, after, len);
    else
        judge_apply(w, after, len, after, len);
    free(delta);
}

/* Whether the image waits for more than this phase. */
static bool is_waiting(bridge_world_t *w)
{
    if (!before.waits)
        return (before.early);
    before.waits = false;
    inputs_count_way(INPUTS_WAITED);
    if (before.renews && !before.stopped) {
        free(before.at);
        before.at = inputs_take_due(w, &before.len);
    }
    return (true);
}

/*
** After 1 or 2 phases, the world goes back to the image from before them, and
** on to the state from after them. Each time it gives the bytes that are due, and
** the part goes on as if nothing had happened: docs/extern/bridge.h.md,
** *bridge_apply_image*.
*/
void inputs_go_back(bridge_world_t *w, bool ran)
{
    int64_t len = 0;
    uint8_t *after;

    if (before.w != w || (ran && is_waiting(w)))
        return;
    after = ran && !before.stopped ? inputs_take_due(w, &len) : nullptr;
    if (after && before.at
        && !memcmp(after + INPUTS_SHAPE, before.at + INPUTS_SHAPE, 8))
        judge_way(w, after, len);
    free(after);
    inputs_drop(w);
}
