/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef TEST_RULES_BACKED_H
    #define TEST_RULES_BACKED_H

    #include "rules_kept.h"

/*
** The rule of the backends: a seed draws the library, the settings and the
** abilities of a backend, and the demands of modules on it. A backend that
** the host cannot use refuses the world, and a demand that the backend
** cannot keep refuses the module. Each refusal has 1 text, by *A backend*
** and *bridge_module_config_t* of docs/extern/bridge.h.md.
**
** 2 flags hold the library as a world with a fault would: refused_open that of a
** refused backend, and ended_open that of a world that ended.
*/
constexpr uint32_t BACKED_KINDS = 4;
constexpr uint32_t BACKED_LIBRARIES = 6;
constexpr uint32_t BACKED_MODULE = 2;
constexpr uint32_t BACKED_TRIES = 24;
constexpr uint32_t BACKED_SETTINGS = 5;
constexpr uint32_t BACKED_ITEMS = 4;
constexpr uint32_t BACKED_PATH = 40'000;
constexpr uint32_t BACKED_RELOAD = 1 << 4;
constexpr uint32_t BACKED_SIDE = 1 << 5;
constexpr uint32_t BACKED_UNLOAD = 1 << 6;
constexpr uint32_t BACKED_COPY = 1 << 8;

typedef struct {
    host_t h;
    rules_rng_t r;
    bridge_setting_t settings[BACKED_SETTINGS];
    bridge_setting_t can[4];
    bridge_setting_list_t lists[BACKED_SETTINGS];
    bridge_value_t items[BACKED_SETTINGS][BACKED_ITEMS];
    char texts[BACKED_SETTINGS][2][80];
    char path[BACKED_PATH + 1];
    char says[512];
    uint32_t count;
    bool deaf;
    bool holds;
    bool leaves;
} backed_t;

void backed_draw_path(backed_t *b);
void backed_draw_settings(backed_t *b, char *text, size_t room);
uint32_t backed_draw_capabilities(backed_t *b);
bool backed_try_bytes(backed_t *b, plan_world_t *w, const plan_t *p,
    rules_try_t *t);
bool backed_try_modules(backed_t *b, uint32_t can, rules_try_t *t);

#endif
