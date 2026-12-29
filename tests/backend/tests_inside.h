/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef BRIDGE_TESTS_BACKEND_INSIDE_H
    #define BRIDGE_TESTS_BACKEND_INSIDE_H

    #include <setjmp.h>
    #include <stddef.h>
    #include <stdio.h>
    #include <string.h>

    #include "bridge_backend.h"
    #include "os.h"
    #include "test_module.h"

enum tests_entry : uint32_t {
    TESTS_DECLARE,
    TESTS_ADD_SYSTEM,
    TESTS_OBSERVE,
    TESTS_SPAWN,
    TESTS_DESTROY,
    TESTS_ATTACH,
    TESTS_DETACH,
    TESTS_ALLOC,
    TESTS_DESCRIBE,
    TESTS_FIND,
    TESTS_QUEUED,
    TESTS_HOLDERS,
    TESTS_CLONE,
    TESTS_RESIZE,
    TESTS_SEND,
    TESTS_ENTRIES
};

static const char *const TESTS_ENTRY_NAMES[TESTS_ENTRIES] = {
    "declare",
    "add_system",
    "observe",
    "spawn",
    "destroy",
    "attach",
    "detach",
    "alloc",
    "describe",
    "find",
    "queued",
    "holders",
    "clone",
    "resize",
    "send"
};

struct backend {
    enum backend_capability capabilities;
    uint64_t reservation;
    uint64_t guard;
    uint64_t granule;
    uint32_t told;
};

struct backend_memory {
    void *ptr;
    uint64_t len;
};

struct backend_module {
    void *lib;
    void (*keep)(const test_api_t *);
    bool stray;
    bool insists;
    bool undefined;
    bool lone;
    uint32_t before;
    uint32_t after;
    enum backend_capability demands;
};

constexpr uint32_t TESTS_OWN_BYTES = 64;

struct backend_func {
    backend_instance_t *instance;
    void *fn;
    bool system;
    backend_func_t *next;
};

struct backend_instance {
    backend_module_t *m;
    test_api_t api;
    backend_fn_t fns[TESTS_ENTRIES];
    void *uds[TESTS_ENTRIES];
    uint64_t calling;
    int refused;
    int bounded;
    jmp_buf *out;
    const char *why;
    uint64_t work;
    uint64_t timeout;
    uint64_t memory_limit;
    uint64_t memory;
    uint64_t element_limit;
    uint64_t elements;
    backend_func_t *funcs;
    bool copied;
    uint8_t own[TESTS_OWN_BYTES];
};

typedef struct {
    enum backend_type params[3];
    uint32_t count;
    enum backend_type result;
} tests_shape_t;

static inline backend_instance_t *tests_get_instance(const test_api_t *api)
{
    char *base = (char *)api - offsetof(backend_instance_t, api);

    return ((backend_instance_t *)base);
}

void tests_claim(const backend_instance_t *i, enum tests_entry entry,
    uint32_t left);

/* What is left of the room of changes, or 0 if the header does not tell it. */
static inline uint32_t tests_get_left(const backend_instance_t *i)
{
    const bridge_header_t *h = (const void *)i->api.private_base;

    return (h->size > offsetof(bridge_header_t, changes_left)
        ? h->changes_left : 0);
}

/*
** The room for the result of an entry has no value before the call:
** docs/extern/bridge_backend.h.md, *define_func*. So an entry that
** leaves its result as it is gives this word to the module.
*/
constexpr uint64_t TESTS_UNWRITTEN = 0x5a5a'5a5a'5a5a'5a5a;

static inline uint64_t tests_enter(const test_api_t *api,
    enum tests_entry entry, const uint64_t *args)
{
    backend_instance_t *i = tests_get_instance(api);
    uint64_t result = TESTS_UNWRITTEN;
    uint32_t left;

    if (!i->calling || (i->refused && !i->m->insists) || !i->fns[entry])
        return (0);
    if (i->calling != os_get_thread_id())
        return (0);
    left = tests_get_left(i);
    if (!i->fns[entry](i->uds[entry], args, &result)) {
        tests_claim(i, entry, left);
        return (result);
    }
    i->refused = 1;
    return (0);
}

static inline void tests_take_memories(test_api_t *api,
    const backend_memory_import_t *memories, uint32_t count)
{
    uint32_t k = 0;

    while (k < count) {
        if (!strcmp(memories[k].field, BRIDGE_SHARED))
            api->shared_base = memories[k].memory->ptr;
        if (!strcmp(memories[k].field, BRIDGE_PRIVATE))
            api->private_base = memories[k].memory->ptr;
        k++;
    }
}

static inline bool tests_knows_header(const test_api_t *api,
    backend_err_t *err)
{
    uint32_t size = ((const bridge_header_t *)api->private_base)->size;

    if (size == sizeof(bridge_header_t) || size == BRIDGE_HEADER_SPLIT)
        return (true);
    snprintf(err->text, sizeof(err->text), "the header has %u bytes, and "
        "this backend knows %u and %u", size, BRIDGE_HEADER_SPLIT,
        (uint32_t)sizeof(bridge_header_t));
    return (false);
}

enum tests_life : uint32_t {
    TESTS_IMAGE,
    TESTS_INSTANCE,
    TESTS_MEMORY,
    TESTS_LIVES
};

uint32_t tests_live(enum tests_life kind, int32_t by);
void tests_demand(const backend_instance_t *i, enum backend_capability kind);
void tests_fill_api(test_api_t *api);

uint64_t tests_spawn(const test_api_t *api);
void tests_destroy(const test_api_t *api, uint64_t id);
void tests_attach(const test_api_t *api, uint64_t id, uint32_t slot,
    uint32_t ptr);
void tests_detach(const test_api_t *api, uint64_t id, uint32_t slot);
uint32_t tests_alloc(const test_api_t *api, uint32_t len);

void tests_trap(const test_api_t *api);
void tests_spend(const test_api_t *api, uint64_t units);
uint32_t tests_wait(const test_api_t *api, uint64_t nanos);
int tests_grow(const test_api_t *api, uint64_t bytes);
int tests_grow_elements(const test_api_t *api, uint64_t elements);

uint32_t tests_find(const test_api_t *api, uint32_t at);
uint32_t tests_queued(const test_api_t *api, uint32_t out, uint32_t len);
uint32_t tests_holders(const test_api_t *api, uint32_t at);

uint32_t tests_clone(const test_api_t *api, uint32_t at);

void tests_resize(const test_api_t *api, uint32_t at);
void tests_send(const test_api_t *api, uint32_t slot, uint32_t ptr);

#endif
