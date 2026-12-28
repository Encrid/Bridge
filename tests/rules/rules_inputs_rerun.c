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

constexpr uint32_t PHASE = 32;
constexpr uint32_t RERUNS = 2;
constexpr int MODULES = INPUTS_MODULES;

/*
** The first image of a world with its modules, a phase of it, and the image and
** the answer after that phase.
*/
typedef struct {
    const void *w;
    uint8_t *at;
    int64_t len;
    uint8_t *end;
    int64_t end_len;
    int result;
    char phase[PHASE];
    uint32_t modules;
    bool ran;
} first_t;

/* The one since the last reload, and the one from before the first reload. */
static first_t first;
static first_t oldest;

static bool runs;
static bool strange;
static bool once;

/*
** A module of the part counts its runs in its own memory, which no image has,
** and acts by that count. So a second run is another one. A module of a plan
** does so too, but it goes back with its world: plan_turn_libraries.
*/
void inputs_run_once(bool is_once)
{
    once = is_once;
    inputs_meet(!once);
}

static void drop(first_t *f, const bridge_world_t *w)
{
    if (f->w != w)
        return;
    free(f->at);
    free(f->end);
    *f = (first_t){};
}

void inputs_drop_first(const bridge_world_t *w)
{
    drop(&first, w);
    drop(&oldest, w);
}

/* A policy of the host can unload a module in a phase. */
static uint32_t sum_modules(bridge_world_t *w)
{
    static bridge_module_info_t list[MODULES];
    const int n = bridge_list_modules(w, list, MODULES);
    uint32_t sum = 0;

    for (int i = 0; i < n && i < MODULES; i++)
        for (const char *at = list[i].identity; *at; at++)
            sum = sum * 31 + (uint8_t)*at;
    return (sum);
}

/* The next phase is the first one of the modules after the reload. */
void inputs_note_reload(const bridge_world_t *w)
{
    if (first.w == w && !oldest.at) {
        oldest = first;
        first = (first_t){};
    }
    drop(&first, w);
}

/* Keeps the image of a world before its first phase with these modules. */
void inputs_keep_first(bridge_world_t *w, const char *phase)
{
    if (first.at || !phase || strlen(phase) >= PHASE || !inputs_moves()
        || once || inputs_stopped())
        return;
    plan_turn_libraries(PLAN_FIRST, false);
    first.at = inputs_take(w, &first.len);
    first.w = w;
    first.modules = sum_modules(w);
    (void)snprintf(first.phase, PHASE, "%s", phase);
}

/* Keeps what the first phase gave, right after it. */
void inputs_keep_end(bridge_world_t *w, int result)
{
    if (first.w != w || first.ran)
        return;
    first.ran = true;
    first.end = inputs_stopped() ? nullptr : inputs_take(w, &first.end_len);
    first.result = result;
}

/*
** Whether a record comes from a run that the part does not know. A module of
** a plan can tell there that it sees a wrong place.
*/
bool inputs_hear_again(const char *text)
{
    strange |= runs && !strncmp(text, "strange memory", 14);
    return (runs);
}

/*
** The world goes back to a first image, and runs its phase again. For the one
** from before a reload, the modules have the plan that they have at the end of
** the world. They can also have other types then, and refuse the image.
*/
static uint8_t *run_again(bridge_world_t *w, const first_t *f, int64_t *len,
    int *result, bool *refused)
{
    uint8_t *is;

    if (bridge_apply_image(w, f->at, (uint64_t)f->len)) {
        if (f == &first)
            inputs_break("refuses its first image at its end", 1, 0);
        *refused = true;
        return (nullptr);
    }
    is = inputs_take(w, len);
    if (is && (*len != f->len || memcmp(is, f->at, (size_t)*len)))
        inputs_break("gives another image after it went back to its first",
            (uint64_t)*len, (uint64_t)f->len);
    free(is);
    plan_turn_libraries(f == &first ? PLAN_FIRST : PLAN_LAST, true);
    *result = bridge_run_phase(w, f->phase);
    return (inputs_take(w, len));
}

static void judge_same(const uint8_t *is, int64_t len, const uint8_t *was,
    int64_t was_len)
{
    if (!is != !was || (is && (len != was_len || memcmp(is, was,
        (size_t)len))))
        inputs_break("does not run again as it ran", (uint64_t)len,
            (uint64_t)was_len);
}

static void judge_answer(int is, int was)
{
    if (is != was)
        inputs_break("gives another answer when it runs again", (uint64_t)is,
            (uint64_t)was);
}

/*
** It does the same as in the run of the part, each time, and its modules see no
** wrong place. The run from before a reload was that of other modules. A world
** that stopped in its first phase has no image after it, and then the runs have
** none either.
*/
static void judge_runs(bridge_world_t *w, const first_t *f)
{
    uint8_t *got[RERUNS] = {};
    int64_t len[RERUNS] = {};
    int result[RERUNS] = {};
    bool refused = false;

    strange = false;
    for (uint32_t i = 0; i < RERUNS; i++)
        got[i] = run_again(w, f, &len[i], &result[i], &refused);
    if (strange)
        inputs_break("shows a wrong place after it went back", 1, 0);
    if (f == &first && !first.ran)
        inputs_break("has a first image and no run of its phase", 1, 0);
    if (f == &first) {
        judge_same(got[0], len[0], first.end, first.end_len);
        judge_answer(result[0], first.result);
    }
    judge_same(got[1], len[1], got[0], len[0]);
    judge_answer(result[1], result[0]);
    inputs_count_way(refused ? INPUTS_REFUSED : f == &first ? INPUTS_AGAIN
        : INPUTS_OLDER);
    free(got[0]);
    free(got[1]);
}

/* The world has the modules of the image, with as many types. */
static bool fits(bridge_world_t *w, const first_t *f, const uint8_t *end)
{
    bool same;

    if (f->w != w || !f->at)
        return (false);
    same = (f->modules == sum_modules(w)
        && !memcmp(end + INPUTS_SHAPE, f->at + INPUTS_SHAPE, 8));
    if (!same)
        inputs_count_way(INPUTS_OTHER);
    return (same);
}

/*
** Before its end, a world goes back to its first image and runs from there,
** 2 times: nothing of its later past stays. It does so from its first image
** after the last reload, and from the one before all reloads. Then it goes on
** to its end.
*/
void inputs_rerun(bridge_world_t *w)
{
    const bool due = (first.w == w || oldest.w == w) && inputs_moves()
        && !inputs_stopped();
    int64_t len = 0;
    uint8_t *end = due ? inputs_take_due(w, &len) : nullptr;

    runs = end != nullptr;
    if (end)
        plan_turn_libraries(PLAN_LAST, false);
    if (end && fits(w, &first, end))
        judge_runs(w, &first);
    if (end && fits(w, &oldest, end))
        judge_runs(w, &oldest);
    if (end) {
        plan_turn_libraries(PLAN_LAST, true);
        if (bridge_apply_image(w, end, (uint64_t)len))
            inputs_break("refuses its last image", 1, 0);
    }
    runs = false;
    free(end);
    inputs_drop_first(w);
}
