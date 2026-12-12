/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef TEST_OFFSETS_H
    #define TEST_OFFSETS_H

    #include <limits.h>

    #include "test_offsets_acc.h"
    #include "test_offsets_entity.h"
    #include "test_offsets_kept.h"
    #include "test_offsets_log.h"
    #include "test_offsets_observer.h"
    #include "test_offsets_scratch.h"
    #include "test_offsets_span.h"
    #include "test_offsets_toggle.h"

    #define BRIDGE_DECLARE_AS(kind, name, T, on_unload, storage, on_destroy) \
        BRIDGE_DECLARE_ALL(kind, name, T, on_unload, storage, on_destroy, \
            BRIDGE_ON_CLONE_COPY)
    #define BRIDGE_DECLARE_ALL(kind, name, T, on_unload, storage, on_destroy, \
        on_clone) \
        bridge_declare(BRIDGE_STATE(bridge_declaration_t, \
            bridge_put(name, sizeof(name) - 1), sizeof(name) - 1, kind, \
            sizeof(T), alignof(T), \
            bridge_put(T##_desc, sizeof(T##_desc) - 1), sizeof(T##_desc) - 1, \
            on_unload, storage, on_destroy, on_clone))
    #define BRIDGE_DECLARE(kind, name, T, on_unload, storage) \
        BRIDGE_DECLARE_AS(kind, name, T, on_unload, storage, \
            BRIDGE_ON_DESTROY_REMOVE)
    #define BRIDGE_COMPONENT(name, T, on_unload, storage) \
        BRIDGE_DECLARE(BRIDGE_STRUCT, name, T, on_unload, storage)

    #define BRIDGE_DECLARE_TAG(name, on_unload, storage) \
        BRIDGE_DECLARE_TAG_AS(name, on_unload, storage, BRIDGE_ON_CLONE_COPY)
    #define BRIDGE_DECLARE_TAG_AS(name, on_unload, storage, on_clone) \
        bridge_declare(BRIDGE_STATE(bridge_declaration_t, \
            bridge_put(name, sizeof(name) - 1), sizeof(name) - 1, BRIDGE_TAG, \
            0, 1, 0, 0, on_unload, storage, BRIDGE_ON_DESTROY_REMOVE, \
            on_clone))

    #define BRIDGE_ADD_SYSTEM(name, phase, terms, count, changes, \
        change_count, before, before_count) \
        BRIDGE_ADD_SYSTEM_AS(BRIDGE_IDLE_RUN, name, phase, terms, count, \
            changes, change_count, before, before_count)
    #define BRIDGE_ADD_SYSTEM_AS(idle, name, phase, terms, count, changes, \
        change_count, before, before_count) \
        BRIDGE_ADD_SYSTEM_RUN(idle, BRIDGE_RUN_SHARED, name, phase, terms, \
            count, changes, change_count, before, before_count)
    #define BRIDGE_ADD_SYSTEM_RUN(idle, run, name, phase, terms, count, \
        changes, change_count, before, before_count) \
        bridge_add_system(BRIDGE_STATE(bridge_system_statement_t, \
            bridge_put(name, sizeof(name) - 1), sizeof(name) - 1, \
            bridge_put(phase, sizeof(phase) - 1), sizeof(phase) - 1, \
            bridge_put(terms, (count) * sizeof(bridge_term_t)), count, \
            BRIDGE_PUT_SLOTS(changes, change_count), change_count, \
            BRIDGE_PUT_SLOTS(before, before_count), before_count, \
            idle, run))
    #define BRIDGE_OBSERVER(name, events, terms, count, changes, \
        change_count, before, before_count) \
        bridge_observe(BRIDGE_STATE(bridge_observer_statement_t, \
            bridge_put(name, sizeof(name) - 1), sizeof(name) - 1, events, \
            bridge_put(terms, (count) * sizeof(bridge_term_t)), count, \
            BRIDGE_PUT_SLOTS(changes, change_count), change_count, \
            BRIDGE_PUT_SLOTS(before, before_count), before_count))
    #define BRIDGE_PUT_SLOTS(slots, count) \
        ((count) ? bridge_put(slots, (count) * sizeof(uint32_t)) : 0)

    #define BRIDGE_ATTACH(id, slot, value) \
        bridge_attach(id, slot, bridge_lend(&(value), sizeof(value)))

    #define BRIDGE_GET(T, field, slot, a, b) \
        BRIDGE_GET_(((T *)0)->field)(slot, a, b, (uint32_t)offsetof(T, field))
    #define BRIDGE_SET(T, field, slot, a, b, value) \
        BRIDGE_SET_(((T *)0)->field)(slot, a, b, (uint32_t)offsetof(T, field), \
            (value))
    #define BRIDGE_GET_(v) _Generic((v), \
        bool: acc_get_u8, char: acc_get_i8, signed char: acc_get_i8, \
        unsigned char: acc_get_u8, short: acc_get_i16, \
        unsigned short: acc_get_u16, int: acc_get_32, unsigned: acc_get_32, \
        long: BRIDGE_GET_LONG_, unsigned long: BRIDGE_GET_LONG_, \
        long long: acc_get_64, unsigned long long: acc_get_64, \
        float: acc_get_f32, double: acc_get_f64)
    #define BRIDGE_SET_(v) _Generic((v), \
        bool: acc_set_8, char: acc_set_8, signed char: acc_set_8, \
        unsigned char: acc_set_8, short: acc_set_16, \
        unsigned short: acc_set_16, int: acc_set_32, unsigned: acc_set_32, \
        long: BRIDGE_SET_LONG_, unsigned long: BRIDGE_SET_LONG_, \
        long long: acc_set_64, unsigned long long: acc_set_64, \
        float: acc_set_f32, double: acc_set_f64)

    #if ULONG_MAX > 0xffffffffu
        #define BRIDGE_GET_LONG_ acc_get_64
        #define BRIDGE_SET_LONG_ acc_set_64
    #else
        #define BRIDGE_GET_LONG_ acc_get_32
        #define BRIDGE_SET_LONG_ acc_set_32
    #endif

#endif
