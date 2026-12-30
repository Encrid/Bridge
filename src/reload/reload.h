/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef BRIDGE_SRC_RELOAD_H
    #define BRIDGE_SRC_RELOAD_H

    #include "module.h"

typedef struct {
    uint32_t ids;
    uint32_t next;
    uint32_t at;
    uint32_t left;
} reload_taken_t;

typedef struct {
    bridge_world_t *w;
    const bridge_artifact_t *a;
    open_backend_t *on;
    enum backend_capability demands;
    module_t *old;
    module_t *n;
    uint32_t extra;
    uint32_t extra_at;
    range_t last;
    bool in_place;
    bool ended;
    bool kept;
    uint32_t types_from;
    backend_err_t err;
} reloading_t;

typedef struct {
    storage_move_t *moves;
    storage_run_t *whole;
    storage_moving_t *moving;
    uint32_t total;
} reload_rows_t;

[[gnu::format(printf, 2, 3)]] int reload_refuse(const reloading_t *r,
    const char *format, ...);

void reload_order(bridge_world_t *w, reloading_t *reloads,
    const bridge_artifact_t *artifacts, uint32_t count);

[[nodiscard]] int reload_check_twice(bridge_world_t *w,
    const reloading_t *reloads, uint32_t count);

[[nodiscard]] int reload_apply_waiting(const reloading_t *reloads,
    uint32_t count);

void reload_lead(reloading_t *reloads, uint32_t count);

void reload_reach(bridge_world_t *w, uint32_t levels);

[[nodiscard]] int reload_check_left(const reloading_t *reloads,
    uint32_t count, backend_err_t *err);

[[nodiscard]] int reload_check_stop(const reloading_t *reloads,
    uint32_t count);

[[nodiscard]] int reload_check(reloading_t *r);

[[nodiscard]] int reload_grow_shares(reloading_t *reloads, uint32_t count);

void reload_give_back(reloading_t *r);

[[nodiscard]] int reload_make_record(reloading_t *r);

void reload_take_cursors(reloading_t *r);

reload_taken_t reload_get_taken(const module_t *n);

void reload_return_cursors(reloading_t *r, const reload_taken_t *taken);

bool reload_moves_here(const reloading_t *reloads, uint32_t i, uint32_t j);

void reload_note_types(reloading_t *first);
void reload_end_old(reloading_t *r);
int reload_blame_end(reloading_t *r, const char *why);
[[nodiscard]] int reload_end_olds(reloading_t *reloads, uint32_t count);

[[nodiscard]] int reload_check_ended(reloading_t *reloads, uint32_t count);

[[nodiscard]] int reload_refuse_move(reloading_t *r,
    enum storage_moved moved, uint32_t count);

[[nodiscard]] int reload_open_rows(reloading_t *reloads, uint32_t count,
    reload_rows_t *v);

[[nodiscard]] int reload_move_rows(reloading_t *reloads, uint32_t count);

int reload_fail(reloading_t *r);

void reload_retire(reloading_t *r);

void reload_swap(reloading_t *r);

void reload_undo(reloading_t *r);

void reload_undo_member(bridge_world_t *w, reloading_t *r);

void reload_settle(bridge_world_t *w, module_t *n);

#endif
