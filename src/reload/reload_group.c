/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>

#include "bridge_cut.h"
#include "bridge_inside.h"
#include "reload.h"

static int validate_group(bridge_world_t *w, reloading_t *reloads,
    uint32_t count)
{
    uint32_t i = 0;

    if (reload_check_twice(w, reloads, count)
        || reload_check_stop(reloads, count))
        return (1);
    while (i < count) {
        if (reload_check(&reloads[i]))
            return (1);
        if (!(reloads[i].on->capabilities & BACKEND_SIDE_BY_SIDE))
            return (reload_refuse(&reloads[i], "a group needs every module on "
                "a backend that reloads side by side"));
        reloads[i].old->regrouping = true;
        i++;
    }
    reload_lead(reloads, count);
    return (0);
}

static uint32_t start_members(bridge_world_t *w, reloading_t *reloads,
    uint32_t count)
{
    uint32_t i = 0;

    for (; i < count; i++) {
        if (reload_make_record(&reloads[i]))
            return (i);
        reload_take_cursors(&reloads[i]);
        reload_retire(&reloads[i]);
        reloads[i].n->reloads = reloads[i].old;
        if (module_start(reloads[i].n, &(module_start_t){ reloads[i].a,
            reloads[i].demands, "reload" }, &reloads[i].err))
            break;
        reloads[i].old->anew = reloads[i].n;
    }
    if (i < count) {
        if (reloads[i].n->priv)
            block_drain(w, reloads[i].n);
        reload_refuse(&reloads[i], "%s", reloads[i].err.text);
        reload_undo_member(w, &reloads[i]);
    }
    return (i);
}

static int group_fail(bridge_world_t *w, reloading_t *reloads, uint32_t done,
    uint32_t count)
{
    char why[256] = "";
    bool ended = count && reloads->ended;

    if (!count)
        say_error(w, "no module of the group is reloaded: %s",
            "the group is empty");
    while (done)
        reload_undo_member(w, &reloads[--done]);
    for (uint32_t i = 0; i < count; i++) {
        reload_give_back(&reloads[i]);
        if (reloads[i].old)
            reloads[i].old->regrouping = false;
    }
    (void)schedule_build(w, why, sizeof(why));
    free(reloads);
    if (!ended)
        return (1);
    w->layout_moved = 1;
    block_barrier(w);
    return (1);
}

static int commit(bridge_world_t *w, reloading_t *reloads, uint32_t count)
{
    char why[256] = "";
    int failed = schedule_build(w, why, sizeof(why));

    if (!failed && reload_move_rows(reloads, count)) {
        failed = 1;
        snprintf(why, sizeof(why), "%s", reloads->err.text);
    }
    if (failed)
        say_error(w, "no module of the group is reloaded: %s", why);
    for (uint32_t i = 0; !failed && i < count; i++)
        reload_swap(&reloads[i]);
    return (failed);
}

int bridge_reload_group_now(bridge_world_t *w,
    const bridge_artifact_t *artifacts, uint32_t count)
{
    reloading_t *reloads = count ? calloc(count, sizeof(*reloads)) : nullptr;
    uint32_t done;

    if (count && !reloads)
        return (bridge_lacks(w, nullptr, "a group reload's records"));
    reload_order(w, reloads, artifacts, count);
    if (!count || validate_group(w, reloads, count)
        || reload_grow_shares(reloads, count)
        || reload_apply_waiting(reloads, count))
        return (group_fail(w, reloads, 0, count));
    reload_note_types(reloads);
    done = start_members(w, reloads, count);
    if (done < count || commit(w, reloads, count))
        return (group_fail(w, reloads, done, count));
    for (uint32_t i = 0; i < count; i++)
        if (bridge_is_repair(w, reloads[i].a->cfg.identity))
            bridge_resume(w, reloads[i].n);
    free(reloads);
    block_barrier(w);
    return (0);
}
