/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "rules_abi.h"

/*
** Each fault of 1 field of 1 call, by its name, its plan and its places.
** A place is a choice that each seed reaches: below the scratch or across
** its end, or a call at init or in act.
*/
static const abi_fault_t ABI_FAULTS[] = {
    { "declare_other_layout", abi_make_other_layout, 1 },
    { "declare_storage", abi_make_storage, 2 },
    { "declare_ungranted", abi_make_ungranted, 1 },
    { "singleton_keep", abi_make_singleton_keep, 1 },
    { "tag_bytes", abi_make_tag_bytes, 1 },
    { "declare_name_outside", abi_make_name_outside, 2 },
    { "kind_unset", abi_make_kind_unset, 1 },
    { "name_zero", abi_make_name_zero, 1 },
    { "no_namespace", abi_make_no_namespace, 1 },
    { "on_destroy_unset", abi_make_on_destroy_unset, 1 },
    { "on_unload_unset", abi_make_on_unload_unset, 1 },
    { "declare_late", abi_make_declare_late, 1 },
    { "size_other", abi_make_size_other, 1 },
    { "declare_unread", abi_make_unread, 1 },
    { "declare_stated_outside", abi_make_declare_stated, 2 },
    { "add_system_stated_outside", abi_make_add_system_stated, 2 },
    { "observe_stated_outside", abi_make_observe_stated, 2 },
    { "term_write_ungranted", abi_make_term_write, 1 },
    { "change_ungranted", abi_make_change_ungranted, 1 },
    { "many_changes", abi_make_many_changes, 1 },
    { "name_twice", abi_make_name_twice, 1 },
    { "add_system_late", abi_make_add_system_late, 1 },
    { "observe_late", abi_make_observe_late, 1 },
    { "events_unset", abi_make_events_unset, 1 },
    { "subscriber_outside", abi_make_subscriber_outside, 2 },
    { "phase_outside", abi_make_phase_outside, 2 },
    { "access_neither", abi_make_access_neither, 1 },
    { "access_unset", abi_make_access_unset, 1 },
    { "oper_unset", abi_make_oper_unset, 1 },
    { "observe_no_term", abi_make_no_term, 1 },
    { "reserved_name", abi_make_reserved_name, 1 },
    { "alloc_none", abi_make_alloc_none, 2 },
    { "tag_value", abi_make_tag_value, 2 },
    { "attach_ungranted", abi_make_attach_ungranted, 2 },
    { "value_outside", abi_make_value_outside, 2 },
    { "alloc_exhausted", abi_make_alloc_exhausted, 2 },
    { "spawn_used_up", abi_make_spawn_used_up, 2 },
    { "spawn_none", abi_make_spawn_none, 2 },
    { "storage_message", abi_make_storage_message, 1 }
};

uint32_t abi_faults(const abi_fault_t **faults)
{
    *faults = ABI_FAULTS;
    return (sizeof(ABI_FAULTS) / sizeof(*ABI_FAULTS));
}
