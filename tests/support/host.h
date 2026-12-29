/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef TEST_HOST_H
    #define TEST_HOST_H

    #include "bridge.h"
    #include "bridge_abi.h"

constexpr int64_t HOST_MS = 1'000'000;

constexpr int64_t HOST_TESTS_KEEPS = 1 << 4 | 1 << 6;

constexpr int64_t HOST_TESTS_KEEPS_ALL = 63 | 1 << 7 | 1 << 8;

constexpr int64_t HOST_TESTS_RESERVES = INT64_C(1) << 32;
constexpr int64_t HOST_TESTS_GRANULE = 65'536;

typedef struct host {
    const char *what;
    bridge_backend_t backends[2];
    const char *phases[2];
    bridge_config_t cfg;
    bridge_sink_fn_t sink;
    bridge_world_t *w;
} host_t;

void host_init(host_t *h);

/* No world has a backend of the 2 libraries open. */
bool host_is_alone(void);

void host_run_frames_unsaid(bridge_world_t *w, int count);

typedef struct {
    void (*run)(void *arg);
    void *arg;
    void *handle;
} host_thread_t;

uint32_t host_get_thread_id(void);

void host_thread_start(host_thread_t *t);
void host_thread_join(host_thread_t *t);
void host_wait_seconds(uint32_t seconds);

/* An entry of a test module by which its memory goes back: host_turn_library. */
typedef void (*host_turn_fn_t)(uint32_t slot, bool back);

bool host_is_library_loaded(const char *path);
void host_turn_library(const char *path, uint32_t slot, bool back);
void *host_hold_library(const char *path);
void host_drop_library(void *held);

void host_name_module(bridge_artifact_t *a, const char *file);
void host_state_plain(bridge_artifact_t *a, const char *identity,
    const char *path);

void host_state_guarded(bridge_artifact_t *a, const char *identity,
    const char *file);

#endif
