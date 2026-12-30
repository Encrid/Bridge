/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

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

static const bridge_backend_t BACKEND = { "tests", BRIDGE_TESTS_PATH, KEEPS,
    4 };

static const storage_test_room_t PLAIN = { 1, 32'768,
    64 << 20, BRIDGE_NONE, BRIDGE_NONE };
static const storage_test_room_t FOUR_THREADS = { 4, 32'768,
    64 << 20, BRIDGE_NONE, BRIDGE_NONE };
static const storage_test_room_t ONE_OF_EACH = { 1, 32'768,
    64 << 20, 1, 1 };

static const storage_test_case_t CASES[] = {
    { "deep", storage_test_go_deep, &FOUR_THREADS },
    { "guards", storage_test_call_guards, &PLAIN },
    { "undo", storage_test_undo, &PLAIN },
    { "moves", storage_test_move, &PLAIN },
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

static void make_bridge(storage_test_t *t, const storage_test_room_t *room)
{
    constexpr uint32_t count = sizeof(PHASES) / sizeof(*PHASES);
    bridge_config_t cfg = { .abi = BRIDGE_HOST_ABI,
        .backends = &BACKEND, .backend_count = 1,
        .phases = PHASES, .phase_count = count, .threads = room->threads,
        .budget = { .entities = 400'000, .tables = room->tables, .types = 64,
            .systems = 64, .terms = 4, .modules = 4, .persistent = 4096,
            .columns = room->columns, .sparse_sets = room->sparse_sets,
            .direct_indexed = room->direct_indexed,
            .references = BRIDGE_NONE, .heap = BRIDGE_NONE,
            .messages = BRIDGE_NONE },
        .profile = BRIDGE_FALSE, .observer_passes = 1,
        .validate = BRIDGE_FALSE, .track_changes = BRIDGE_FALSE,
        .stack = 1 << 20, .table_growth = 150, .table_hash_fill = 50,
        .table_retry = 50, .table_keep = 1, .failure_gap = BRIDGE_NONE };

    t->cfg = cfg;
    t->w = bridge_create(&t->cfg, storage_test_hear, t);
}

static int run(int argc, char **argv)
{
    storage_test_t t = { .what = argc > 1 ? argv[1] : "" };
    const storage_test_case_t *c = find_case(t.what);
    enum storage_test_end end;

    if (!c) {
        printf("FAIL: no case '%s'\n", t.what);
        return (1);
    }
    t.more = argc > 2 ? argv[argc - 1] : nullptr;
    make_bridge(&t, c->room);
    if (!t.w) {
        printf("FAIL: bridge_create\n");
        return (1);
    }
    end = c->run(&t);
    (void)bridge_destroy(t.w);
    if (end != STORAGE_TEST_FAILED)
        printf("alive\n");
    return (end == STORAGE_TEST_FAILED);
}

int main(int argc, char **argv)
{
    setvbuf(stdout, nullptr, _IONBF, 0);
    return (argc > 1 ? run(argc, argv) : rows_run(run));
}
