/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdlib.h>

#include "bridge_cut.h"
#include "reload.h"

static int try_rows(reloading_t *reloads, const reload_rows_t *v)
{
    if (!v->total || BRIDGE_CUT(reload_untried))
        return (0);
    return (reload_refuse_move(reloads, storage_try_moves(v->moving),
        v->total));
}

static int make_rows(reloading_t *reloads, const reload_rows_t *v, bool beside)
{
    backend_err_t err;

    if (!v->total || !reload_refuse_move(reloads, storage_convert(v->moving),
        v->total))
        return (0);
    if (!beside)
        return (1);
    err = reloads->err;
    return (reload_blame_end(reloads, err.text));
}

static int move_rows(reloading_t *reloads, uint32_t count, reload_rows_t *v)
{
    bool beside = !reloads->ended;

    if (reload_open_rows(reloads, count, v))
        return (1);
    if (beside && BRIDGE_CUT(reload_moves_first))
        return (make_rows(reloads, v, false)
            || reload_end_olds(reloads, count));
    if (beside && (try_rows(reloads, v) || reload_end_olds(reloads, count)))
        return (1);
    return (make_rows(reloads, v, beside));
}

int reload_move_rows(reloading_t *reloads, uint32_t count)
{
    reload_rows_t v = {};
    int failed = reload_check_left(reloads, count, &reloads->err);

    if (!failed)
        failed = move_rows(reloads, count, &v);
    storage_close_moves(v.moving);
    free(v.moves);
    free(v.whole);
    for (uint32_t i = 0; !failed && i < count; i++)
        reload_settle(reloads[i].w, reloads[i].n);
    return (failed);
}
