/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "storage_apply.h"
#include "storage_change.h"
#include "storage_forget.h"
#include "storage_list.h"
#include "storage_ref_close.h"
#include "storage_runs.h"
#include "storage_settle.h"
#include "storage_write.h"

static void fold_all(storage_t *r)
{
    module_t *m;
    uint32_t at;
    uint32_t end;

    reset_marks(r);
    m = take_next_run(r, &at, &end);
    while (m) {
        fold_run(r, m, at, end);
        m = take_next_run(r, &at, &end);
    }
}

static void write_all(storage_t *r)
{
    module_t *m;
    change_t ch;
    uint32_t at;
    uint32_t end;

    reset_marks(r);
    m = take_next_run(r, &at, &end);
    while (m) {
        while (at < end) {
            memcpy(&ch, m->queue + at, sizeof(ch));
            apply_change(r, m, &ch, m->queue + at + sizeof(ch));
            at += BRIDGE_CHANGE_BYTES(ch.size);
        }
        m = take_next_run(r, &at, &end);
    }
}

void storage_apply(storage_t *r)
{
    if (r->w->messages_fresh)
        r->w->message_used = 0;
    r->w->messages_fresh = false;
    heap_settle(&r->w->heap);
    fold_all(r);
    reserve_all(r);
    tell_all(r);
    storage_place_clones(r);
    storage_doom_changed(r);
    place_all(r);
    write_all(r);
    storage_settle_refs(r);
    settle_all(r);
    storage_doom_left(r);
    storage_doom(r);
}
