/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef TEST_RULES_POSED_H
    #define TEST_RULES_POSED_H

    #include "rules_kept.h"

/*
** The rule of the config of a module: a seed draws a config that is good, at
** a limit 1 time in 2, and then 1 fault of it. The load, or the reload of the
** module, says the text of that fault, and the world keeps its modules. With
** no fault, it works: docs/extern/bridge.h.md, *A module refused*. Each seed
** takes each fault 1 time, and 16 seeds in a row take each bad number of each
** field.
*/
constexpr uint32_t POSED_SETTINGS = 5;
constexpr uint32_t POSED_ITEMS = 4;
constexpr uint32_t POSED_SHORT = 40;
constexpr uint32_t POSED_KEY = 120;
constexpr uint32_t POSED_LONG = 6000;

/* A load, or a reload; a load with no module; a load beside the module. */
enum posed_mode : uint32_t {
    POSED_ANY,
    POSED_ALONE,
    POSED_BESIDE
};

typedef struct {
    host_t h;
    rules_rng_t r;
    uint32_t seed;
    uint32_t turns[2];
    bridge_artifact_t a;
    bridge_setting_t s[POSED_SETTINGS];
    bridge_setting_list_t l[POSED_SETTINGS];
    bridge_value_t items[POSED_SETTINGS][POSED_ITEMS];
    char key[POSED_SETTINGS][POSED_KEY];
    char text[POSED_SETTINGS][POSED_ITEMS][POSED_SHORT];
    char big[POSED_LONG];
    char id[BRIDGE_IDENTITY_MOST + 80];
    char has[BRIDGE_IDENTITY_MOST + 1];
    char says[PLAN_LINE];
    bool loaded;
    bool deaf;
} posed_t;

typedef struct {
    void (*spoil)(posed_t *p);
    enum posed_mode mode;
} posed_fault_t;

void posed_draw_settings(posed_t *p);
void posed_size_scratch(posed_t *p);
void posed_say(posed_t *p, const char *format, ...);
uint32_t posed_config_faults(const posed_fault_t **faults);
uint32_t posed_number_faults(const posed_fault_t **faults);
uint32_t posed_setting_faults(const posed_fault_t **faults);

bool rules_posed(rules_try_t *t);

#endif
