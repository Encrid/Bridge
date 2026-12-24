/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>

#include "storage.h"
#include "storage_test.h"

static const storage_shape_t single = { 4, 4, BRIDGE_SINGLETON, 0 };

static uint32_t heard_attaches;

static void hear_attach(void *ctx, uint64_t id, enum bridge_event event,
    const uint32_t *olds)
{
    (void)ctx;
    (void)id;
    (void)olds;
    heard_attaches += (event & BRIDGE_ON_ATTACH) != 0;
}

enum storage_test_end storage_test_give_two_singles(storage_test_t *t)
{
    storage_t *r = t->w->storage;
    storage_type_t *a = storage_declare(r, &single);
    storage_type_t *b = storage_declare(r, &single);
    storage_term_t term = { a, BRIDGE_AND };
    storage_listener_t hear = { BRIDGE_ON_ENTER | BRIDGE_ON_ATTACH
        | BRIDGE_ON_LEAVE, hear_attach, nullptr };
    uint32_t value = 7;
    uint32_t row;
    single_kept_t kept = { .row = (uint8_t *)&row };

    (void)storage_add_observer(r, &term, 1, &hear);
    (void)storage_give_single(r, a, &value, &kept);
    heard_attaches = 0;
    (void)storage_give_single(r, b, &value, &kept);
    printf("A observer heard ON_ATTACH when B got its value: %u\n",
        heard_attaches);
    return (STORAGE_TEST_DONE);
}
