/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "rules_word.h"

/* The words of each call of act, after the entry and the time. */
enum call_word : uint32_t { C_ID, C_SLOT, C_AT };
enum send_word : uint32_t { M_SLOT, M_AT };
enum clone_word : uint32_t { N_SIZE, N_COUNT, N_FROM, N_OUT };
enum resize_word : uint32_t { R_SIZE, R_SLOT, R_LOW, R_HIGH, R_FIELD,
    R_ROOM };
enum holders_word : uint32_t { H_SIZE, H_SLOT, H_LOW, H_HIGH, H_OUT };
enum queued_word : uint32_t { Q_AT };
enum lookup_word : uint32_t { L_SIZE, L_NAME, L_NAME_LEN, L_INDEX, L_OUT };
enum value_word : uint32_t { V_AT, V_COUNT };

static const word_fault_t CALL_FAULTS[] = {
    { "attach_slot", word_make_attach, WORD_CALL, C_SLOT, WORD_PAST, 0,
        900, nullptr, "attach names slot $v, which it never declared",
        false },
    { "attach_message", word_make_attach, WORD_CALL, C_SLOT, WORD_SLOT,
        WORD_NOTE, 0, nullptr, "attach: 'plan:Note' is a message, which no "
        "entity carries", false },
    { "attach_single", word_make_attach, WORD_CALL, C_SLOT, WORD_SLOT,
        WORD_ONE, 0, nullptr, "attach: 'plan:One' is a singleton, and its "
        "id is 0", false },
    { "attach_none", word_make_attach, WORD_CALL, C_ID, WORD_IS, 0, 0,
        nullptr, "attach: the id 0 is no entity, and 'plan:Pos' is not a "
        "singleton", false },
    { "attach_unstated", word_make_attach, WORD_CALL, C_SLOT, WORD_SLOT,
        WORD_MUTE, 0, nullptr, "system 'act' may not attach 'plan:Mute': it "
        "is not among the changes it stated", false },
    { "attach_room", word_make_attach, WORD_CHANGES, 0, WORD_FROM, 8, 24,
        nullptr, "its changes of $v bytes are used up", false },
    { "attach_no_room", word_make_attach, WORD_CHANGES, 0, WORD_IS,
        (uint32_t)BRIDGE_NONE, 0, nullptr, "it stated that it queues no "
        "change", false },
    { "items_past", word_make_items, WORD_BLOB, V_COUNT, WORD_FROM, 5, 900,
        nullptr, "attach: the list at byte 0 of 'plan:List' counts $v "
        "items, and its room in the row holds 4", false },
    { "items_outside", word_make_items, WORD_BLOB, V_AT, WORD_OUT, 4, 0,
        nullptr, "attach: the items of the list at byte 0 of 'plan:List' "
        "lie outside the scratch arena", false },
    { "items_changes", word_make_items, WORD_CHANGES, 0, WORD_FROM, 8, 32,
        nullptr, "its changes of $v bytes are used up", false },
    { "detach_slot", word_make_detach, WORD_CALL, C_SLOT, WORD_PAST, 0,
        900, nullptr, "detach names slot $v, which it never declared",
        false },
    { "detach_none", word_make_detach, WORD_CALL, C_ID, WORD_IS, 0, 0,
        nullptr, "detach: the id 0 is no entity, and 'plan:Pos' is not a "
        "singleton", false },
    { "detach_message", word_make_detach, WORD_CALL, C_SLOT, WORD_SLOT,
        WORD_NOTE, 0, nullptr, "detach: 'plan:Note' is a message, which no "
        "entity carries", false },
    { "detach_unstated", word_make_detach, WORD_CALL, C_SLOT, WORD_SLOT,
        WORD_MUTE, 0, nullptr, "system 'act' may not detach 'plan:Mute': it "
        "is not among the changes it stated", false },
    { "destroy_none", word_make_destroy, WORD_CALL, C_ID, WORD_IS, 0, 0,
        nullptr, "destroy: the id 0 is no entity", false },
    { "send_slot", word_make_send, WORD_CALL, M_SLOT, WORD_PAST, 0, 900,
        nullptr, "send names slot $v, which it never declared", false },
    { "send_component", word_make_send, WORD_CALL, M_SLOT, WORD_SLOT,
        WORD_POS, 0, nullptr, "send: 'plan:Pos' is no message", false },
    { "send_unstated", word_make_send, WORD_CALL, M_SLOT, WORD_SLOT,
        WORD_MUTE, 0, nullptr, "system 'act' may not send 'plan:Mute': it "
        "is not among the changes it stated", false },
    { "send_outside", word_make_send, WORD_CALL, M_AT, WORD_OUT, 8, 0,
        nullptr, "send: the value lies outside the scratch arena", false },
    { "send_tag", word_make_tick, WORD_CALL, M_AT, WORD_FROM,
        ABI_SCRATCH_AT, 900, nullptr, "send: 'plan:Tick' is a tag, and is "
        "handed a value", false },
    { "clone_size", word_make_clone, WORD_CALL, N_SIZE, WORD_FROM, 0, 16,
        nullptr, "clone: its statement has $v bytes, and this Bridge reads "
        "16", false },
    { "clone_none", word_make_clone, WORD_CALL, N_COUNT, WORD_IS, 0, 0,
        nullptr, "clone: its count is 0, and it clones one entity at least",
        false },
    { "clone_from_odd", word_make_clone, WORD_CALL, N_FROM, WORD_ODD, 0, 0,
        nullptr, "clone: its sources are not at a multiple of 8", false },
    { "clone_from_outside", word_make_clone, WORD_CALL, N_FROM, WORD_OUT, 0,
        0, nullptr, "clone: its sources lie outside the scratch arena",
        false },
    { "clone_out_odd", word_make_clone, WORD_CALL, N_OUT, WORD_ODD, 0, 0,
        nullptr, "clone: its new ids are not at a multiple of 8", false },
    { "clone_out_outside", word_make_clone, WORD_CALL, N_OUT, WORD_OUT, 0,
        0, nullptr, "clone: its new ids lie outside the scratch arena",
        false },
    { "clone_id_none", word_make_clone, WORD_CALL, N_FROM, WORD_IS,
        ABI_SCRATCH_AT + ABI_SCRATCH - 1024, 0, nullptr, "clone: source 0 is the id 0, "
        "which is no entity", false },
    { "clone_changes", word_make_clone, WORD_CHANGES, 0, WORD_FROM, 8, 8,
        nullptr, "its changes of $v bytes are used up", false },
    { "clone_spawns", word_make_clone, WORD_SPAWNS, 0, WORD_IS, 1, 0,
        nullptr, "clone: its spawns of 1 between two barriers are short of "
        "1 new ids", false },
    { "clone_no_spawns", word_make_copy, WORD_SPAWNS, 0, WORD_IS,
        (uint32_t)BRIDGE_NONE, 0, nullptr, "clone: it stated that it spawns "
        "nothing", false },
    { "bare_clone", word_make_copies, WORD_CALL, 0, WORD_SAME, 0, 0,
        nullptr, "clone: [budget] entities of 16 is reached", true },
    { "bare_spawn", word_make_spawns, WORD_CALL, 0, WORD_SAME, 0, 0,
        nullptr, "spawn: [budget] entities of 16 is reached", true },
    { "resize_size", word_make_resize, WORD_CALL, R_SIZE, WORD_FROM, 0, 24,
        nullptr, "resize: its statement has $v bytes, and this Bridge reads "
        "24", false },
    { "resize_slot", word_make_resize, WORD_CALL, R_SLOT, WORD_PAST, 0,
        900, nullptr, "resize names slot $v, which it never declared",
        false },
    { "resize_no_list", word_make_resize, WORD_CALL, R_SLOT, WORD_SLOT,
        WORD_POS, 0, nullptr, "resize: 'plan:Pos' has no list at byte 0",
        false },
    { "resize_message", word_make_resize, WORD_CALL, R_SLOT, WORD_SLOT,
        WORD_NOTE, 0, nullptr, "resize: 'plan:Note' is a message, which no "
        "entity carries", false },
    { "resize_field", word_make_resize, WORD_CALL, R_FIELD, WORD_FROM, 1,
        900, nullptr, "resize: 'plan:List' has no list at byte $v", false },
    { "resize_room", word_make_resize, WORD_CALL, R_ROOM, WORD_FROM, 2049,
        90000, nullptr, "resize: a room of $v items, for the list at byte 0 "
        "of 'plan:List', is more than [budget] heap of 4096 bytes", false },
    { "resize_unstated", word_make_resize, WORD_CALL, R_SLOT, WORD_SLOT,
        WORD_MUTE, 0, nullptr, "system 'act' may not resize 'plan:Mute': it "
        "is not among the changes it stated", false },
    { "holders_size", word_make_holders, WORD_CALL, H_SIZE, WORD_FROM, 0,
        24, nullptr, "holders: its statement has $v bytes, and this Bridge "
        "reads 24", false },
    { "holders_slot", word_make_holders, WORD_CALL, H_SLOT, WORD_PAST, 0,
        900, nullptr, "holders: it names slot $v, which it never declared",
        false },
    { "holders_odd", word_make_holders, WORD_CALL, H_OUT, WORD_ODD, 0, 0,
        nullptr, "holders: its room is not at a multiple of 8", false },
    { "holders_outside", word_make_holders, WORD_CALL, H_OUT, WORD_OUT, 0,
        0, nullptr, "holders: its room lies outside the scratch arena",
        false },
    { "bare_holders", word_make_unheld, WORD_CALL, 0, WORD_SAME, 0, 0,
        nullptr, "holders: [budget] references is none", true },
    { "queued_odd", word_make_queued, WORD_CALL, Q_AT, WORD_ODD, 0, 0,
        nullptr, "queued: its room is not at a multiple of 8", false },
    { "queued_outside", word_make_queued, WORD_CALL, Q_AT, WORD_OUT, 0, 0,
        nullptr, "queued: its room lies outside the scratch arena", false },
    { "describe_size", word_make_describe, WORD_CALL, L_SIZE, WORD_FROM, 0,
        24, nullptr, "describe: its statement has $v bytes, and this Bridge "
        "reads 24", false },
    { "describe_name", word_make_describe, WORD_CALL, L_NAME, WORD_OUT, 8,
        0, nullptr, "describe: its name lies outside the scratch arena",
        false },
    { "describe_long", word_make_describe, WORD_CALL, L_NAME_LEN, WORD_FROM,
        128, 900, nullptr, "describe: its name has $v bytes, and a name has "
        "1 to 127", false },
    { "describe_odd", word_make_describe, WORD_CALL, L_OUT, WORD_ODD, 0, 0,
        nullptr, "describe: its room is not at a multiple of 8", false },
    { "describe_outside", word_make_describe, WORD_CALL, L_OUT, WORD_OUT, 0,
        0, nullptr, "describe: its room lies outside the scratch arena",
        false },
    { "find_size", word_make_find, WORD_CALL, L_SIZE, WORD_FROM, 0, 24,
        nullptr, "find: its statement has $v bytes, and this Bridge reads "
        "24", false },
    { "find_name", word_make_find, WORD_CALL, L_NAME, WORD_OUT, 8, 0,
        nullptr, "find: its name lies outside the scratch arena", false }
};

uint32_t word_faults_act(const word_fault_t **faults)
{
    *faults = CALL_FAULTS;
    return (sizeof(CALL_FAULTS) / sizeof(*CALL_FAULTS));
}
