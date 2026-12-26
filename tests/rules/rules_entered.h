/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#ifndef TEST_RULES_ENTERED_H
    #define TEST_RULES_ENTERED_H

    #include "rules_kept.h"

constexpr uint32_t ENTERED_ROOM = 256;
constexpr uint8_t ENTERED_FILL = 0xA5;
constexpr uint32_t ENTERED_CHANGES = 16;
constexpr char ENTERED_ME[] = "pa:one@0.1.0";

/* What a function gives while another call runs. */
enum entered_kind {
    GIVES_1,
    GIVES_LESS,
    LISTS
};

/*
** Which calls Bridge refuses with a record between 2 phases. HELD: those from
** another thread than that of a pinned module. BOTH: those of a stopped world
** too.
*/
enum entered_check {
    FREE,
    HELD,
    BOTH
};

typedef struct {
    const char *name;
    enum entered_kind kind;
    int64_t (*call)(bridge_world_t *w, uint8_t *room, uint32_t at);
    enum entered_check check;
} entered_fn_t;

/* The functions that change the world come first, then those that read. */
uint32_t entered_list(const entered_fn_t **functions);

/* Gives whether a place that is not there gives another result than none. */
bool entered_has_place(const entered_fn_t *f, int64_t *want);

/* Judges each function in a stopped world, and beside a pinned module. */
bool entered_try_held(uint64_t seed, rules_try_t *t);
bool entered_try_stops(uint64_t seed, rules_try_t *t);

/* Judges each list in each room, and each call that lacks a thing. */
bool entered_try_rooms(rules_try_t *t);
bool entered_try_nulls(bridge_world_t *w, rules_try_t *t);

#endif
