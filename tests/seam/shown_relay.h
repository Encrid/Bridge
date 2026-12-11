/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef TEST_SHOWN_RELAY_H
    #define TEST_SHOWN_RELAY_H

    #include "cases.h"

typedef struct {
    bridge_description_t d;
    char text[96];
} old_t;

bridge_buffer_t test_make_old(old_t *o, const char *name,
    enum bridge_kind kind, uint32_t size, const char *desc);

void test_say_one_relay(host_t *h, const char *what,
    const bridge_buffer_t *was, uint32_t count, const int32_t *bytes,
    uint32_t len);

void test_say_relay_wrong(host_t *h);

void test_say_relay_bad(host_t *h);

#endif
