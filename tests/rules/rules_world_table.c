/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "rules_area_world.h"

#define WORLD_AT(f) (uint32_t)offsetof(world_settings_t, f)
#define WORLD_SIZE(f) (uint32_t)sizeof(((world_settings_t *)0)->f)

constexpr uint32_t WORLD_BOOL = 1u << BRIDGE_BOOL;
constexpr uint32_t WORLD_INT = 1u << BRIDGE_INT;
constexpr uint32_t WORLD_FLOAT = 1u << BRIDGE_FLOAT;
constexpr uint32_t WORLD_STRING = 1u << BRIDGE_STRING;

const world_key_t WORLD_KEY[WORLD_KEYS] = {
    { "vsync", WORLD_BOOL, WORLD_SIZE(vsync), WORLD_AT(vsync), "a bool" },
    { "width", WORLD_INT, WORLD_SIZE(width), WORLD_AT(width), "an integer" },
    { "scale", WORLD_INT | WORLD_FLOAT, WORLD_SIZE(scale), WORLD_AT(scale),
        "a float" },
    { "mode", WORLD_INT | WORLD_STRING, WORLD_SIZE(mode), WORLD_AT(mode),
        "an enum" },
    { "title", WORLD_STRING, WORLD_SIZE(title), WORLD_AT(title),
        "an array, which only a list, or text into a char array, fills" },
    { "path", WORLD_STRING, WORLD_SIZE(path), WORLD_AT(path),
        "a struct, which only text into a bridge_text_t fills" },
    { "small", WORLD_INT, WORLD_SIZE(small), WORLD_AT(small), "an integer" },
    { "flags", WORLD_INT, WORLD_SIZE(flags), WORLD_AT(flags), "a bitmask" },
    { "ratio", WORLD_INT | WORLD_FLOAT, WORLD_SIZE(ratio), WORLD_AT(ratio),
        "a float" },
    { "big", WORLD_INT, WORLD_SIZE(big), WORLD_AT(big), "an integer" },
    { "letter", WORLD_STRING, WORLD_SIZE(letter), WORLD_AT(letter),
        "an array, which only a list, or text into a char array, fills" },
    { "lone", 0, WORLD_SIZE(lone), WORLD_AT(lone),
        "an array, which only a list, or text into a char array, fills" }
};

const char *const WORLD_KIND[WORLD_KINDS] = { "none", "valid", "taken",
    "unset", "undeclared", "table", "no_field", "misfit", "range", "beyond",
    "name", "long", "heap" };

const char *const WORLD_MODES[3] = { "OFF", "ON", "ADAPTIVE" };

void world_start(world_table_t *t, const char *identity)
{
    memset(t, 0, sizeof(*t));
    t->config = "game:Settings";
    t->file = "settings";
    t->identity = identity;
}

void world_make(world_run_t *a, world_table_t *t, uint32_t skip)
{
    world_start(t, WORLD_ME);
    world_fill(t, &a->r, skip, 2);
}

void world_fill(world_table_t *t, rules_rng_t *r, uint32_t skip, int alt)
{
    uint32_t order[WORLD_KEYS];
    uint32_t j;
    uint32_t keep;

    for (uint32_t i = 0; i < WORLD_KEYS; i++)
        order[i] = i;
    for (uint32_t i = WORLD_KEYS - 1; i > 0; i--) {
        j = rules_below(r, i + 1);
        keep = order[i];
        order[i] = order[j];
        order[j] = keep;
    }
    for (uint32_t i = 0; i < WORLD_KEYS; i++) {
        if (order[i] == skip || (alt == 2 && !rules_below(r, 2)))
            continue;
        world_put_value(t, order[i], r, alt == 2 ? (int)rules_below(r, 2)
            : alt);
    }
}

void world_insert(world_table_t *t, rules_rng_t *r, bridge_setting_t s)
{
    uint32_t at = rules_below(r, t->count + 1);

    memmove(&t->s[at + 1], &t->s[at], (t->count - at) * sizeof(s));
    t->s[at] = s;
    t->count++;
}

void world_put_text(char *at, rules_rng_t *r, uint32_t least, uint32_t most)
{
    uint32_t len = least + rules_below(r, most - least + 1);

    for (uint32_t i = 0; i < len; i++)
        at[i] = (char)('a' + rules_below(r, 26));
    at[len] = '\0';
}
