/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "tests_inside.h"

/* The images, the instances and the memories that no world has destroyed. */
static _Atomic uint32_t lives[TESTS_LIVES];

uint32_t tests_live(enum tests_life kind, int32_t by)
{
    return (lives[kind] += (uint32_t)by);
}

BACKEND_EXPORT backend_instance_t *instance_create(backend_module_t *m,
    const backend_memory_import_t *memories, uint32_t count,
    backend_err_t *err)
{
    backend_instance_t *i = m->stray ? nullptr : calloc(1, sizeof(*i));

    if (!i) {
        snprintf(err->text, sizeof(err->text), "nothing answers its import "
            "'elsewhere::number'");
        return (nullptr);
    }
    i->m = m;
    tests_fill_api(&i->api);
    i->api.own = i->own;
    tests_take_memories(&i->api, memories, count);
    if (!i->api.shared_base || !i->api.private_base)
        snprintf(err->text, sizeof(err->text), "it was not handed both "
            "memories");
    else if (tests_knows_header(&i->api, m->header, err)) {
        (void)tests_live(TESTS_INSTANCE, 1);
        return (i);
    }
    free(i);
    return (nullptr);
}

BACKEND_EXPORT void instance_destroy(backend_instance_t *i)
{
    backend_func_t *f = i->funcs;

    while (f) {
        i->funcs = f->next;
        free(f);
        f = i->funcs;
    }
    (void)tests_live(TESTS_INSTANCE, -1);
    free(i);
}

/* A limit comes to a module only if its source demands it. */
void tests_demand(const backend_instance_t *i, enum backend_capability kind)
{
    if (i->m->demands & kind)
        return;
    printf("FAIL: a limit of the kind %u, and the module demands %u\n",
        (uint32_t)kind, (uint32_t)i->m->demands);
    (void)fflush(stdout);
    abort();
}

BACKEND_EXPORT void instance_set_work_limit(backend_instance_t *i,
    uint64_t units)
{
    tests_demand(i, BACKEND_WORK_LIMIT);
    i->bounded = 1;
    i->work = units;
}

BACKEND_EXPORT void instance_set_timeout(backend_instance_t *i, uint64_t nanos)
{
    tests_demand(i, BACKEND_TIMEOUT);
    i->timeout = nanos;
}

BACKEND_EXPORT void instance_set_memory_limit(backend_instance_t *i,
    uint64_t bytes)
{
    tests_demand(i, BACKEND_MEMORY_LIMIT);
    i->memory_limit = bytes;
}
