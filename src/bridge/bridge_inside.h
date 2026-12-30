/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef BRIDGE_SRC_BRIDGE_INSIDE_H
    #define BRIDGE_SRC_BRIDGE_INSIDE_H

    #include "inside.h"

[[nodiscard]] int bridge_take_keys(bridge_world_t *w,
    const bridge_config_t *cfg);

[[nodiscard]] int bridge_take_gap(bridge_world_t *w,
    const bridge_config_t *cfg);

[[nodiscard]] int bridge_take_clock(bridge_world_t *w,
    const bridge_config_t *cfg);

uint64_t bridge_now(bridge_world_t *w);

void bridge_say_clock(bridge_world_t *w);

void bridge_flush_clock(bridge_world_t *w);

[[nodiscard]] int bridge_open_backends(bridge_world_t *w,
    const bridge_config_t *cfg);

[[nodiscard]] int bridge_open_backend(bridge_world_t *w,
    const bridge_config_t *cfg, uint32_t i);

[[nodiscard]] int bridge_name_phases(bridge_world_t *w,
    const bridge_config_t *cfg);

uint32_t bridge_find_phase(char *const *names, uint32_t count,
    const char *name, size_t len);

size_t bridge_get_stem_length(const char *identity);

[[nodiscard]] int bridge_take_ranges(bridge_world_t *w,
    const bridge_config_t *cfg);

uint32_t bridge_find_range(const bridge_world_t *w, const char *stem);

const module_t *bridge_find_pinned(const bridge_world_t *w);

[[nodiscard]] bool bridge_enter(bridge_world_t *w, bool *owner);

[[nodiscard]] static inline bool bridge_own(bridge_world_t *w)
{
    bool owner;

    (void)bridge_enter(w, &owner);
    return (owner);
}

void bridge_leave(bridge_world_t *w, bool owner);

[[nodiscard]] int bridge_check_entry(bridge_world_t *w);

bool bridge_is_repair(const bridge_world_t *w, const char *repairing);

[[nodiscard]] int bridge_check_call(bridge_world_t *w, const char *repairing);

module_t *bridge_find_writer(bridge_world_t *w, const char *identity);

int bridge_stage_value(module_t *m, const declared_type_t *c,
    const uint8_t *value);
int bridge_send_edit(module_t *m, const bridge_edit_t *e, uint64_t slot);

[[nodiscard]] int bridge_check_toggle(module_t *m, const bridge_edit_t *e,
    uint64_t slot);

[[nodiscard]] int bridge_apply_toggles(bridge_world_t *w, const module_t *m,
    const bridge_edit_t *edits, uint32_t count);

[[nodiscard]] int bridge_say_skipped(bridge_world_t *w, module_t *m);

void bridge_give_turns(bridge_world_t *w, uint32_t turns, uint32_t barriers);

[[nodiscard]] int bridge_load_now(bridge_world_t *w,
    const bridge_artifact_t *a);

[[nodiscard]] int bridge_unload_now(bridge_world_t *w, const char *identity);

[[nodiscard]] int bridge_reload_now(bridge_world_t *w,
    const bridge_artifact_t *a);

[[nodiscard]] int bridge_reload_group_now(bridge_world_t *w,
    const bridge_artifact_t *artifacts, uint32_t count);

[[nodiscard]] int bridge_run_phase_now(bridge_world_t *w, const char *name);

[[nodiscard]] int bridge_set_order_now(bridge_world_t *w,
    const bridge_order_t *pairs, uint32_t count);

int bridge_list_modules_now(bridge_world_t *w, bridge_module_info_t *out,
    int max);

void bridge_usage_now(bridge_world_t *w, bridge_budget_t *used,
    bridge_budget_t *most);

int bridge_module_usage_now(bridge_world_t *w, bridge_module_usage_row_t *out,
    int max);

void bridge_stop(bridge_world_t *w, const char *identity, const char *what);

void bridge_resume(bridge_world_t *w, const module_t *m);

void bridge_give_up(bridge_world_t *w, const module_t *m);

#endif
