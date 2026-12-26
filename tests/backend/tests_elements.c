/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "tests_inside.h"

BACKEND_EXPORT void instance_set_element_limit(backend_instance_t *i,
    uint64_t elements)
{
    tests_demand(i, BACKEND_ELEMENT_LIMIT);
    i->element_limit = elements;
}

int tests_grow_elements(const test_api_t *api, uint64_t elements)
{
    backend_instance_t *i = tests_get_instance(api);

    if (i->element_limit && elements > i->element_limit - i->elements)
        return (0);
    i->elements += elements;
    return (1);
}

uint32_t tests_find(const test_api_t *api, uint32_t at)
{
    uint64_t args[1] = { at };

    return ((uint32_t)tests_enter(api, TESTS_FIND, args));
}

uint32_t tests_queued(const test_api_t *api, uint32_t out, uint32_t len)
{
    uint64_t args[2] = { out, len };

    return ((uint32_t)tests_enter(api, TESTS_QUEUED, args));
}

uint32_t tests_holders(const test_api_t *api, uint32_t at)
{
    uint64_t args[1] = { at };

    return ((uint32_t)tests_enter(api, TESTS_HOLDERS, args));
}

uint32_t tests_clone(const test_api_t *api, uint32_t at)
{
    uint64_t args[1] = { at };

    return ((uint32_t)tests_enter(api, TESTS_CLONE, args));
}

void tests_resize(const test_api_t *api, uint32_t at)
{
    uint64_t args[1] = { at };

    (void)tests_enter(api, TESTS_RESIZE, args);
}

void tests_send(const test_api_t *api, uint32_t slot, uint32_t ptr)
{
    uint64_t args[2] = { slot, ptr };

    (void)tests_enter(api, TESTS_SEND, args);
}
