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
constexpr uint32_t AT_SHAPE = 32;

/*
** The first image of a world with its modules of now, a phase of it, and the
** image and the answer after that phase.
*/
static struct {
    const void *w;
    uint8_t *at;
    int64_t len;
    uint8_t *end;
    int64_t end_len;
    int result;
    char phase[PHASE];
    uint32_t modules;
    bool runs;
    bool strange;
    bool once;
    bool reloaded;
    bool ran;
} first;

/*
** A module of the part counts its runs in its own memory, which no image has,
** and acts by that count. So a second run is another one. A module of a plan
** does so too, but it goes back with its world: plan_turn_libraries.
*/
void inputs_run_once(bool once)
{
    first.once = once;
    inputs_meet(!once);
}

void inputs_drop_first(const bridge_world_t *w)
{
    if (first.w != w)
        return;
    free(first.at);
    free(first.end);
    first.at = first.end = nullptr;
    first.w = nullptr;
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

/* A module can have other types after a reload, and then refuse the image. */
void inputs_note_reload(const bridge_world_t *w)
{
    first.reloaded |= first.w == w;
}

/* Keeps the image of a world before its first phase with these modules. */
void inputs_keep_first(bridge_world_t *w, const char *phase)
{
    if (first.at || !phase || strlen(phase) >= PHASE || !inputs_moves()
        || first.once || inputs_stopped())
        return;
    plan_turn_libraries(PLAN_FIRST, false);
    first.at = inputs_take(w, &first.len);
    first.w = w;
    first.reloaded = false;
    first.ran = false;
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
    first.strange |= first.runs && !strncmp(text, "strange memory", 14);
    return (first.runs);
}

/*
** The world goes back to its first image, and runs its first phase again. After
** a reload, its modules have the plan that they have at the end of the world.
*/
static uint8_t *run_again(bridge_world_t *w, int64_t *len, int *result)
{
    uint8_t *is;

    if (bridge_apply_image(w, first.at, (uint64_t)first.len)) {
        if (!first.reloaded)
            inputs_break("refuses its first image at its end", 1, 0);
        return (nullptr);
    }
    is = inputs_take(w, len);
    if (is && (*len != first.len || memcmp(is, first.at, (size_t)*len)))
        inputs_break("gives another image after it went back to its first",
            (uint64_t)*len, (uint64_t)first.len);
    free(is);
    plan_turn_libraries(first.reloaded ? PLAN_LAST : PLAN_FIRST, true);
    *result = bridge_run_phase(w, first.phase);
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
** It does the same as in its first run, each time, and its modules see no wrong
** place. After a reload, its modules are others than in that run.
*/
static void judge_runs(bridge_world_t *w)
{
    uint8_t *got[RERUNS] = {};
    int64_t len[RERUNS] = {};
    int result[RERUNS] = {};

    first.strange = false;
    for (uint32_t i = 0; i < RERUNS; i++)
        got[i] = run_again(w, &len[i], &result[i]);
    if (first.strange)
        inputs_break("shows a wrong place after it went back", 1, 0);
    if (!first.reloaded && first.end) {
        judge_same(got[0], len[0], first.end, first.end_len);
        judge_answer(result[0], first.result);
    }
    judge_same(got[1], len[1], got[0], len[0]);
    judge_answer(result[1], result[0]);
    if (got[0] && got[1])
        inputs_count_way(INPUTS_AGAIN);
    free(got[0]);
    free(got[1]);
}

/*
** Before its end, a world goes back to its first image and runs from there,
** 2 times: nothing of its later past stays. Then it goes on to its end.
*/
void inputs_rerun(bridge_world_t *w)
{
    const bool due = first.w == w && first.at && inputs_moves()
        && !inputs_stopped();
    int64_t len = 0;
    uint8_t *end = due ? inputs_take(w, &len) : nullptr;

    if (end && first.modules == sum_modules(w)
        && !memcmp(end + AT_SHAPE, first.at + AT_SHAPE, 8)) {
        first.runs = true;
        plan_turn_libraries(PLAN_LAST, false);
        judge_runs(w);
        plan_turn_libraries(PLAN_LAST, true);
        if (bridge_apply_image(w, end, (uint64_t)len))
            inputs_break("refuses its last image", 1, 0);
        first.runs = false;
    }
    free(end);
    inputs_drop_first(w);
}
