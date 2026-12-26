/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "tests_inside.h"

static bool names_system(const char *name)
{
    static const char *const OTHERS[4] = { "init", "reload", "shutdown",
        "ghost" };
    uint32_t i = 0;

    while (i < 4 && strcmp(OTHERS[i], name))
        i++;
    return (i == 4);
}

/*
** The header names the system that runs, and none for each other function:
** docs/extern/bridge_abi.h.md, *bridge_header_t*.
*/
static void claim_named(const backend_func_t *f)
{
    const bridge_header_t *h = (const void *)f->instance->api.private_base;
    const bool named = h->system != UINT32_MAX;

    if (named == f->system && (named || (!h->observer && !h->access)))
        return;
    printf("FAIL: the header names the system %u, the observer %u and the "
        "access %u as %s begins\n", h->system, h->observer, h->access,
        f->system ? "a system" : "a function that is no system");
    (void)fflush(stdout);
    abort();
}

BACKEND_EXPORT backend_func_t *instance_get_func(backend_instance_t *i,
    const char *name, backend_err_t *err)
{
    char symbol[160];
    backend_func_t *f;
    void *fn;

    snprintf(symbol, sizeof(symbol), "%s%.150s", i->m->keep ? "" : "module_",
        name);
    fn = os_lib_get_symbol(i->m->lib, symbol);
    if (i->copied && os_lib_get_symbol(i->m->lib, "test_copy_blind"))
        fn = nullptr;
    if (!fn) {
        snprintf(err->text, sizeof(err->text), "no exported function '%s'",
            symbol);
        return (nullptr);
    }
    f = calloc(1, sizeof(*f));
    f->instance = i;
    f->fn = fn;
    f->system = names_system(name);
    f->next = i->funcs;
    i->funcs = f;
    return (f);
}

static int32_t run(const backend_func_t *f)
{
    backend_instance_t *i = f->instance;

    if (!i->m->keep)
        return (((int (*)(const test_api_t *))f->fn)(&i->api));
    i->m->keep(&i->api);
    return (((int (*)(void))f->fn)());
}

BACKEND_EXPORT int call(backend_func_t *f, int32_t *status, backend_err_t *err)
{
    backend_instance_t *i = f->instance;
    uint64_t before = i->calling;
    jmp_buf *outer = i->out;
    jmp_buf here;
    volatile int ended = 0;

    i->out = &here;
    i->calling = os_get_thread_id();
    i->refused = 0;
    if (setjmp(here)) {
        ended = 1;
        snprintf(err->text, sizeof(err->text), "trapped: %s", i->why);
    } else {
        claim_named(f);
        *status = run(f);
    }
    i->timeout = 0;
    i->calling = before;
    i->out = outer;
    return (ended);
}
