/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef RULES_SPOILED_H
    #define RULES_SPOILED_H

    #include "rules_refused.h"

constexpr uint32_t SPOIL_TRIALS = 600;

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

bool rules_spoiled(rules_try_t *t);

bool rules_retyped(rules_try_t *t);

bool rules_stray(rules_try_t *t);

bool rules_full(rules_try_t *t);

bool rules_heir(rules_try_t *t);

#endif
