/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef RULES_SPOILED_H
    #define RULES_SPOILED_H

    #include "rules_refused.h"

constexpr uint32_t SPOIL_TRIALS = 600;
constexpr uint32_t SPOIL_FACTS = 224;
constexpr uint32_t SPOIL_SPOTS = 1024;

enum spoil_how : uint32_t {
    SPOIL_WORD,
    SPOIL_TWO,
    SPOIL_SHORT,
    SPOIL_LONG,
    SPOIL_RECORD,
    SPOIL_HEAD,
    SPOIL_KINDS
};

/*
** What a changed word gets: a value of the generator, 0, the largest one, or
** the value of the word after it or before it.
*/
enum spoil_value : uint32_t {
    SPOIL_ANY,
    SPOIL_ZERO,
    SPOIL_MOST,
    SPOIL_NEXT,
    SPOIL_LAST,
    SPOIL_VALUES
};

/* The sections that the spoil by a layout knows, from 0. */
constexpr uint32_t SPOIL_WORLD = 1;
constexpr uint32_t SPOIL_INDEX = 2;
constexpr uint32_t SPOIL_TABLES = 3;
constexpr uint32_t SPOIL_CELLS = 5;
constexpr uint32_t SPOIL_REFS = 6;
constexpr uint32_t SPOIL_SPACE = 7;
constexpr uint32_t SPOIL_CHANGES = 8;
constexpr uint32_t SPOIL_SYSTEMS = 9;
constexpr uint32_t SPOIL_MESSAGES = 10;

typedef struct {
    bool image;
    enum spoil_how how;
    uint32_t section;
    uint32_t word;
    uint32_t turn;
    enum spoil_value value;
    bool wrong;
    const char *text;
} spoil_t;

/*
** Picks the fault of a trial. Each second trial spoils a record. Its turn
** goes through the sections, the fields and the types in order, so that each
** 4 seeds in a row reach each of them. 2 of 3 records are in an image.
*/
spoil_t spoil_pick(rules_rng_t *r, uint64_t trial);
rules_bytes_t spoil_make(rules_bytes_t good, rules_rng_t *r, spoil_t *p);
bool spoil_record(uint8_t *at, uint64_t len, spoil_t *p, rules_rng_t *r);
const char *spoil_name(const spoil_t *p);

/*
** The words of an image that hold 1 value for all, as a flag, a count or the
** first free place: each of the world, each of the head of a module and of its
** queue, and those of 1 entity of each state in the index.
*/
constexpr uint32_t SPOIL_HEADS = 256;

typedef struct {
    uint32_t section;
    uint32_t word;
} spoil_place_t;

uint32_t spoil_find_heads(rules_bytes_t b, rules_rng_t *r,
    spoil_place_t *heads);

/*
** Each module and each slice of an image tells that it has work. The next refill
** finds that again, or takes it back.
*/
void spoil_note_work(rules_bytes_t b);

/* The opposite: no module of an image, and no slice, tells of its work. */
void spoil_note_rest(rules_bytes_t b);

/*
** Each module and each slice of an image tells that an apply took changes of
** it, and that it has 2 failures. `works` is what the image tells of its work.
*/
void spoil_note_change(rules_bytes_t b, bool works);

/* Each module and each slice of an image has this count of failures. */
bool spoil_has_failures(rules_bytes_t b, uint32_t due);

/*
** The first slice of a module with slices gets a change that destroys an entity
** of its range, and the module gets 2 failures. No other queue of the image changes. `main` is
** the place of the module in the modules and the slices of the image. The image
** needs room for SPOIL_QUEUED more bytes.
*/
constexpr uint32_t SPOIL_QUEUED = 40;

bool spoil_queue_slice(rules_bytes_t *b, uint32_t main);

/* What a module, and its first slice, tell of their work: a bit for each. */
void spoil_note_slice(rules_bytes_t b, uint32_t main, uint32_t works);

uint32_t spoil_get_failures(rules_bytes_t b, uint32_t main);

/* The first slice of a module gave the first id of its block, or false. */
bool spoil_give_slice(rules_bytes_t b, uint32_t main);

/*
** The records of a section in their order, and the words before the first:
** the tables of an image, or the tables of the rows of an image or a delta.
*/
typedef struct {
    uint32_t *head;
    uint32_t *at[SPOIL_SPOTS];
    uint32_t count;
} spoil_list_t;

const spoil_list_t *spoil_list_tables(rules_bytes_t b);
const spoil_list_t *spoil_list_rows(rules_bytes_t b);

/* The table of the rows with this number, or null. */
uint32_t *spoil_find_rows(rules_bytes_t b, uint32_t table);

/* The first queued attach gets another type, or its list another place. */
bool spoil_queued_type(uint8_t *at, uint64_t len, uint32_t type);
bool spoil_queued_items(uint8_t *at, uint64_t len, bridge_items_t items);
bool spoil_queued_step(uint8_t *at, uint64_t len);
bool spoil_queued_clone(uint8_t *at, uint64_t len);
bool spoil_queued_id(uint8_t *at, uint64_t len);

/* The first change of an operation, and the first queue with as many marks. */
uint32_t *spoil_queued(uint8_t *at, uint64_t len, uint32_t op);
uint32_t *spoil_queue(uint8_t *at, uint64_t len, uint32_t marks);

/* The types that the first queued attach gets in turn. */
constexpr uint32_t SPOIL_TYPES = 48;

/*
** The word of the cells where the bits of shown:Cell start, or none, and 2
** numbers of the budget. Then the place of the module with slices, or 0.
*/
typedef struct {
    uint64_t given;
    uint32_t columns;
    uint32_t types;
    uint32_t sliced;
} spoil_marks_t;

/*
** An image states facts that the world can count itself, and each is held
** against that count: docs/intern/storage/storage_check_world.c.md. Gives a
** copy with 1 wrong fact, and the text of its refusal. Null if the image has
** nothing that shows it.
*/
const char *spoil_fact(uint32_t i, rules_bytes_t good, const spoil_marks_t *m,
    rules_bytes_t *bad);

/* The same for a delta, of which some facts need the image before it. */
const char *spoil_delta_fact(uint32_t i, const rules_bytes_t *b,
    rules_bytes_t *bad);

typedef struct {
    bool (*spoil)(rules_bytes_t *b, const spoil_marks_t *m);
    const char *text;
} spoil_fact_t;

/* The facts of tests/rules/rules_spoiled_names.c. */
bool spoil_name_new(rules_bytes_t *b, const spoil_marks_t *m);
bool spoil_name_dead(rules_bytes_t *b, const spoil_marks_t *m);
bool spoil_name_old(rules_bytes_t *b, const spoil_marks_t *m);
bool spoil_name_gone(rules_bytes_t *b, const spoil_marks_t *m);
bool spoil_name_left(rules_bytes_t *b, const spoil_marks_t *m);

/* Tells in the image that an entity is a husk. False for the entity 0. */
bool spoil_mark_husk(rules_bytes_t *b, uint32_t e);
bool spoil_husk_bare(rules_bytes_t *b, const spoil_marks_t *m);
bool spoil_husk_full(rules_bytes_t *b, const spoil_marks_t *m);
bool spoil_held_lost(rules_bytes_t *b, const spoil_marks_t *m);

/* The facts of tests/rules/rules_spoiled_image.c. */
uint32_t spoil_image_facts(const spoil_fact_t **facts);

/*
** A fact of tests/rules/rules_spoiled_links.c, on the copy itself. With the
** text SPOIL_TAKEN the fact is another state of a world, which the world takes
** and then gives back.
*/
    #define SPOIL_TAKEN "the world takes it"

const char *spoil_link(uint32_t i, rules_bytes_t *b);
const char *spoil_delta_link(uint32_t i, rules_bytes_t *b);

/* The facts of tests/rules/rules_spoiled_limits.c, and after them the links. */
const char *spoil_limit(uint32_t i, rules_bytes_t *b, const spoil_marks_t *m);

/* The facts after those, of tests/rules/rules_spoiled_bytes.c. */
const char *spoil_byte(uint32_t i, rules_bytes_t *b);
const char *spoil_delta_byte(uint32_t i, rules_bytes_t *b);

/* The storage and the size of each id, and the count of the systems. */
constexpr uint32_t SPOIL_IDS = 256;

typedef struct {
    uint32_t kept[SPOIL_IDS];
    uint32_t size[SPOIL_IDS];
    uint32_t *systems;
} spoil_kinds_t;

/*
** A table of the rows: its number, its rows, its columns, and 1 for a part of
** it. Then the ids, or the count of their runs, and the head of each column by
** its type.
*/
typedef struct {
    uint32_t *at;
    uint32_t *who;
    uint32_t *column[SPOIL_IDS];
} spoil_rows_t;

void spoil_read_rows(rules_read_t *r, const spoil_kinds_t *k,
    spoil_rows_t *x);
uint32_t *spoil_next_run(uint32_t *run, uint32_t size, bool bits);
void spoil_read_runs(rules_read_t *r, uint32_t runs, uint32_t size, bool bits);

/* The heap: its gaps, its use, its blocks with their bytes, and its end. */
typedef struct {
    uint32_t *gap;
    uint32_t *used;
    uint32_t *block;
    uint32_t *end;
    uint32_t gaps;
    uint32_t count;
    uint32_t base;
} spoil_heap_t;

uint32_t *spoil_body(rules_bytes_t b, uint32_t id, uint64_t *len);
uint32_t *spoil_region(uint32_t **space, uint32_t region);
uint32_t *spoil_find_heap(rules_bytes_t b);
uint32_t *spoil_find_types(rules_bytes_t b);
uint32_t *spoil_pass_text(uint32_t *at);
uint32_t *spoil_find_share(rules_bytes_t b);
uint32_t *spoil_find_table(rules_bytes_t b, uint32_t flag, uint32_t rows);
spoil_heap_t spoil_heap(rules_bytes_t b);
void spoil_read_kinds(rules_bytes_t b, spoil_kinds_t *k);
void spoil_end(rules_bytes_t *b, uint32_t *at, uint64_t len, uint64_t words);
void spoil_mark(rules_bytes_t a, rules_bytes_t b, uint32_t e,
    spoil_marks_t *m);

bool spoil_load_drift(rules_world_t *s, uint64_t seed);
void spoil_write_one(rules_world_t *s, const char *name, uint32_t row,
    enum bridge_edit_kind kind);

/*
** The world takes the image, and the next barrier finds the work of each
** module.
*/
bool spoil_find_work(bridge_world_t *w, rules_bytes_t image, rules_try_t *t);

/*
** The world takes the image and has a barrier, so no module has work. Then an
** image tells only that an apply took changes of each module. The next barrier
** takes 1 from the failures of each one, whatever the image tells of its work.
*/
bool spoil_find_change(bridge_world_t *w, rules_bytes_t image, rules_try_t *t);

/* The same for the work of a slice, whose good change counts for its module. */
bool spoil_find_slice(bridge_world_t *w, rules_bytes_t image, uint32_t main,
    rules_try_t *t);

/* A world refuses 2 entries of an image that are for 1 target of a holder. */
bool spoil_refuse_pair(rules_try_t *t);

/*
** Works with a world that took a spoiled image, and unloads all its modules.
** Then it has no module. The text tells the first thing that does not work.
*/
bool spoil_use_world(refused_t *x, rules_try_t *t);

bool rules_spoiled(rules_try_t *t);

bool rules_retyped(rules_try_t *t);

bool rules_stray(rules_try_t *t);

bool rules_full(rules_try_t *t);

bool rules_heir(rules_try_t *t);
bool rules_room(rules_try_t *t);

#endif
