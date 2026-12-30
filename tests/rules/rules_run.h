/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef TEST_RULES_RUN_H
    #define TEST_RULES_RUN_H

    #include "rules.h"

/*
** A rule is 1 case or 2, and has 1 part or more: docs/tests/rules.md. A
** part has fixed seeds, 1 to its count, so each run reaches each branch that
** its generator can reach. The seeds of the file of test come after them. With
** --more, a run has only those of the file: another case of the rule has the
** fixed ones. If each seed selects another fault or function, no run takes fewer
** seeds. A part that runs no phase is idle. The heap is the count of seeds that
** reach each kind of block in the heap with guard pages, if that needs more than
** 1 of 4. A part whose worlds reload says so, and also if one of them goes a way
** with orphans: rules_inputs_orphan.c. A part whose world runs again from an
** image of before its reloads says so too: rules_inputs_rerun.c. So does one with
** ways where a number of a singleton that goes is compared after the reload, and
** one that compares the items of lists. The reloads hold a bit for each of these.
*/
enum rules_reloads : uint32_t {
    RULES_RELOADS = 1, RULES_ORPHANS = 2, RULES_OLDER = 4,
    RULES_LONE = 8
};

typedef struct {
    const char *rule;
    const char *part;
    uint32_t seeds;
    bool each;
    bool idle;
    uint32_t heap;
    uint32_t reloads;
} rules_part_t;

typedef struct {
    uint64_t from;
    uint64_t seeds;
    const char *flag;
    const char *cut;
    const char *file;
    const char *docs;
    uint32_t sizes;
    bool first;
    bool half;
    bool more;
} rules_plan_t;

constexpr uint32_t RULES_FILE = 100000;

/* The status of a run with no failed seed that did not reach what it must. */
constexpr int RULES_UNREACHED = 4;

uint32_t rules_list_parts(const rules_part_t **parts);
const rules_part_t *rules_find_part(const char *name);
rules_rule_fn_t rules_find(const char *name);

[[nodiscard]] uint32_t rules_read_seeds(const char *path, uint64_t *seeds);
int rules_run_part(const char *name, rules_rule_fn_t run,
    const rules_plan_t *p, const uint64_t *more, uint32_t count);
bool rules_move_all(const char *rule);
bool rules_can_all(void);

#endif
