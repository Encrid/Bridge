/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "rules_word.h"

/* The words of a declaration, in the order of bridge_declaration_t. */
enum declared_word : uint32_t { D_SIZE, D_NAME, D_NAME_LEN, D_KIND, D_BYTES,
    D_ALIGN, D_DESC, D_DESC_LEN, D_UNLOAD, D_STORAGE, D_DESTROY, D_CLONE };

/* The words of a statement of a system, then of an observer. */
enum system_word : uint32_t { S_SIZE, S_NAME, S_NAME_LEN, S_PHASE,
    S_PHASE_LEN, S_TERMS, S_TERM_COUNT, S_CHANGES, S_CHANGE_COUNT, S_BEFORE,
    S_BEFORE_COUNT, S_IDLE, S_RUN };
enum observer_word : uint32_t { O_SIZE, O_NAME, O_NAME_LEN, O_EVENTS,
    O_TERMS, O_TERM_COUNT, O_CHANGES, O_CHANGE_COUNT, O_BEFORE,
    O_BEFORE_COUNT };

/* The first word of each blob of a system: 16 words lie in a blob. */
enum blob_word : uint32_t { B_NAME = 0, B_PHASE = 16, B_CHANGES = 32,
    B_BEFORE = 48 };

/* A field of the term 0 or 1: slot, access, oper and field. */
enum term_word : uint32_t { T_SLOT, T_ACCESS, T_OPER, T_FIELD, T_NEXT };

static const word_fault_t WORD_FAULTS[] = {
    { "declare_size", word_make_struct, WORD_CALL, D_SIZE, WORD_FROM, 0, 48,
        nullptr, "declare: its statement has $v bytes, and this Bridge "
        "reads 48", false },
    { "declare_size_more", word_make_struct, WORD_CALL, D_SIZE, WORD_FROM,
        49, 99, nullptr, "declare: its statement has $v bytes, and this "
        "Bridge reads 48", false },
    { "declare_name_none", word_make_struct, WORD_CALL, D_NAME_LEN, WORD_IS,
        0, 0, nullptr, "declare: its name has 0 bytes, and a name has 1 to "
        "127", false },
    { "declare_name_long", word_make_struct, WORD_CALL, D_NAME_LEN,
        WORD_FROM, 128, 900, nullptr, "declare: its name has $v bytes, and "
        "a name has 1 to 127", false },
    { "declare_desc_outside", word_make_struct, WORD_CALL, D_DESC, WORD_OUT,
        20, 0, nullptr, "declare: a name or a descriptor lies outside the "
        "scratch arena", false },
    { "declare_desc_long", word_make_struct, WORD_CALL, D_DESC_LEN,
        WORD_FROM, ABI_SCRATCH + 1, 1 << 30, nullptr, "declare: a name or a "
        "descriptor lies outside the scratch arena", false },
    { "declare_kind", word_make_struct, WORD_CALL, D_KIND, WORD_FROM, 5,
        900, nullptr, "type '$n': its kind is $v, which is no value of enum "
        "bridge_kind", false },
    { "declare_unload", word_make_tag, WORD_CALL, D_UNLOAD, WORD_FROM, 4,
        900, nullptr, "type '$n': on_unload is $v, which is no value of "
        "enum bridge_on_unload", false },
    { "declare_storage", word_make_struct, WORD_CALL, D_STORAGE, WORD_FROM,
        7, 900, nullptr, "type '$n': its storage layout is $v, which is no "
        "value of enum bridge_storage", false },
    { "declare_destroy", word_make_struct, WORD_CALL, D_DESTROY, WORD_FROM,
        3, 900, nullptr, "type '$n': on_destroy is $v, which is no value of "
        "enum bridge_on_destroy", false },
    { "declare_clone_unset", word_make_tag, WORD_CALL, D_CLONE, WORD_IS, 0,
        0, nullptr, "type '$n': on_clone is unset", false },
    { "declare_clone", word_make_struct, WORD_CALL, D_CLONE, WORD_FROM, 3,
        900, nullptr, "type '$n': on_clone is $v, which is no value of enum "
        "bridge_on_clone", false },
    { "declare_other_destroy", word_make_again, WORD_CALL, D_DESTROY,
        WORD_IS, 2, 0, nullptr, "type '$n' states on_destroy * here, and it "
        "was declared with *", false },
    { "declare_other_clone", word_make_again, WORD_CALL, D_CLONE, WORD_IS,
        2, 0, nullptr, "type '$n' states on_clone * here, and it was "
        "declared with *", false },
    { "declare_other_kind", word_make_kinds, WORD_CALL, D_KIND, WORD_IS,
        BRIDGE_BITMASK, 0, nullptr, "type '$n' has another component layout "
        "here: *", false },
    { "declare_tag_desc", word_make_tag, WORD_CALL, D_DESC_LEN, WORD_FROM,
        1, 20, nullptr, "type '$n' is a tag, and a tag has no bytes and no "
        "descriptor", false },
    { "message_text", word_make_message, WORD_BLOB, 0, WORD_NAMED, 0, 0,
        "{ bridge_text_t t; }", "type '$n' is a message, and holds a list, "
        "a string or a reference that clears or cascades", false },
    { "nested_ref", word_make_nested, WORD_BLOB, 0, WORD_NAMED, 0, 0,
        "{ struct { bridge_items_t head; Ref items[2]; } l; }", "type '$n' "
        "holds a list whose items hold a string, a list or a reference",
        false },
    { "unknown_field", word_make_struct, WORD_BLOB, 0, WORD_NAMED, 0, 0,
        "{ Gone x; }", "type '$n': its descriptor says 'Gone', "
        "which is neither a type a field can be nor one its namespace has "
        "declared", false },
    { "field_tag", word_make_struct, WORD_BLOB, 0, WORD_NAMED, 0, 0,
        "{ Flag x; }", "type '$n': its descriptor says 'Flag', "
        "which is neither a type a field can be nor one its namespace has "
        "declared", false },
    { "declare_sets", word_make_set, WORD_CALL, D_STORAGE, WORD_IS,
        BRIDGE_SPARSE_SET, 0, nullptr, "type '$n' is one more than [budget] "
        "sparse_sets of 2", false },
    { "declare_directs", word_make_direct, WORD_CALL, D_STORAGE, WORD_IS,
        BRIDGE_DIRECT_INDEXED, 0, nullptr, "type '$n' is one more than "
        "[budget] direct_indexed of 2", false },
    { "bare_text", word_make_text, WORD_CALL, 0, WORD_SAME, 0, 0, nullptr,
        "type '$n' holds a list or a string, and [budget] heap is none",
        true },
    { "bare_message", word_make_message, WORD_CALL, 0, WORD_SAME, 0, 0,
        nullptr, "type '$n' is a message, and [budget] messages is none",
        true },
    { "bare_link", word_make_link, WORD_CALL, 0, WORD_SAME, 0, 0, nullptr,
        "type '$n' holds a reference that clears or cascades, and [budget] "
        "references is none", true },
    { "single_cascade", word_make_cascade, WORD_CALL, D_STORAGE, WORD_IS,
        BRIDGE_SINGLETON, 0, nullptr, "type '$n' is a singleton, which is "
        "never destroyed, so it holds no reference that cascades", false },
    { "system_size", word_make_system, WORD_CALL, S_SIZE, WORD_FROM, 0, 52,
        nullptr, "add_system: its statement has $v bytes, and this Bridge "
        "reads 52", false },
    { "system_name_none", word_make_system, WORD_CALL, S_NAME_LEN, WORD_IS,
        0, 0, nullptr, "system: its name has 0 bytes, and a name has 1 "
        "to 127", false },
    { "system_name_long", word_make_system, WORD_CALL, S_NAME_LEN,
        WORD_FROM, 128, 900, nullptr, "system: its name has $v bytes, "
        "and a name has 1 to 127", false },
    { "system_terms", word_make_system, WORD_CALL, S_TERMS, WORD_OUT, 16, 0,
        nullptr, "system: a name, a term or a change lies outside the "
        "scratch arena", false },
    { "system_changes", word_make_system, WORD_CALL, S_CHANGES, WORD_OUT, 4,
        0, nullptr, "system: a name, a term or a change lies outside "
        "the scratch arena", false },
    { "system_before", word_make_system, WORD_CALL, S_BEFORE, WORD_OUT, 4,
        0, nullptr, "system: before lies outside the scratch arena",
        false },
    { "system_before_count", word_make_system, WORD_CALL, S_BEFORE_COUNT,
        WORD_FROM, 2, 900, nullptr, "a system states $v systems before "
        "it, and the module registered 1", false },
    { "system_term_count", word_make_system, WORD_CALL, S_TERM_COUNT,
        WORD_FROM, 9, 900, nullptr, "a system asks for $v terms, which "
        "is more than [budget] terms of 8", false },
    { "system_idle", word_make_system, WORD_CALL, S_IDLE, WORD_FROM, 3, 900,
        nullptr, "system '$s' states idle $v, which is neither "
        "BRIDGE_IDLE_RUN nor BRIDGE_IDLE_SKIP", false },
    { "system_idle_unset", word_make_system, WORD_CALL, S_IDLE, WORD_IS, 0,
        0, nullptr, "system '$s' states idle 0, which is neither "
        "BRIDGE_IDLE_RUN nor BRIDGE_IDLE_SKIP", false },
    { "system_run", word_make_system, WORD_CALL, S_RUN, WORD_FROM, 5, 900,
        nullptr, "system '$s' states run $v, which is not *", false },
    { "system_run_unset", word_make_system, WORD_CALL, S_RUN, WORD_IS, 0, 0,
        nullptr, "system '$s' states run 0, which is not *", false },
    { "system_change_slot", word_make_system, WORD_BLOB, B_CHANGES, WORD_PAST, 0,
        900, nullptr, "change 0 of system '$s' names slot $v, which it "
        "never declared", false },
    { "system_change_alone", word_make_termless, WORD_BLOB, B_CHANGES,
        WORD_PAST, 0, 900, nullptr, "change 0 of system '$s' names slot $v, "
        "which it never declared", false },
    { "system_before_slot", word_make_system, WORD_BLOB, B_BEFORE, WORD_FROM, 1,
        900, nullptr, "before 0 of system '$s' names slot $v, which is not "
        "an earlier system", false },
    { "system_name_at", word_make_system, WORD_BLOB, B_NAME, WORD_NAMED,
        0, 0, "a@bc", "'a@bc' has '@' in it, and no system may have '@' or "
        "':' in its name", false },
    { "system_name_shutdown", word_make_system, WORD_BLOB, B_NAME,
        WORD_NAMED, 0, 0, "shutdown", "'shutdown' is a reserved name, and "
        "no system may take it", false },
    { "system_name_reload", word_make_system, WORD_BLOB, B_NAME,
        WORD_NAMED, 0, 0, "reload", "'reload' is a reserved name, and no "
        "system may take it", false },
    { "system_phase", word_make_system, WORD_BLOB, B_PHASE,
        WORD_NAMED, 0, 0, "nowhere", "a system names phase 'nowhere', which "
        "the deployment did not declare", false },
    { "system_phase_alone", word_make_alone, WORD_BLOB, B_PHASE,
        WORD_NAMED, 0, 0, "nowhere", "a system names phase 'nowhere', which "
        "the deployment did not declare", false },
    { "system_phase_long", word_make_system, WORD_BLOB, B_PHASE, WORD_NAMED,
        0, 0, "nowhere-nowhere-nowhere-nowhere-nowhere-nowhere", "a system "
        "names phase 'nowhere-nowhere-nowhere-nowhere-nowhere-', which the "
        "deployment did not declare", false },
    { "system_name_heard", word_make_second, WORD_BLOB, B_NAME, WORD_NAMED,
        0, 0, "hear", "'hear' is registered twice", false },
    { "term_slot", word_make_system, WORD_TERM, T_NEXT + T_SLOT, WORD_PAST,
        0, 900, nullptr, "term 1 of system '$s' names slot $v, which it "
        "never declared", false },
    { "term_oper", word_make_system, WORD_TERM, T_OPER, WORD_FROM, 8, 200,
        nullptr, "term 0 of system '$s': its operator is $v, and there are "
        "seven", false },
    { "term_field", word_make_system, WORD_TERM, T_FIELD, WORD_FROM, 1, 900,
        nullptr, "term 0 of system '$s': its field is $v, and only a target "
        "term follows a field", false },
    { "term_message", word_make_system, WORD_TERM, T_NEXT, WORD_SLOT,
        WORD_NOTE, 0, nullptr, "term 1 of system '$s': 'plan:Note' is a "
        "message, which only an observer of BRIDGE_ON_MESSAGE reads",
        false },
    { "term_single", word_make_system, WORD_TERM, T_SLOT, WORD_SLOT,
        WORD_ONE, 0, nullptr, "term 0 of system '$s': 'plan:One' is a "
        "singleton, and is on no entity a system walks. *", false },
    { "term_direct", word_make_system, WORD_TERM, T_SLOT, WORD_SLOT,
        WORD_DIRECT, 0, nullptr, "term 0 of system '$s': 'plan:Direct' is "
        "direct-indexed, and does not select what a system walks. *",
        false },
    { "write_link", word_make_target, WORD_TERM, T_ACCESS, WORD_IS,
        BRIDGE_WRITE, 0, nullptr, "term 0 of system '$s': 'plan:Ref' holds "
        "a reference that clears or cascades, which only an attach changes",
        false },
    { "skip_alone", word_make_skip, WORD_CALL, S_TERM_COUNT, WORD_FROM, 0,
        2, nullptr, "system '$s' skips when idle, and no term of "
        "BRIDGE_AND, BRIDGE_CHANGED or BRIDGE_OR selects a row for it",
        false },
    { "group_alone", word_make_group, WORD_CALL, S_TERM_COUNT, WORD_IS, 1,
        0, nullptr, "term 0 of system '$s' is a group of BRIDGE_OR alone, "
        "which BRIDGE_AND states", false },
    { "group_set", word_make_group, WORD_TERM, T_NEXT, WORD_SLOT, WORD_SET,
        0, nullptr, "term 1 of system '$s': 'plan:Set' is kept in no table, "
        "and a group of BRIDGE_OR selects tables", false },
    { "changed_set", word_make_changed, WORD_TERM, T_NEXT + T_OPER, WORD_IS,
        BRIDGE_CHANGED, 0, nullptr, "term * of system '$s': 'plan:Set' is "
        "kept in a sparse set, and only the term that leads the walk is of "
        "BRIDGE_CHANGED", false },
    { "bare_changed", word_make_changed, WORD_CALL, 0, WORD_SAME, 0, 0,
        nullptr, "term 0 of system '$s': BRIDGE_CHANGED "
        "needs track_changes of the deployment", true },
    { "target_first", word_make_target, WORD_TERM, T_OPER, WORD_IS,
        BRIDGE_TARGET_NOT, 0, nullptr, "term 0 of system '$s': a target "
        "term follows the closest earlier term that is not one, and there "
        "is none", false },
    { "target_optional", word_make_target, WORD_TERM, T_OPER, WORD_IS,
        BRIDGE_OPTIONAL, 0, nullptr, "term 1 of system '$s': it follows "
        "term 0, which is not of BRIDGE_AND", false },
    { "target_field", word_make_target, WORD_TERM, T_NEXT + T_FIELD,
        WORD_FROM, 1, 900, nullptr, "term 1 of system '$s': it follows "
        "reference $v of 'plan:Ref', which holds 1 that clear or cascade",
        false },
    { "target_none", word_make_target, WORD_TERM, T_SLOT, WORD_SLOT,
        WORD_POS, 0, nullptr, "term 1 of system '$s': it follows reference "
        "0 of 'plan:Pos', which holds 0 that clear or cascade", false },
    { "target_changed", word_make_follow, WORD_TERM, 2 * T_NEXT + T_OPER,
        WORD_IS, BRIDGE_CHANGED, 0, nullptr, "system '$s': a change of a "
        "target is no change of the walked table, so a system with a target "
        "term has no term of BRIDGE_CHANGED", false },
    { "observer_size", word_make_observer, WORD_CALL, O_SIZE, WORD_FROM, 0,
        40, nullptr, "observe: its statement has $v bytes, and this Bridge "
        "reads 40", false },
    { "observer_events", word_make_observer, WORD_CALL, O_EVENTS, WORD_FROM,
        16, 900, nullptr, "observe: its events are unset, or name one there "
        "is not", false },
    { "observer_name", word_make_observer, WORD_BLOB, B_NAME,
        WORD_NAMED, 0, 0, "a:bc", "'a:bc' has ':' in it, and no observer "
        "may have '@' or ':' in its name", false },
    { "observer_before", word_make_observer, WORD_CALL, O_BEFORE_COUNT,
        WORD_FROM, 1, 900, nullptr, "observer: before lies outside the "
        "scratch arena", false },
    { "observer_changed", word_make_observer, WORD_TERM, T_OPER, WORD_IS,
        BRIDGE_CHANGED, 0, nullptr, "term 0 of observer '$s': an observer "
        "hears no write in place, so it has no term of BRIDGE_CHANGED",
        false },
    { "observer_target", word_make_observer, WORD_TERM, T_NEXT + T_OPER,
        WORD_IS, BRIDGE_TARGET_AND, 0, nullptr, "term 1 of observer '$s': an "
        "observer hears the components of its own entity, so it has no "
        "target term", false },
    { "observer_message", word_make_observer, WORD_TERM, T_SLOT, WORD_SLOT,
        WORD_NOTE, 0, nullptr, "term 0 of observer '$s': 'plan:Note' is a "
        "message, which only an observer of BRIDGE_ON_MESSAGE reads",
        false },
    { "hearer_events", word_make_hearer, WORD_CALL, O_EVENTS, WORD_FROM, 9,
        7, nullptr, "observe: BRIDGE_ON_MESSAGE is heard alone, with one "
        "term", false },
    { "hearer_terms", word_make_hearer, WORD_CALL, O_TERM_COUNT, WORD_IS, 2,
        0, nullptr, "observe: BRIDGE_ON_MESSAGE is heard alone, with one "
        "term", false },
    { "hearer_write", word_make_hearer, WORD_TERM, T_ACCESS, WORD_IS,
        BRIDGE_WRITE, 0, nullptr, "term 0 of observer '$s': an observer of "
        "BRIDGE_ON_MESSAGE reads its message, with BRIDGE_AND and "
        "BRIDGE_READ", false },
    { "hearer_optional", word_make_hearer, WORD_TERM, T_OPER, WORD_FROM, 2,
        2, nullptr, "term 0 of observer '$s': an observer of "
        "BRIDGE_ON_MESSAGE reads its message, with BRIDGE_AND and "
        "BRIDGE_READ", false },
    { "hearer_component", word_make_hearer, WORD_TERM, T_SLOT, WORD_SLOT,
        WORD_POS, 0, nullptr, "term 0 of observer '$s': an observer of "
        "BRIDGE_ON_MESSAGE hears a message, and 'plan:Pos' is none", false }
};

uint32_t word_faults(const word_fault_t **faults)
{
    *faults = WORD_FAULTS;
    return (sizeof(WORD_FAULTS) / sizeof(*WORD_FAULTS));
}
