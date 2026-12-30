/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef BRIDGE_SRC_ABI_H
    #define BRIDGE_SRC_ABI_H

    #include "bridge_cut.h"
    #include "inside.h"

typedef struct {
    const char *name;
    backend_fn_t fn;
    enum backend_type params[3];
    uint32_t param_count;
    enum backend_type results[1];
    uint32_t result_count;
} abi_entry_t;

static inline storage_type_t *abi_rows_of(const declared_type_t *c)
{
    return (c->replaces && !BRIDGE_CUT(rows_of_new) ? c->replaces->type
        : c->type);
}

int abi_check_name(module_t *m, const char *what, const char *name,
    uint32_t len);

[[gnu::format(printf, 2, 3)]] int abi_refuse(module_t *m, const char *format,
    ...);

[[nodiscard]] int abi_define(module_t *m, backend_err_t *err);

[[nodiscard]] bool abi_marks(module_t *m, uint32_t more);

void abi_take_range(module_t *from, uint64_t len);

const void *abi_read_value(module_t *m, const declared_type_t *c,
    uint64_t at);

void abi_park(bridge_world_t *w, bridge_system_t *s);

void abi_unpark(bridge_world_t *w, bridge_system_t *s);

void abi_hear(void *ctx, uint64_t id, enum bridge_event event,
    const uint32_t *olds);
void abi_keep_removed(bridge_system_t *s, uint32_t k, const uint32_t *olds,
    bool fresh);

int abi_declare(void *ud, const uint64_t *at, uint64_t *r);
int abi_add_system(void *ud, const uint64_t *at, uint64_t *r);
int abi_observe(void *ud, const uint64_t *at, uint64_t *r);

int abi_spawn(void *ud, const uint64_t *a, uint64_t *r);
int abi_destroy(void *ud, const uint64_t *a, uint64_t *r);
declared_type_t *abi_check_written(module_t *m, uint64_t slot,
    const char *entry);

int abi_resize(void *ud, const uint64_t *a, uint64_t *r);
int abi_send(void *ud, const uint64_t *a, uint64_t *r);
int abi_check_events(module_t *m, const bridge_observer_statement_t *o);

int abi_queue_lists(module_t *m, change_t *ch, const uint8_t *value);

int abi_attach(void *ud, const uint64_t *a, uint64_t *r);
int abi_detach(void *ud, const uint64_t *a, uint64_t *r);
int abi_alloc(void *ud, const uint64_t *a, uint64_t *r);
int abi_describe(void *ud, const uint64_t *a, uint64_t *r);

int abi_find(void *ud, const uint64_t *a, uint64_t *r);

int abi_alloc_whole(void *ud, const uint64_t *a, uint64_t *r);

int abi_find_whole(void *ud, const uint64_t *a, uint64_t *r);

int abi_queued(void *ud, const uint64_t *a, uint64_t *r);

int abi_holders(void *ud, const uint64_t *a, uint64_t *r);

int abi_clone(void *ud, const uint64_t *a, uint64_t *r);

int abi_check_rows(module_t *m, const declared_type_t *c);
void abi_count_losses(module_t *m);

int abi_check_clone(module_t *m, const bridge_clone_t *c);

int abi_apply_now(module_t *m, int refused);
int abi_destroy_now(void *ud, const uint64_t *a, uint64_t *r);
int abi_attach_now(void *ud, const uint64_t *a, uint64_t *r);
int abi_detach_now(void *ud, const uint64_t *a, uint64_t *r);
int abi_clone_now(void *ud, const uint64_t *a, uint64_t *r);
int abi_resize_now(void *ud, const uint64_t *a, uint64_t *r);
int abi_send_now(void *ud, const uint64_t *a, uint64_t *r);

const void *abi_get_stated(module_t *m, uint64_t at, uint32_t len,
    const char *entry);
bool abi_declares(const module_t *m, const declared_type_t *c);
void abi_hold_asked(module_t *m);
bool abi_has_spans(const module_t *m, uint32_t types);
int abi_check_spans(module_t *m, uint32_t types, uint32_t systems,
    uint32_t observers);
bool abi_make_slots(module_t *m);
bool abi_may_hold(const module_t *m, const declared_type_t *c, bool write);
const declared_type_t *abi_get_relaid(const declared_type_t *c);

void abi_list_types(bridge_world_t *w);
void *abi_grow_types(bridge_world_t *w);

#endif
