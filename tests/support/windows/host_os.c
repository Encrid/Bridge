/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <windows.h>

#include "host.h"

bool host_is_library_loaded(const char *path)
{
    char full[MAX_PATH];
    DWORD len = GetFullPathNameA(path, sizeof(full), full, nullptr);

    return (len && len < sizeof(full) && GetModuleHandleA(full));
}

/*
** A library that is loaded keeps its memory in the slot, or takes it back from
** there. No image holds the memory of a native module.
*/
void host_turn_library(const char *path, uint32_t slot, bool back)
{
    char full[MAX_PATH];
    DWORD len = GetFullPathNameA(path, sizeof(full), full, nullptr);
    HMODULE lib = len && len < sizeof(full) ? GetModuleHandleA(full) : nullptr;
    host_turn_fn_t turn = lib ? (host_turn_fn_t)(void *)GetProcAddress(lib,
        "bridge_test_turn") : nullptr;

    if (turn)
        turn(slot, back);
}

void *host_hold_library(const char *path)
{
    return ((void *)LoadLibraryA(path));
}

void host_drop_library(void *held)
{
    if (held)
        (void)FreeLibrary((HMODULE)held);
}

uint32_t host_get_thread_id(void)
{
    return ((uint32_t)GetCurrentThreadId());
}

void host_wait_seconds(uint32_t seconds)
{
    Sleep(1000 * seconds);
}

static DWORD WINAPI run_thread(LPVOID arg)
{
    host_thread_t *t = arg;

    t->run(t->arg);
    return (0);
}

void host_thread_start(host_thread_t *t)
{
    t->handle = CreateThread(nullptr, 0, run_thread, t, 0, nullptr);
}

void host_thread_join(host_thread_t *t)
{
    WaitForSingleObject(t->handle, INFINITE);
    CloseHandle(t->handle);
}
