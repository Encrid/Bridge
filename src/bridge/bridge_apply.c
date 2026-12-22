/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "block.h"
#include "bridge_inside.h"
#include "say.h"
#include "schedule.h"

static void note_work(bridge_world_t *w, module_t *m)
{
    bool was = m->working;

    m->working = false;
    if (was)
        block_note_work(w, m);
}

static void rebuild_work(bridge_world_t *w)
{
    w->work = nullptr;
    for (module_t *m = w->modules; m; m = m->next) {
        note_work(w, m);
        for (uint32_t i = 0; m->workers && i + 1u < m->split; i++)
            note_work(w, m->workers[i]);
    }
    block_sort_work(w);
}

static int apply_now(bridge_world_t *w, const void *at, uint64_t len)
{
    char why[256] = "";
    enum storage_applied done = storage_apply_any(w->storage, at, len, why);

    if (done != STORAGE_APPLIED)
        say_error(w, "the image is refused: %s", why);
    if (done == STORAGE_REFUSED)
        return (1);
    rebuild_work(w);
    schedule_mark_all(w);
    (void)schedule_build(w, why, sizeof(why));
    w->layout_moved = 1;
    block_publish_all(w);
    storage_end_publish(w->storage);
    if (w->validate)
        storage_validate_baseline(w->storage);
    w->layout_moved = 0;
    if (done == STORAGE_APPLIED)
        storage_follow(w->storage);
    return (done != STORAGE_APPLIED);
}

int bridge_apply_image(bridge_world_t *w, const void *at, uint64_t len)
{
    bool owner;
    int result = -1;

    if (!at || !bridge_enter(w, &owner))
        return (-1);
    if (owner && !bridge_check_call(w, nullptr))
        result = apply_now(w, at, len);
    bridge_leave(w, owner);
    return (result);
}

int bridge_seed_image(bridge_world_t *w, const void *at, uint64_t len)
{
    char why[256] = "a seed needs a world with no modules";
    bool owner;
    int result = -1;

    if (!at || !bridge_enter(w, &owner))
        return (-1);
    if (owner && !bridge_check_call(w, nullptr))
        result = w->modules || storage_seed_image(w->storage, at, len, why);
    if (result > 0)
        say_error(w, "the seed is refused: %s", why);
    bridge_leave(w, owner);
    return (result);
}
