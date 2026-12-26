/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdlib.h>

#include "tests_inside.h"

/*
** A change that is taken fits in the room of changes, and takes its bytes of
** it. A change of a system that runs alone is done at once with those before
** it, so the room does not become smaller.
*/
void tests_claim(const backend_instance_t *i, enum tests_entry entry,
    uint32_t left)
{
    const bridge_header_t *h = (const void *)i->api.private_base;
    const int32_t took = (int32_t)(left - tests_get_left(i));
    const bool tells = h->size > offsetof(bridge_header_t, changes_left);
    const bool queues = tells && (entry == TESTS_DESTROY
        || entry == TESTS_DETACH || entry == TESTS_ATTACH);

    if (!queues || (left >= BRIDGE_CHANGE_HEAD && took % 8 == 0
        && (took <= 0 || took == BRIDGE_CHANGE_HEAD || (entry == TESTS_ATTACH
        && took > (int32_t)BRIDGE_CHANGE_HEAD
        && took <= (int32_t)left))))
        return;
    printf("FAIL: the call '%s' takes %d bytes of a room of changes of %u\n",
        TESTS_ENTRY_NAMES[entry], took, left);
    (void)fflush(stdout);
    abort();
}

static void end_call(backend_instance_t *i, const char *why)
{
    if (!i->out)
        return;
    i->why = why;
    longjmp(*i->out, 1);
}

void tests_trap(const test_api_t *api)
{
    end_call(tests_get_instance(api), "the module asked for it");
}

void tests_spend(const test_api_t *api, uint64_t units)
{
    backend_instance_t *i = tests_get_instance(api);

    if (!i->bounded)
        return;
    if (units > i->work) {
        i->work = 0;
        end_call(i, "the work limit is used up");
    }
    i->work -= units;
}

/* Gives the count of the waits of all instances of this library, from 1. */
uint32_t tests_wait(const test_api_t *api, uint64_t nanos)
{
    static _Atomic uint32_t waits;
    backend_instance_t *i = tests_get_instance(api);

    if (i->timeout && nanos > i->timeout)
        end_call(i, "the timeout passed");
    return (++waits);
}

int tests_grow(const test_api_t *api, uint64_t bytes)
{
    backend_instance_t *i = tests_get_instance(api);

    if (i->memory_limit && bytes > i->memory_limit - i->memory)
        return (0);
    i->memory += bytes;
    return (1);
}
