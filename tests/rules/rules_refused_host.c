/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdlib.h>
#include <string.h>

#include "rules_refused.h"

static const char GONE[] = "gone:gone@0.1.0";
static const char A_ID[] = "a:a@0.1.0";

enum { FEW_NONE, FEW_RANGE, FEW_BORN, FEW_TWICE, FEW_MANY, FEW_MODULE };

static bool try_spawn(refused_t *x)
{
    static uint64_t ids[1024];
    const char *who = x->k->arg == FEW_MODULE ? GONE : A_ID;

    return (bridge_spawn(x->s.h.w, who, x->k->arg == FEW_NONE ? nullptr
        : ids, x->k->arg == FEW_MANY ? 9 : 1));
}

/* 2 good ids of the range that the steps never take, and then a bad one. */
static bool try_spawn_at(refused_t *x)
{
    constexpr uint32_t AT = REFUSED_HOST + 150;
    uint64_t ids[3] = { 7ull << 32 | AT, 7ull << 32 | (AT + 1), 0 };

    ids[2] = x->k->arg == FEW_RANGE ? 7ull << 32 | (REFUSED_FEW - 10) : x->k->arg
        == FEW_BORN ? AT + 2 : ids[0];
    return (bridge_spawn_at(x->s.h.w, x->k->arg == FEW_NONE ? nullptr : ids,
        3));
}

static bool try_spawn_in(refused_t *x)
{
    static uint64_t ids[1024];

    return (bridge_spawn_in(x->s.h.w, x->k->arg == FEW_RANGE ? 4 : 1,
        x->k->arg == FEW_NONE ? nullptr : ids, x->k->arg == FEW_MANY ? 201
        : 1));
}

static bool try_alloc(refused_t *x)
{
    static const uint8_t bytes[1 << 14];

    return (bridge_alloc(x->s.h.w, x->k->arg == FEW_MODULE ? GONE : A_ID,
        x->k->arg == FEW_NONE ? nullptr : bytes, sizeof(bytes)) < 0);
}

enum { ORDER_TEXT, ORDER_CYCLE, ORDER_BUILT };

static bool try_order(refused_t *x)
{
    static const bridge_order_t pairs[3][2] = {
        { { "a:a:act", "b:b:act" }, { "a:a:act", nullptr } },
        { { "a:a:act", "b:b:act" }, { "b:b:act", "a:a:act" } },
        { { "a:a:act", "b:b:act" }, { "shown:shown:second",
            "shown:shown:first" } }
    };

    return (bridge_set_order(x->s.h.w, pairs[x->k->arg], 2));
}

enum { IMAGE_CUT, IMAGE_DELTA, IMAGE_NONE };

static bool try_image(refused_t *x)
{
    uint32_t tick = (uint32_t)bridge_read_tick(x->s.h.w);
    const bool bare = x->k->arg == IMAGE_DELTA && x->kind == REFUSED_BARE;
    bool delta = x->k->arg == IMAGE_DELTA && !bare;
    const int64_t none = bare ? bridge_take_delta(x->s.h.w, tick - 1,
        (bridge_buffer_t){}) : -1;
    const bool told = !bare || (strstr(x->heard, "it needs track_changes")
        && bridge_read_changes(x->s.h.w, 0, nullptr, 0) == -1);
    rules_bytes_t b = rules_take(x->s.h.w, delta ? (int64_t)tick - 1 : -1);
    uint64_t cut = x->k->arg == IMAGE_CUT || (!delta
        && x->k->arg == IMAGE_DELTA) ? 8 : 0;
    int got = bridge_apply_image(x->s.h.w, b.at, (uint64_t)b.len - cut);

    free(b.at);
    return (got > 0 && none == -1 && told);
}

/*
** States more types in the first section, or a number of the first type that is
** the first one past them: its id at 1, its place at 2, which has as many as the
** bits of the words of a set of types. The names of modules lie first.
*/
static void add_types(rules_bytes_t b, uint32_t word, uint32_t types)
{
    const uint32_t many = !word ? UINT32_MAX : word == 1 ? types
        : (types + 63) / 64 * 64;
    uint64_t at = 0;
    uint32_t count;
    uint32_t len;

    (void)rules_section(b, 0, &at);
    at += 16;
    memcpy(&count, b.at + at, 4);
    at += 4;
    for (uint32_t i = 0; i < count; i++) {
        memcpy(&len, b.at + at, 4);
        at += 8 + (len + 3ull) / 4 * 4;
    }
    memcpy(b.at + at + 4ull * word, &many, 4);
}

/* A cut image after a good one, then the types of a load in a new world. */
static bool try_seed(refused_t *x)
{
    rules_bytes_t b = rules_take(x->s.h.w, -1);
    host_t h = { .cfg = x->s.h.cfg };
    bridge_artifact_t a;
    bool refused = false;

    h.w = bridge_create(&h.cfg, x->s.h.sink, nullptr);
    if (h.w && !bridge_seed_image(h.w, b.at, (uint64_t)b.len)) {
        if (x->k->arg)
            add_types(b, x->k->arg - 1u, h.cfg.budget.types);
        refused = x->refuse && bridge_seed_image(h.w, b.at, (uint64_t)b.len
            - (x->k->arg ? 0 : 8)) > 0;
        refused_state(&a, A_ID, "refuser-a", &(refused_given_t){});
        if (!bridge_load(h.w, &a))
            x->side = rules_take(h.w, -1);
    }
    if (h.w)
        (void)bridge_destroy(h.w);
    free(b.at);
    return (refused);
}

static bool try_seed_late(refused_t *x)
{
    rules_bytes_t b = rules_take(x->s.h.w, -1);
    int got = bridge_seed_image(x->s.h.w, b.at, (uint64_t)b.len);

    free(b.at);
    return (got > 0);
}

enum { MATCH_TYPE, MATCH_OPER, MATCH_KEPT, MATCH_SPARSE, MATCH_ALONE,
    MATCH_MANY };

/*
** A good term, and then the bad one. The last query has too many of them. A
** term of BRIDGE_OR lies after the ones that the query counts, so it is in no
** group.
*/
static bool try_match(refused_t *x)
{
    static const struct { uint32_t type; uint8_t oper; } BAD[] = {
        [MATCH_TYPE] = { RULES_TYPES, BRIDGE_AND },
        [MATCH_OPER] = { RULES_POS, BRIDGE_TARGET_AND },
        [MATCH_KEPT] = { RULES_CELL, BRIDGE_AND },
        [MATCH_SPARSE] = { RULES_NEAR, BRIDGE_OR },
        [MATCH_ALONE] = { RULES_MARK, BRIDGE_OR },
        [MATCH_MANY] = { RULES_MARK, BRIDGE_AND }
    };
    static bridge_system_term_t terms[1024 + 1];
    const uint32_t type = BAD[x->k->arg].type;
    const bridge_match_t q = { terms, x->k->arg == MATCH_MANY ? 1024 : 2 };

    for (uint32_t i = 0; i < q.count; i++)
        terms[i] = (bridge_system_term_t){ .type = x->s.types[RULES_POS],
            .oper = BRIDGE_AND };
    terms[1].type = type == RULES_TYPES ? 100'000 : x->s.types[type];
    terms[1].oper = BAD[x->k->arg].oper;
    terms[q.count] = (bridge_system_term_t){ .type = x->s.types[RULES_MARK],
        .oper = BRIDGE_OR };
    return (bridge_match(x->s.h.w, &q, nullptr, 0) < 0);
}

static bool try_lone(refused_t *x)
{
    const bridge_match_t none = {};
    const bridge_relay_t relay = {};
    bridge_world_t *w = x->s.h.w;

    if (x->k->arg == 0)
        return (bridge_unload(w, GONE));
    if (x->k->arg == 1)
        return (bridge_run_phase(w, "gone"));
    if (x->k->arg == 2)
        return (bridge_set_system(w, 9999, false));
    if (x->k->arg == 3)
        return (bridge_match(w, &none, nullptr, 0) < 0);
    return (bridge_relay(w, &relay) < 0);
}

/* Each call that changes a world, from its sink: the count that refused. */
uint32_t refused_from_sink(refused_t *x)
{
    static const uint8_t bytes[8];
    const refused_given_t none = {};
    bridge_world_t *w = x->s.h.w;
    bridge_artifact_t a;
    uint64_t ids[1];

    refused_state(&a, "t:t@0.1.0", "refuser", &none);
    return ((bridge_load(w, &a) != 0) + (bridge_unload(w, A_ID) != 0)
        + (bridge_reload(w, &a, 1) != 0) + (bridge_destroy(w) != 0)
        + (bridge_run_phase(w, "update") != 0)
        + (bridge_set_order(w, nullptr, 0) != 0)
        + (bridge_set_system(w, 0, false) != 0)
        + (bridge_set_trace(w, nullptr, nullptr) != 0)
        + (bridge_spawn(w, A_ID, ids, 1) != 0)
        + (bridge_spawn_at(w, ids, 0) != 0)
        + (bridge_spawn_in(w, 1, ids, 1) != 0)
        + (bridge_alloc(w, A_ID, bytes, 8) < 0)
        + (bridge_write(w, A_ID, nullptr, 0) != 0)
        + (bridge_apply_image(w, bytes, 8) != 0)
        + (bridge_seed_image(w, bytes, 8) != 0));
}

static bool try_sink(refused_t *x)
{
    x->in_sink = true;
    x->sink_refused = 0;
    return (bridge_unload(x->s.h.w, GONE) && x->sink_refused == 15);
}

static const refused_trial_t HOST[] = {
    { "unload-name", "bridge_unload", "is loaded, so none", try_lone, 0, 0 },
    { "phase-name", "bridge_run_phase", "is not one the", try_lone, 1, 0 },
    { "system-place", "bridge_set_system", "no system is at", try_lone, 2,
        0 },
    { "match-terms", "bridge_match", "it gives no term", try_lone, 3, 0 },
    { "match-type", "bridge_match", "names type 100000", try_match,
        MATCH_TYPE, 0 },
    { "match-operator", "bridge_match", "its operator is", try_match,
        MATCH_OPER, 0 },
    { "match-kept", "bridge_match", "so it is stated optional", try_match,
        MATCH_KEPT, 0 },
    { "match-sparse", "bridge_match", "selects tables", try_match,
        MATCH_SPARSE, 0 },
    { "match-alone", "bridge_match", "a group of BRIDGE_OR alone",
        try_match, MATCH_ALONE, 0 },
    { "match-many", "bridge_match", "it gives 1024 terms", try_match,
        MATCH_MANY, 0 },
    { "relay-none", "bridge_relay", "it gives no desc", try_lone, 4, 0 },
    { "sink", "bridge_destroy bridge_set_trace", "is loaded, so none",
        try_sink, 0, 0 },
    { "order-text", "bridge_set_order", "pair 1 does not name", try_order,
        ORDER_TEXT, 0 },
    { "order-cycle", "bridge_set_order", "contradicts itself", try_order,
        ORDER_CYCLE, 0 },
    { "order-built", "bridge_set_order", "[order] is unchanged", try_order,
        ORDER_BUILT, 0 },
    { "image-cut", "bridge_apply_image", "the image is refused", try_image,
        IMAGE_CUT, 0 },
    { "image-delta", "bridge_apply_image", "the image is refused", try_image,
        IMAGE_DELTA, 0 },
    { "seed-late", "bridge_seed_image", "a world with no modules",
        try_seed_late, 0, 0 },
    { "seed-cut", "bridge_seed_image", "the seed is refused", try_seed, 0,
        REFUSED_BOTH },
    { "seed-types", "bridge_seed_image", "it holds more types than",
        try_seed, 1, REFUSED_BOTH },
    { "seed-id", "bridge_seed_image", "a type of the image is past", try_seed,
        2, REFUSED_BOTH },
    { "seed-place", "bridge_seed_image", "a type of the image is past",
        try_seed, 3, REFUSED_BOTH },
    { "spawn-list", "bridge_spawn", "it gives no list", try_spawn, FEW_NONE,
        0 },
    { "spawn-many", "bridge_spawn", "and 9 are asked", try_spawn, FEW_MANY,
        0 },
    { "spawn-module", "bridge_spawn", "no running module", try_spawn,
        FEW_MODULE, 0 },
    { "spawn_at-list", "bridge_spawn_at", "it gives no list", try_spawn_at,
        FEW_NONE, 0 },
    { "spawn_at-range", "bridge_spawn_at", "is in no range", try_spawn_at,
        FEW_RANGE, 0 },
    { "spawn_at-born", "bridge_spawn_at", "has the generation",
        try_spawn_at, FEW_BORN, 0 },
    { "spawn_at-twice", "bridge_spawn_at", "is not free", try_spawn_at,
        FEW_TWICE, 0 },
    { "spawn_in-list", "bridge_spawn_in", "it gives no list", try_spawn_in,
        FEW_NONE, 0 },
    { "spawn_in-range", "bridge_spawn_in", "there is no range",
        try_spawn_in, FEW_RANGE, 0 },
    { "spawn_in-many", "bridge_spawn_in", "and 201 are asked", try_spawn_in,
        FEW_MANY, 0 },
    { "alloc-bytes", "bridge_alloc", "it gives no bytes", try_alloc,
        FEW_NONE, 0 },
    { "alloc-room", "bridge_alloc", "is exhausted", try_alloc, FEW_MANY, 0 },
    { "alloc-module", "bridge_alloc", "no running module", try_alloc,
        FEW_MODULE, 0 }
};

uint32_t refused_host_trials(const refused_trial_t **trials)
{
    *trials = HOST;
    return (sizeof(HOST) / sizeof(*HOST));
}
