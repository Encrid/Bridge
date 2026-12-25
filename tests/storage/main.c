/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "cut.h"
#include "storage_test.h"
#include "rows.h"

static const char *const PHASES[] = {
    "spawn", "attach_a", "attach_b", "detach_b", "destroy", "attach_b_half",
    "detach_b_half", "detach_b_absent", "value_a", "flicker", "destroy_half",
    "respawn_half", "touch_dead", "attach_a_half", "recycled", "combine",
    "look", "never", "work", "check", "attach_both", "scribble", "find",
    "value_b", "look_b", "walk", "flag", "near", "far", "one", "stale",
    "attach_three"
};

static const bridge_setting_t KEEPS[4] = {
    { "capabilities", BRIDGE_INT, {}, { .i = 1 << 4 | 1 << 6 } },
    { "reservation", BRIDGE_INT, {}, { .i = 0 } },
    { "guard", BRIDGE_INT, {}, { .i = 0 } },
    { "granule", BRIDGE_INT, {}, { .i = 0 } }
};

static const bridge_setting_t KEEPS_ALL[4] = {
    { "capabilities", BRIDGE_INT, {}, { .i = 63 | 1 << 7 | 1 << 8 } },
    { "reservation", BRIDGE_INT, {}, { .i = INT64_C(1) << 32 } },
    { "guard", BRIDGE_INT, {}, { .i = 65'536 } },
    { "granule", BRIDGE_INT, {}, { .i = 65'536 } }
};

static const bridge_backend_t BACKENDS[2] = {
    { "guarded", BRIDGE_TESTS_ALL_PATH, KEEPS_ALL, 4 },
    { "tests", BRIDGE_TESTS_PATH, KEEPS, 4 }
};

static const storage_test_room_t PLAIN = { BACKENDS + 1, 1, 1, 32'768,
    64 << 20, BRIDGE_NONE, BRIDGE_NONE, false };
static const storage_test_room_t FOUR_THREADS = { BACKENDS + 1, 1, 4, 32'768,
    64 << 20, BRIDGE_NONE, BRIDGE_NONE, false };
static const storage_test_room_t BOTH_BACKENDS = { BACKENDS, 2, 1, 32'768,
    64 << 20, BRIDGE_NONE, BRIDGE_NONE, false };
static const storage_test_room_t VALIDATED = { BACKENDS + 1, 1, 1, 32'768,
    64 << 20, BRIDGE_NONE, BRIDGE_NONE, false, false, true };
static const storage_test_room_t ONE_TABLE = { BACKENDS + 1, 1, 1, 1,
    64 << 20, BRIDGE_NONE, BRIDGE_NONE, false };
static const storage_test_room_t COLUMNS_64 = { BACKENDS + 1, 1, 1, 32'768,
    64, BRIDGE_NONE, BRIDGE_NONE, false };
static const storage_test_room_t COLUMNS_160 = { BACKENDS + 1, 1, 1, 32'768,
    160, BRIDGE_NONE, BRIDGE_NONE, false };
static const storage_test_room_t COLUMNS_112 = { BACKENDS + 1, 1, 1, 32'768,
    112, BRIDGE_NONE, BRIDGE_NONE, false };
static const storage_test_room_t SPARSE = { BACKENDS + 1, 1, 1, 32'768,
    64 << 20, 1, BRIDGE_NONE, false, false, false, true };
static const storage_test_room_t SPARSE_112 = { BACKENDS + 1, 1, 1, 32'768,
    112, 1, BRIDGE_NONE, true };
static const storage_test_room_t DIRECT = { BACKENDS + 1, 1, 1, 32'768,
    64 << 20, BRIDGE_NONE, 1, false };
static const storage_test_room_t DIRECT_1024 = { BACKENDS + 1, 1, 1, 32'768,
    1024, BRIDGE_NONE, 1, false };
static const storage_test_room_t COLUMNS_ASKED = { BACKENDS + 1, 1, 1,
    32'768, 64 << 20, BRIDGE_NONE, BRIDGE_NONE, true };
static const storage_test_room_t ONE_SET_TWO_DIRECT = { BACKENDS + 1, 1, 1,
    32'768, 64 << 20, 1, 2, false };
static const storage_test_room_t THREE_OF_EACH = { BACKENDS + 1, 1, 1,
    32'768, 64 << 20, 3, 3, false };
static const storage_test_room_t ONE_OF_EACH = { BACKENDS + 1, 1, 1, 32'768,
    64 << 20, 1, 1, false };
static const storage_test_room_t TRACKED = { BACKENDS + 1, 1, 1, 32'768,
    64 << 20, BRIDGE_NONE, BRIDGE_NONE, false, .tracked = true };
static const storage_test_room_t OWN_PLAIN = { BACKENDS + 1, 1, 1, 32'768,
    64 << 20, BRIDGE_NONE, BRIDGE_NONE, false, true };
static const storage_test_room_t OWN_FOUR_THREADS = { BACKENDS + 1, 1, 4,
    32'768, 64 << 20, BRIDGE_NONE, BRIDGE_NONE, false, true };
static const storage_test_room_t OWN_BOTH_BACKENDS = { BACKENDS, 2, 1, 32'768,
    64 << 20, BRIDGE_NONE, BRIDGE_NONE, false, true };

static const storage_test_room_t OWN_SHOWN = { BACKENDS + 1, 1, 1, 32'768,
    64 << 20, 1, 1, false, true, .heaped = true };
static const storage_test_room_t OWN_HEAPED = { BACKENDS + 1, 1, 1, 32'768,
    64 << 20, BRIDGE_NONE, BRIDGE_NONE, false, true, .heaped = true };
static const storage_test_room_t OWN_SMALL = { BACKENDS + 1, 1, 1, 64,
    1 << 20, BRIDGE_NONE, BRIDGE_NONE, false, true, .heaped = true };
static const storage_test_room_t OWN_SPLIT = { BACKENDS, 2, 1, 32'768,
    64 << 20, BRIDGE_NONE, BRIDGE_NONE, false, true };
static const storage_test_room_t OWN_VALIDATED = { BACKENDS + 1, 1, 1,
    32'768, 64 << 20, BRIDGE_NONE, BRIDGE_NONE, false, true, true, true,
    true };

static const bridge_range_t RANGE = { "st:store", 100, 64 };

static const storage_test_case_t CASES[] = {
    { "nomemory", storage_test_live, &OWN_PLAIN },
    { "seats", storage_test_seat_seeds, &THREE_OF_EACH },
    { "nomemoryrefs", storage_test_refs_live, &OWN_PLAIN },
    { "nomemoryrelay", storage_test_relay_live, &OWN_PLAIN },
    { "nomemoryrelayempty", storage_test_relay_live, &OWN_PLAIN },
    { "nomemoryhost", storage_test_host_live, &OWN_SHOWN },
    { "hostfat", storage_test_host_fat, &ONE_OF_EACH },
    { "nomemoryconfig", storage_test_configure_live, &OWN_HEAPED },
    { "nomemoryimage", storage_test_image_live, &OWN_SMALL },
    { "nomemoryimagegrow", storage_test_image_live, &OWN_SMALL },
    { "nomemorydelta", storage_test_delta_live, &OWN_SMALL },
    { "wrap", storage_test_wrap, &OWN_SMALL },
    { "wrapnow", storage_test_wrap, &OWN_SMALL },
    { "wraplate", storage_test_wrap, &OWN_SMALL },
    { "wraprows", storage_test_wrap_rows, &OWN_SMALL },
    { "forgegood", storage_test_forge, &OWN_SMALL },
    { "forgemark", storage_test_forge, &OWN_SMALL },
    { "forgeowner", storage_test_forge, &OWN_SMALL },
    { "forgesend", storage_test_forge, &OWN_SMALL },
    { "forgeheld", storage_test_forge, &OWN_SMALL },
    { "forgetwice", storage_test_forge, &OWN_SMALL },
    { "forgemade", storage_test_forge, &OWN_SMALL },
    { "forgeremade", storage_test_forge, &OWN_SMALL },
    { "forgeshare", storage_test_forge, &OWN_SMALL },
    { "forgecell", storage_test_forge, &OWN_SMALL },
    { "forgeroom", storage_test_forge, &OWN_SMALL },
    { "forgeempty", storage_test_forge, &OWN_SMALL },
    { "forgeindex", storage_test_forge, &OWN_SMALL },
    { "forgelow", storage_test_forge, &OWN_SMALL },
    { "forgehigh", storage_test_forge, &OWN_SMALL },
    { "forgeseed", storage_test_forge, &OWN_SMALL },
    { "forgeback", storage_test_forge, &OWN_SMALL },
    { "nomemorythreads", storage_test_live, &OWN_FOUR_THREADS },
    { "nomemorysplit", storage_test_split_live, &OWN_SPLIT },
    { "nomemoryvalid", storage_test_live, &OWN_VALIDATED },
    { "nomemorygroup", storage_test_group_live, &OWN_BOTH_BACKENDS },
    { "script", storage_test_script, &OWN_BOTH_BACKENDS },
    { "shape", storage_test_look_at_shape, &BOTH_BACKENDS },
    { "callsrows", storage_test_call_on_rows, &VALIDATED },
    { "callsids", storage_test_call_on_ids, &VALIDATED },
    { "callstables", storage_test_call_on_tables, &VALIDATED },
    { "callsdirect", storage_test_call_on_direct, &DIRECT },
    { "matrix", storage_test_make_large_matrix, &PLAIN },
    { "matrixsmall", storage_test_make_small_matrix, &PLAIN },
    { "widerecord", storage_test_drain_wide_record, &PLAIN },
    { "pointaway", storage_test_point_query_away, &PLAIN },
    { "manytypes", storage_test_count_types, &PLAIN },
    { "manyall", storage_test_count_all, &PLAIN },
    { "manymove", storage_test_move_many, &PLAIN },
    { "manygrow", storage_test_grow_many, &PLAIN },
    { "generation", storage_test_wrap_generation, &PLAIN },
    { "resizefreed", storage_test_resize_freed, &TRACKED },
    { "deep", storage_test_go_deep, &FOUR_THREADS },
    { "pool", storage_test_run_pool, &FOUR_THREADS },
    { "both", storage_test_build_both, &PLAIN },
    { "cells", storage_test_publish_cells, &PLAIN },
    { "reopen", storage_test_publish_reopen, &PLAIN },
    { "keep", storage_test_keep_tables, &PLAIN },
    { "keepfull", storage_test_keep_full, &ONE_TABLE },
    { "keepunload", storage_test_keep_unload, &PLAIN },
    { "keepblock", storage_test_keep_block, &PLAIN },
    { "keepreload", storage_test_keep_reload, &PLAIN },
    { "keepnoreload", storage_test_keep_reload, &PLAIN },
    { "keepwalk", storage_test_keep_walk, &PLAIN },
    { "keepfilled", storage_test_keep_walk, &PLAIN },
    { "keepset", storage_test_keep_set, &SPARSE },
    { "keepsetfull", storage_test_keep_set_full, &SPARSE },
    { "keeptwo", storage_test_keep_two, &PLAIN },
    { "spansone", storage_test_publish_one, &PLAIN },
    { "hashroom", storage_test_size_hash, &ONE_TABLE },
    { "growth", storage_test_grow_by_share, &ONE_TABLE },
    { "grown", storage_test_grow, &ONE_TABLE },
    { "asks", storage_test_ask_less, &ONE_TABLE },
    { "growthpast", storage_test_grow_past, &ONE_TABLE },
    { "ordertwo", storage_test_order_two_modules, &PLAIN },
    { "orderchain", storage_test_order_two_modules, &PLAIN },
    { "orderbarrier", storage_test_order_two_modules, &PLAIN },
    { "ordercyclebarrier", storage_test_order_two_modules, &PLAIN },
    { "orderreversed", storage_test_order_two_modules, &PLAIN },
    { "orderphases", storage_test_order_phase, &PLAIN },
    { "ordersamephase", storage_test_order_phase, &PLAIN },
    { "setorder", storage_test_set_order, &PLAIN },
    { "setorderstopped", storage_test_set_order_guard, &PLAIN },
    { "setorderbusy", storage_test_set_order_guard, &PLAIN },
    { "setorderreentrant", storage_test_set_order_guard, &PLAIN },
    { "configbadkind", storage_test_config_bad_kind, &PLAIN },
    { "renamed", storage_test_renamed, &PLAIN },
    { "marks", storage_test_fill_marks, &PLAIN },
    { "runs", storage_test_runs, &PLAIN },
    { "regionfull", storage_test_region_full, &PLAIN },
    { "tablefull", storage_test_table_full, &PLAIN },
    { "spansfull", storage_test_spans_full, &PLAIN },
    { "hashes", storage_test_hashes, &PLAIN },
    { "hasheson", storage_test_hashes, &VALIDATED },
    { "blockoffset", storage_test_block_offset, &PLAIN },
    { "indexoutside", storage_test_index_outside, &PLAIN },
    { "twosingles", storage_test_give_two_singles, &PLAIN },
    { "fulllist", storage_test_fill_list, &ONE_TABLE },
    { "levels", storage_test_count_levels, &PLAIN },
    { "ranges", storage_test_count_ranges, &PLAIN },
    { "changes", storage_test_change, &PLAIN },
    { "tables", storage_test_make_tables, &PLAIN },
    { "notables", storage_test_use_up_tables, &ONE_TABLE },
    { "notablesstale", storage_test_use_up_tables, &ONE_TABLE },
    { "nocolumns", storage_test_use_up_columns, &COLUMNS_64 },
    { "scribble", storage_test_scribble, &PLAIN },
    { "strip", storage_test_strip, &PLAIN },
    { "stripfull", storage_test_strip_full, &COLUMNS_160 },
    { "stripfulltwice", storage_test_strip_full, &COLUMNS_160 },
    { "stripunnamed", storage_test_strip_unnamed, &COLUMNS_ASKED },
    { "deletehusk", storage_test_delete_husk, &PLAIN },
    { "deletefull", storage_test_delete_husk, &ONE_TABLE },
    { "layout", storage_test_relay, &PLAIN },
    { "move", storage_test_move, &PLAIN },
    { "tag", storage_test_tag, &ONE_OF_EACH },
    { "single", storage_test_give_single, &PLAIN },
    { "singlebad1", storage_test_walk_single, &PLAIN },
    { "singlebad2", storage_test_attach_single_to_entity, &PLAIN },
    { "singlebad3", storage_test_attach_to_no_entity, &PLAIN },
    { "direct", storage_test_index_directly, &DIRECT },
    { "directstrip", storage_test_drop_direct, &DIRECT },
    { "directsweep", storage_test_drop_direct, &DIRECT },
    { "directdelete", storage_test_drop_direct, &DIRECT },
    { "directnone", storage_test_drop_direct, &PLAIN },
    { "directfull", storage_test_drop_direct, &DIRECT_1024 },
    { "directbad", storage_test_drop_direct, &DIRECT },
    { "directsweepfree", storage_test_drop_direct, &ONE_SET_TWO_DIRECT },
    { "directhusk", storage_test_drop_direct, &DIRECT },
    { "togglefull", storage_test_toggle_full, &COLUMNS_112 },
    { "toggle", storage_test_toggle, &PLAIN },
    { "togglecount", storage_test_count_toggle, &PLAIN },
    { "sparse", storage_test_join_sparse, &SPARSE },
    { "sparsefull", storage_test_fill_sparse, &SPARSE_112 },
    { "sparsestrip", storage_test_drop_sparse, &SPARSE },
    { "sparsesweep", storage_test_drop_sparse, &SPARSE },
    { "sparsesweepa", storage_test_sweep_beside_sparse, &SPARSE },
    { "sparsedelete", storage_test_drop_sparse, &SPARSE },
    { "sparsenone", storage_test_drop_sparse, &PLAIN },
    { "sparsebad1", storage_test_drop_sparse, &SPARSE },
    { "sparsebad2", storage_test_drop_sparse, &SPARSE },
    { "sparsehusk", storage_test_drop_sparse, &SPARSE },
    { "stress", storage_test_stress, &FOUR_THREADS },
    { "stress1", storage_test_stress, &PLAIN },
    { "stress1short", storage_test_stress, &PLAIN },
    { "weigh", storage_test_weigh, &ONE_OF_EACH },
    { "baseline", storage_test_take_baseline, &PLAIN },
    { "measure", storage_test_measure, &PLAIN }
};

static const storage_test_case_t *find_case(const char *what)
{
    constexpr size_t count = sizeof(CASES) / sizeof(*CASES);
    size_t i = 0;

    while (i < count && strcmp(CASES[i].name, what))
        i++;
    return (i < count ? &CASES[i] : nullptr);
}

const storage_test_variant_t *storage_test_find_variant(
    const storage_test_variant_t *rows, size_t count, const char *what)
{
    size_t i = 0;

    while (i < count && strcmp(rows[i].what, what))
        i++;
    return (i < count ? &rows[i] : nullptr);
}

static void make_bridge(storage_test_t *t, const storage_test_room_t *room)
{
    constexpr uint32_t count = sizeof(PHASES) / sizeof(*PHASES);
    bridge_config_t cfg = { .abi = BRIDGE_HOST_ABI,
        .backends = room->backends, .backend_count = room->backend_count,
        .phases = PHASES, .phase_count = count, .threads = room->threads,
        .budget = { .entities = 400'000, .tables = room->tables, .types = 64,
            .systems = 64, .terms = 4, .modules = 4, .persistent = 4096,
            .columns = room->columns, .sparse_sets = room->sparse_sets,
            .direct_indexed = room->direct_indexed,
            .references = room->ranged ? 64 : BRIDGE_NONE,
            .heap = room->heaped ? 4096 : BRIDGE_NONE,
            .messages = room->heaped ? 256 : BRIDGE_NONE },
        .profile = BRIDGE_FALSE, .observer_passes = 1,
        .validate = room->validated ? BRIDGE_TRUE : BRIDGE_FALSE,
        .track_changes = room->tracked ? BRIDGE_TRUE : BRIDGE_FALSE,
        .ranges = room->ranged ? &RANGE : nullptr,
        .range_count = room->ranged,
        .stack = 1 << 20, .table_growth = 150, .table_hash_fill = 50,
        .table_retry = 50, .table_keep = 1, .failure_gap = BRIDGE_NONE };

    t->cfg = cfg;
    if (room->asks_columns && t->more)
        t->cfg.budget.columns = (uint64_t)atoi(t->more);
    if (!room->makes_world)
        t->w = bridge_create(&t->cfg, storage_test_hear, t);
}

static int sweep_case(const char *what, const char *call)
{
    const storage_test_case_t *c = find_case(what);
    storage_test_t t;
    unsigned at = 0;

    if (!c)
        return (printf("FAIL: no case '%s'\n", what), 1);
    do {
        at++;
        sweep_refuse(call, at);
        t = (storage_test_t){ .what = what };
        make_bridge(&t, c->room);
        (void)c->run(&t);
        (void)bridge_destroy(t.w);
        if (sweep_is_refused())
            printf("-- %s %u refused\n", call, at);
    } while (sweep_is_refused());
    sweep_refuse(call, 0);
    printf("%u refused calls of %s\nalive\n", at - 1, call);
    return (0);
}

static int run(int argc, char **argv)
{
    storage_test_t t = { .what = argc > 1 ? argv[1] : "" };
    const storage_test_case_t *c = find_case(t.what);
    enum storage_test_end end;

    if (argc > 3 && !strcmp(t.what, "sweep"))
        return (sweep_case(argv[2], argv[3]));
    if (!c) {
        printf("FAIL: no case '%s'\n", t.what);
        return (1);
    }
    t.more = argc > 2 ? argv[2] : nullptr;
    make_bridge(&t, c->room);
    if (!t.w && !c->room->makes_world) {
        printf("FAIL: bridge_create\n");
        return (1);
    }
    end = c->run(&t);
    (void)bridge_destroy(t.w);
    if (end != STORAGE_TEST_FAILED)
        printf("alive\n");
    return (end == STORAGE_TEST_FAILED);
}

/*
** The last 2 words "cut <name>" run the case with 1 cut of the test build of
** Bridge: docs/intern/bridge/bridge_cut.c.md.
*/
static int run_cut(int argc, char **argv)
{
    int picked = -1;

    if (argc > 3 && !strcmp(argv[argc - 2], "cut")) {
        picked = cut_pick(argc, argv, argv[argc - 1]);
        argc -= 2;
    }
    return (picked < 0 ? run(argc, argv) : picked);
}

int main(int argc, char **argv)
{
    setvbuf(stdout, nullptr, _IONBF, 0);
    (void)cut_self(argv[0]);
    return (argc > 1 ? run_cut(argc, argv) : rows_run(run_cut));
}
