/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "abi_declare.h"
#include "abi_entry.h"
#include "storage_read.h"
#include "storage_table.h"
#include "storage_test.h"
#include "storage_toggled.h"
#include "storage_value.h"
#include "storage_view.h"

constexpr uint32_t MOVES_TYPES = 6;
constexpr uint32_t MOVES_TOGGLE = 2;
constexpr uint32_t MOVES_IDS = 200;
constexpr uint32_t MOVES_ENTITIES = 256;
constexpr uint32_t MOVES_QUEUE = 1 << 18;
constexpr uint32_t MOVES_MARKS = 16;
constexpr uint32_t MOVES_RANGES = 4096;
constexpr uint32_t MOVES_IMAGE = 1 << 17;
constexpr uint32_t MOVES_OFF = 1u << 30;

/* What a world did: a move, a refused one, 1 after a change, or no new type. */
enum moves_way : uint32_t { M_GOES, M_REFUSED, M_WAITED, M_FULL, M_WAYS };

typedef struct {
    module_t m;
    declared_type_t *types[MOVES_TYPES];
    uint64_t ids[MOVES_IDS];
    uint32_t used;
    uint64_t draws;
} moves_t;

/* The bytes of a world in 1 hash, and each value, with 1 bit if it is off. */
typedef struct {
    uint64_t hash;
    uint32_t values[MOVES_ENTITIES][MOVES_TYPES];
} moves_look_t;

static uint32_t draw(moves_t *x, uint32_t n)
{
    x->draws = x->draws * 6364136223846793005ull + 1442695040888963407ull;
    return ((uint32_t)((x->draws >> 33) % n));
}

/* A new type has its value at 0, and then as many words as its size has. */
static declared_type_t *make(moves_t *x, char letter, uint32_t kept,
    uint32_t size)
{
    char desc[48] = "{ uint32_t v; }";
    declaring_t g = { .m = &x->m, .desc = desc };

    if (size > 4)
        (void)snprintf(desc, sizeof(desc), "{ uint32_t v; uint32_t w[%u]; }",
            size / 4 - 1);
    (void)snprintf(g.name, sizeof(g.name), "pa:%c", letter);
    g.bare = g.name + 3;
    g.d = (bridge_declaration_t){ .struct_size = sizeof(g.d),
        .kind = BRIDGE_STRUCT, .size = size, .align = 4, .storage = kept,
        .desc_len = (uint32_t)strlen(desc),
        .on_destroy = BRIDGE_ON_DESTROY_REMOVE };
    x->m.refused = 0;
    return (abi_make_type(&g) ? nullptr : g.c);
}

/* A module by hand: it queues changes, and no program is behind it. */
static bool open_world(storage_test_t *t, moves_t *x)
{
    static const uint32_t KEPT[MOVES_TYPES] = { BRIDGE_TABLE, BRIDGE_TABLE,
        BRIDGE_TOGGLE, BRIDGE_SPARSE_SET, BRIDGE_TABLE, BRIDGE_TABLE };
    bridge_config_t cfg = t->cfg;
    bool ok;

    cfg.table_keep = 4;
    cfg.budget = (bridge_budget_t){ .entities = MOVES_ENTITIES,
        .tables = draw(x, 2) ? 6 + draw(x, 30) : 64, .types = 32, .systems = 1,
        .terms = 1, .modules = 1, .persistent = 4096,
        .columns = 1024 + 16 * draw(x, 300), .sparse_sets = 2,
        .direct_indexed = 1, .references = 64, .heap = 4096,
        .messages = 4096 };
    x->m = (module_t){ .identity = "pa:x@0.1.0", .linked = true, .turn = 1,
        .queue_room = MOVES_QUEUE, .mark_room = MOVES_MARKS };
    x->m.w = bridge_create(&cfg, storage_test_hear_nothing, t);
    x->m.priv = calloc(1, 1 << 16);
    x->m.queue = malloc(MOVES_QUEUE);
    x->m.marks = calloc(MOVES_MARKS, sizeof(*x->m.marks));
    x->m.writable = calloc(MOVES_ENTITIES, 1);
    ok = x->m.w && x->m.priv && x->m.queue && x->m.marks && x->m.writable;
    if (x->m.writable)
        memset(x->m.writable, 0xff, MOVES_ENTITIES);
    for (uint32_t i = 0; ok && i < MOVES_TYPES; i++) {
        x->types[i] = make(x, (char)('A' + i), KEPT[i], 4);
        ok = x->types[i] != nullptr;
    }
    return (ok);
}

static void close_world(moves_t *x)
{
    (void)bridge_destroy(x->m.w);
    free(x->m.priv);
    free(x->m.queue);
    free(x->m.marks);
    free(x->m.writable);
}

static bool queue(moves_t *x, uint64_t id, enum change_op kind)
{
    declared_type_t *c = kind == CHANGE_DESTROY ? nullptr
        : x->types[draw(x, MOVES_TYPES)];
    const uint32_t value = draw(x, 1'000'000);
    const uint32_t size = kind == CHANGE_ATTACH ? sizeof(value) : 0;
    change_t ch = { id, c, size, kind };

    return (!queue_change(&x->m, &ch, size, &value));
}

static bool change(moves_t *x, uint32_t count)
{
    bool ok = true;

    for (uint32_t i = 0; ok && i < count; i++) {
        const uint32_t way = draw(x, 8);
        uint64_t *id = &x->ids[x->used];

        if (way < 3 && x->used < MOVES_IDS) {
            ok = storage_reserve(x->m.w->storage, 0, id, 1) == 1;
            storage_hand_out(x->m.w->storage, id, ok);
            x->used += ok;
        } else if (x->used)
            id = &x->ids[draw(x, x->used)];
        else
            continue;
        ok = ok && queue(x, *id, way < 6 ? CHANGE_ATTACH : way == 6
            ? CHANGE_DETACH : CHANGE_DESTROY);
    }
    return (ok);
}

/* A barrier. Then a value of the toggle type can go off, as a system does it. */
static void apply(moves_t *x)
{
    storage_t *r = x->m.w->storage;
    const uint32_t e = (uint32_t)x->ids[draw(x, x->used + 1)];

    block_note_work(x->m.w, &x->m);
    storage_apply(r, true);
    storage_end_publish(r);
    x->m.w->barriers++;
    if (r->index[e].table != DEAD && get_value(r, e, x->types[MOVES_TOGGLE]->type)
        && x->types[MOVES_TOGGLE]->type->kept == BRIDGE_TOGGLE)
        turn_off(r, e, x->types[MOVES_TOGGLE]->type);
}

static void mix(moves_look_t *l, const void *at, size_t len)
{
    l->hash = l->hash * 31 + abi_hash_text(at, len);
}

/* The image, the tables with their columns, the free room and the values. */
static void look(const moves_t *x, moves_look_t *l)
{
    static uint8_t image[MOVES_IMAGE];
    const storage_t *r = x->m.w->storage;
    const region_t *space = &x->m.w->column_space;
    const int64_t len = bridge_take_image(x->m.w, (bridge_buffer_t){ image,
        sizeof(image) });
    uint32_t word;

    memset(l, 0, sizeof(*l));
    mix(l, image, len > 0 ? (size_t)len : 0);
    mix(l, space->gaps, space->count * sizeof(*space->gaps));
    for (uint32_t i = 1; i < r->table_high; i++)
        if (r->tables[i].live) {
            mix(l, &r->tables[i], sizeof(r->tables[i]));
            mix(l, get_columns(r, i), x->m.w->type_count * sizeof(uint32_t));
        }
    for (uint32_t e = 1; e < r->high; e++)
        for (uint32_t k = 0; r->index[e].table != DEAD && k < MOVES_TYPES; k++) {
            const storage_type_t *type = x->types[k]->type;
            const uint32_t at = get_value(r, e, type);

            for (uint32_t b = 0; at && b < type->size; b += 4) {
                memcpy(&word, x->m.w->shared + at + b, 4);
                l->values[e][k] += word * (b ? 0x9e3779b1u + 2 * b : 1);
            }
            l->values[e][k] += at ? 1 + is_off(r, e, type) * MOVES_OFF : 0;
        }
}

/* The bytes of the columns that no table, no type and no gap has. */
static uint64_t count_lost(const moves_t *x)
{
    static range_t list[MOVES_RANGES];

    return (storage_check_columns(x->m.w->storage, list));
}

/* The new type takes the place of the old one. Only a toggle keeps a value off. */
static void replace(moves_t *x, uint32_t which, declared_type_t *to,
    moves_look_t *was)
{
    const bool wakes = to->type->kept != BRIDGE_TOGGLE;

    x->types[which] = to;
    for (uint32_t e = 0; wakes && e < MOVES_ENTITIES; e++)
        was->values[e][which] &= ~MOVES_OFF;
}

/*
** A try changes nothing. If nothing changes after it, the move ends as the try
** says. A move that is refused changes nothing, and else each value is there.
*/
static const char *judge(moves_t *x, storage_moving_t *v, uint32_t which,
    declared_type_t *to, uint32_t ways[M_WAYS])
{
    static moves_look_t s[2];
    const bool waits = draw(x, 2);
    enum storage_moved tried;
    enum storage_moved got;

    look(x, &s[0]);
    tried = storage_try_moves(v);
    look(x, &s[1]);
    if (memcmp(&s[0], &s[1], sizeof(s[0])))
        return ("a try changes the world");
    if (waits && !change(x, draw(x, 20)))
        return ("no change after a try");
    if (waits)
        apply(x);
    look(x, &s[0]);
    got = storage_convert(v);
    if (!waits && tried != got)
        return ("a try says another end than the move");
    ways[waits ? M_WAITED : got == STORAGE_MOVED ? M_GOES : M_REFUSED]++;
    if (got == STORAGE_MOVED)
        replace(x, which, to, &s[0]);
    look(x, &s[1]);
    if (count_lost(x))
        return ("a move loses a block, or 2 blocks have the same bytes");
    if (got == STORAGE_MOVED)
        return (memcmp(s[0].values, s[1].values, sizeof(s[0].values))
            ? "a move loses a value" : nullptr);
    return (memcmp(&s[0], &s[1], sizeof(s[0])) ? "a refused move changes the "
        "world" : nullptr);
}

/* A type of another storage layout and size takes the place of 1 of the 6. */
static const char *run_world(storage_test_t *t, moves_t *x,
    uint32_t ways[M_WAYS])
{
    static const uint32_t KEPT[3] = { BRIDGE_TABLE, BRIDGE_TOGGLE,
        BRIDGE_SPARSE_SET };
    static const storage_run_t WHOLE = { 0, 0, 4 };
    const char *why = open_world(t, x) ? nullptr : "no world";
    const uint32_t which = draw(x, MOVES_TYPES);
    storage_move_t move = { .runs = &WHOLE, .run_count = 1 };
    storage_moving_t *v = nullptr;
    declared_type_t *to = nullptr;

    for (uint32_t i = 1 + draw(x, 6); !why && i; i--) {
        why = change(x, draw(x, 40)) ? nullptr : "no change";
        apply(x);
    }
    if (!why)
        to = make(x, 'Z', KEPT[draw(x, 3)], 4 + 4 * draw(x, 8));
    ways[M_FULL] += !why && !to;
    if (to) {
        move.from = x->types[which]->type;
        move.to = to->type;
        v = storage_open_moves(x->m.w->storage, &move, 1);
        why = v ? judge(x, v, which, to, ways) : "no memory for a move";
        storage_close_moves(v);
    }
    close_world(x);
    return (why);
}

/*
** Small worlds with a random past, 1 for each seed. None has a host or a file of
** a module, so 1 of them costs less than 1 ms: "moves --seeds <count>".
*/
enum storage_test_end storage_test_move(storage_test_t *t)
{
    static moves_t x;
    uint32_t ways[M_WAYS] = {};
    const uint32_t count = t->more ? (uint32_t)strtoul(t->more, nullptr, 10)
        : 0;
    const char *why = nullptr;
    uint32_t i = 0;

    printf("inputs:");
    for (; !why && i < count; i++) {
        x = (moves_t){ .draws = i * 977ull + 5 };
        why = run_world(t, &x, ways);
        if (i % 100 == 0)
            printf(" %016llx", (unsigned long long)x.draws);
    }
    printf("\n");
    if (why)
        printf("FAIL: world %u: %s\n", i - 1, why);
    printf("%u seeds: moves %u, refused %u, after a change %u, no type %u\n",
        count, ways[M_GOES], ways[M_REFUSED], ways[M_WAITED], ways[M_FULL]);
    return (why ? STORAGE_TEST_FAILED : STORAGE_TEST_DONE);
}
