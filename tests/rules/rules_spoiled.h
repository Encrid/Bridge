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
    SPOIL_KINDS
};

/* The sections that the spoil by a layout knows, from 0. */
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
    bool wrong;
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
** numbers of the budget.
*/
typedef struct {
    uint64_t given;
    uint32_t columns;
    uint32_t types;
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

bool rules_spoiled(rules_try_t *t);

bool rules_retyped(rules_try_t *t);

bool rules_stray(rules_try_t *t);

bool rules_full(rules_try_t *t);

bool rules_heir(rules_try_t *t);
bool rules_room(rules_try_t *t);

#endif
