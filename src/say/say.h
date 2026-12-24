/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef BRIDGE_SRC_SAY_H
    #define BRIDGE_SRC_SAY_H

    #include "inside.h"

typedef struct {
    const module_t *m;
    const bridge_system_t *s;
    uint8_t level;
} say_t;

typedef struct {
    say_t about;
    say_gap_t *gap;
    uint64_t amount;
    uint64_t at;
} say_held_t;

void say_send(bridge_world_t *w, const bridge_record_t *r);

[[gnu::format(printf, 2, 3)]] void say_error(bridge_world_t *w,
    const char *format, ...);

[[gnu::format(printf, 3, 4)]] void say_about(bridge_world_t *w,
    const say_t *about, const char *format, ...);

[[gnu::format(printf, 3, 4)]] void say_gapped(bridge_world_t *w,
    const say_held_t *held, const char *format, ...);

[[gnu::format(printf, 3, 4)]] void say_flushed(bridge_world_t *w,
    const say_held_t *held, const char *format, ...);

void say_flush_module(bridge_world_t *w, module_t *m);

[[nodiscard]] char *copy_text(const char *s, size_t n);

[[nodiscard]] int bridge_lacks(bridge_world_t *w, const void *got,
    const char *what);

#endif
