/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "abi.h"

constexpr uint32_t ABI_ENTRY_COUNT = 15;
constexpr enum backend_type I = BACKEND_I32;
constexpr enum backend_type L = BACKEND_I64;

static const abi_entry_t ABI_ENTRIES[ABI_ENTRY_COUNT] = {
    { "declare", abi_declare, { I }, 1, { I }, 1 },
    { "add_system", abi_add_system, { I }, 1, { I }, 1 },
    { "observe", abi_observe, { I }, 1, { I }, 1 },
    { "spawn", abi_spawn, {}, 0, { L }, 1 },
    { "destroy", abi_destroy_now, { L }, 1, {}, 0 },
    { "attach", abi_attach_now, { L, I, I }, 3, {}, 0 },
    { "detach", abi_detach_now, { L, I }, 2, {}, 0 },
    { "alloc", abi_alloc_whole, { I }, 1, { I }, 1 },
    { "describe", abi_describe, { I }, 1, { I }, 1 },
    { "find", abi_find_whole, { I }, 1, { I }, 1 },
    { "queued", abi_queued, { I, I }, 2, { I }, 1 },
    { "holders", abi_holders, { I }, 1, { I }, 1 },
    { "clone", abi_clone_now, { I }, 1, { I }, 1 },
    { "resize", abi_resize_now, { I }, 1, {}, 0 },
    { "send", abi_send_now, { I, I }, 2, {}, 0 }
};

int abi_define(module_t *m, backend_err_t *err)
{
    const abi_entry_t *e = ABI_ENTRIES;
    backend_sig_t sig = {};
    backend_entry_t entry = { .ns = BRIDGE_NAMESPACE, .ud = m, .sig = &sig };
    uint32_t i = 0;

    while (i < ABI_ENTRY_COUNT) {
        sig.params = e[i].params;
        sig.param_count = e[i].param_count;
        sig.results = e[i].results;
        sig.result_count = e[i].result_count;
        entry.field = e[i].name;
        entry.fn = e[i].fn;
        if (m->on->api.define_func(m->instance, &entry, err))
            return (1);
        i++;
    }
    return (0);
}
