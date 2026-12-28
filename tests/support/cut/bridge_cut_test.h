/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef TEST_BRIDGE_CUT_TEST_H
    #define TEST_BRIDGE_CUT_TEST_H

#include <stdint.h>

/* The steps of work that the test build of Bridge counted, or 0 in another. */
uint64_t cut_work(void);
bool cut_ticks(uint32_t step);
void bridge_ticks_set(uint32_t step);
uint32_t bridge_ticks_step(void);
bool cut_publishes(uint32_t step);
void bridge_publishes_set(uint32_t step);
uint32_t bridge_publishes_step(void);
uint64_t bridge_work_done(void);

int bridge_cut_select(const char *name);
const char *bridge_cut_name(void);

#endif
