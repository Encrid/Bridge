/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef TEST_FINDER_H
    #define TEST_FINDER_H

    #include <stdint.h>

uint32_t test_find_name(const char *name, uint32_t len);
void test_say_late(void);
void test_add_twin(void);
void test_add_heard(uint32_t pos);

#endif
