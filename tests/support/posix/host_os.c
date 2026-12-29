/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <dlfcn.h>
#include <pthread.h>
#include <unistd.h>

#include "host.h"

bool host_is_library_loaded(const char *path)
{
    void *lib = dlopen(path, RTLD_NOLOAD | RTLD_NOW);

    if (lib)
        dlclose(lib);
    return (lib != nullptr);
}

/*
** A library that is loaded keeps its memory in the slot, or takes it back from
** there. No image holds the memory of a native module.
*/
void host_turn_library(const char *path, uint32_t slot, bool back)
{
    void *lib = dlopen(path, RTLD_NOLOAD | RTLD_NOW);
    host_turn_fn_t turn = lib ? (host_turn_fn_t)dlsym(lib,
        "bridge_test_turn") : nullptr;

    if (turn)
        turn(slot, back);
    if (lib)
        dlclose(lib);
}

void *host_hold_library(const char *path)
{
    return (dlopen(path, RTLD_NOW));
}

void host_drop_library(void *held)
{
    if (held)
        (void)dlclose(held);
}

uint32_t host_get_thread_id(void)
{
    return ((uint32_t)(uintptr_t)pthread_self());
}

void host_wait_seconds(uint32_t seconds)
{
    (void)sleep(seconds);
}

static void *run_thread(void *arg)
{
    host_thread_t *t = arg;

    t->run(t->arg);
    return (nullptr);
}

/* The handle is the thread itself, so a thread that nobody joins keeps no memory. */
static_assert(sizeof(pthread_t) == sizeof(void *));

void host_thread_start(host_thread_t *t)
{
    pthread_t thread;

    pthread_create(&thread, nullptr, run_thread, t);
    t->handle = (void *)thread;
}

void host_thread_join(host_thread_t *t)
{
    pthread_join((pthread_t)t->handle, nullptr);
}
