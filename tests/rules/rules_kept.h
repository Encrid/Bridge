/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef TEST_RULES_KEPT_H
    #define TEST_RULES_KEPT_H

    #include "rules_plan.h"

/* The index of the first generation of an id. */
constexpr uint64_t KEPT_FIRST = 1ull << 32;

/*
** The heap of the test build ends a block at a page in steps of 8 bytes:
** tests/support/guard.c. So an array ends there for each size of its records if
** its count is a multiple of 8.
*/
constexpr uint32_t KEPT_STEP = 8;

/*
** A world of the rule changes: 8 entities, the types T0 and T1 in tables,
** the sparse sets T2 and T3, and a message that no list may name.
*/
constexpr uint32_t CHANGES_ENTITIES = 8;
constexpr uint32_t CHANGES_TYPES = 4;
constexpr uint32_t CHANGES_SEEN = 64;

typedef struct {
    bridge_table_row_t rows[CHANGES_SEEN];
    uint64_t ids[CHANGES_SEEN][CHANGES_ENTITIES];
    int count;
} changes_shown_t;

typedef struct {
    plan_world_t w;
    uint64_t ids[CHANGES_ENTITIES];
    bool has[CHANGES_ENTITIES][CHANGES_TYPES];
    uint32_t types[CHANGES_TYPES];
    uint32_t message;
    bool changed[CHANGES_TYPES];
    uint32_t emptied;
    uint32_t edits;
} changes_t;

bool changes_open(changes_t *s, rules_try_t *t);
bool changes_open_late(rules_rng_t *r, rules_try_t *t);
bool changes_move_nothing(rules_try_t *t);
void changes_show(const changes_t *s, changes_shown_t *n);
bool changes_judge(const changes_t *s, uint32_t since,
    const changes_shown_t *was, rules_try_t *t);

constexpr uint32_t LINKED = 8;

/* A world of the module aimer, and its peer. */
typedef struct {
    plan_world_t w;
    plan_world_t peer;
    uint64_t ids[LINKED];
    uint32_t types[4];
    uint32_t flips[3];
} written_t;

bool written_open(written_t *s, rules_try_t *t);
bool written_judge(written_t *s, uint32_t since, rules_try_t *t);
bool written_end(written_t *s, rules_rng_t *r, rules_try_t *t);

bool room_left(rules_try_t *t);
bool kept_carry(plan_world_t *w, plan_world_t *peer, int64_t since,
    rules_try_t *t);
uint64_t kept_count_messages(void);
bool kept_give(const plan_world_t *from, const plan_world_t *to,
    rules_try_t *t);
uint64_t kept_least(bool (*opens)(void *ud, uint64_t columns), void *ud,
    plan_world_t *w);
bool kept_age(plan_world_t *w, rules_rng_t *r, uint32_t seen[2],
    rules_try_t *t);
bool kept_pass(plan_world_t *w, uint32_t tick, rules_try_t *t);

bool rules_sought(rules_try_t *t);
bool rules_kept_orphan(uint32_t draw, rules_try_t *t);
bool rules_kept_alone(uint32_t draw, rules_try_t *t);
bool rules_kept_synced(uint32_t draw, rules_try_t *t);
bool rules_filtered(rules_try_t *t);
bool rules_aging(rules_try_t *t);
bool rules_leaves(rules_try_t *t);
bool rules_posts(rules_try_t *t);
bool rules_gaps(rules_try_t *t);
bool rules_leads(rules_try_t *t);
bool rules_given(rules_try_t *t);
bool rules_orphans(rules_try_t *t);
bool rules_outgrown(rules_try_t *t);
bool rules_moved(rules_try_t *t);
bool rules_swaps(rules_try_t *t);
bool rules_kept_group(uint32_t turn, rules_rng_t *r, rules_try_t *t);
bool rules_kept_grouped(rules_rng_t *r, rules_try_t *t);
bool rules_kept_chained(rules_rng_t *r, rules_try_t *t);
bool rules_kept_removed(rules_rng_t *r, rules_try_t *t);
bool rules_kept_refilled(rules_rng_t *r, rules_try_t *t);
bool rules_kept_held(rules_rng_t *r, rules_try_t *t);
bool rules_versions(rules_try_t *t);
bool rules_kept_reused(uint32_t draw, rules_try_t *t);
bool rules_kept_spread(rules_rng_t *r, rules_try_t *t);
bool rules_kept_laid(rules_rng_t *r, rules_try_t *t);
bool rules_kept_deep(uint32_t turn, rules_rng_t *r, rules_try_t *t);
bool rules_kept_undone(uint32_t turn, rules_rng_t *r, rules_try_t *t);
bool rules_kept_twin(rules_rng_t *r, rules_try_t *t);

/* The places of a field in a value, in the order of the fields above it. */
constexpr uint32_t KEPT_PLACES = 32;

typedef struct {
    uint32_t at[KEPT_PLACES];
    uint32_t count;
} kept_places_t;

bool kept_find_named(bridge_world_t *w, const char *top, const char *field,
    kept_places_t *p);
bool rules_tight(rules_try_t *t);
bool rules_crowded(rules_try_t *t);
bool rules_halted(rules_try_t *t);
bool rules_brim(rules_try_t *t);
bool rules_ranged(rules_try_t *t);
bool kept_fill_words(uint32_t turn, rules_rng_t *r, rules_try_t *t);
bool rules_counted(rules_try_t *t);
bool rules_returned(rules_try_t *t);
bool rules_staked(rules_try_t *t);
bool rules_strips(rules_try_t *t);
bool rules_shares(rules_try_t *t);
bool rules_dropped(rules_try_t *t);
bool rules_kept_parted(rules_rng_t *r, rules_try_t *t);
bool rules_kept_topped(rules_rng_t *r, rules_try_t *t);
bool rules_kept_edges(rules_rng_t *r, rules_try_t *t);
bool rules_kept_pieces(rules_rng_t *r, rules_try_t *t);
bool rules_kept_wide(rules_rng_t *r, rules_try_t *t);
bool rules_kept_deleted(uint32_t turn, rules_rng_t *r, uint32_t *left,
    rules_try_t *t);
bool rules_traces(rules_try_t *t);
bool rules_strayed(rules_try_t *t);
bool rules_clone(rules_try_t *t);
bool rules_remains(rules_try_t *t);
bool rules_guest(rules_try_t *t);
bool rules_memory(rules_try_t *t);
bool rules_systems(rules_try_t *t);
bool rules_ranges(rules_try_t *t);
bool rules_placed(rules_try_t *t);
bool rules_emptied(rules_try_t *t);
bool kept_chain(rules_rng_t *r, rules_try_t *t);
bool rules_workers(rules_try_t *t);
bool rules_usage(rules_try_t *t);

/* The use, its most, and the most of the last call, by the rule of usage. */
bool kept_usage(const host_t *h, bridge_budget_t *last, rules_try_t *t);
bool rules_changes(rules_try_t *t);
bool rules_written(rules_try_t *t);
bool rules_older(rules_try_t *t);
bool rules_doom(rules_try_t *t);
bool rules_shape(rules_try_t *t);
bool rules_shape_moved(rules_rng_t *r, rules_try_t *t);
bool rules_deployed(rules_try_t *t);
bool rules_turns(rules_try_t *t);
bool rules_shown(rules_rng_t *r, rules_try_t *t);

bool rules_turns_watch(uint32_t threads, uint32_t split, rules_try_t *t);
bool rules_joined(rules_try_t *t);
bool rules_named(rules_try_t *t);
bool rules_entered(rules_try_t *t);
bool rules_called(rules_try_t *t);
bool rules_late(rules_try_t *t);
bool rules_unfit(rules_try_t *t);
bool rules_grown(rules_try_t *t);
bool rules_barred(rules_try_t *t);
bool kept_answer_slices(uint32_t slices, rules_rng_t *r, rules_try_t *t);
bool kept_count_slices(uint32_t slices, rules_rng_t *r, rules_try_t *t);
bool rules_lives(rules_try_t *t);
bool rules_swept(rules_try_t *t);
void rules_start_backed(void);
bool rules_backed(rules_try_t *t);
bool rules_mapped(rules_try_t *t);
bool rules_listed(rules_try_t *t);
bool rules_stated(rules_try_t *t);

void kept_refuse(const char *call, unsigned at);
bool kept_is_refused(void);

#endif
