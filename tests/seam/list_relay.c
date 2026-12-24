/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "shown_relay.h"

static const char BAG2[] = "{ struct { bridge_items_t head; uint32_t "
    "items[2]; } items; bridge_text_t name; }";
static const char BAG4[] = "{ struct { bridge_items_t head; uint32_t "
    "items[4]; } items; bridge_text_t name; }";
static const char FLOATS[] = "{ struct { bridge_items_t head; float "
    "items[2]; } items; bridge_text_t name; }";
static const char SQUAD[] = "{ struct { bridge_items_t head; team_t "
    "items[2]; } teams; }";
static const char BODY[] = "{ vec2_t at; team_t team; flags_t flags; "
    "float mass; }";
static const char RENUMBERED[] = "uint8_t { RED, GREEN = 5, BLUE }";

static const struct {
    const char *arg;
    const char *file;
    const char *name;
    const char *desc;
    uint32_t value[8];
    uint32_t size;
    const char *team;
} CASES[] = {
    { "grow", "bag-room", "bag:Bag", BAG2, { 0, 2, 7, 9, 5, 6 }, 24, nullptr },
    { "shrink", "bag", "bag:Bag", BAG4, { 0, 3, 7, 9, 11, 0, 5, 6 }, 32,
        nullptr },
    { "past", "bag", "bag:Bag", BAG4, { 0, 5, 7, 9, 11, 0, 5, 6 }, 32,
        nullptr },
    { "placed", "bag", "bag:Bag", BAG2, { 16, 2, 7, 9, 5, 6 }, 24, nullptr },
    { "kind", "bag", "bag:Bag", FLOATS, { 0, 2, 7, 9, 5, 6 }, 24, nullptr },
    { "teams", "nested-squad", "game:Squad", SQUAD, { 0, 2, 0x0201 }, 12,
        RENUMBERED },
    { "teams-wide", "nested-squad", "game:Squad", SQUAD,
        { 0, 2, 0x00020001 }, 12, "uint16_t { RED, GREEN, BLUE }" },
    { "crew", "nested-squad", "game:Crew", "{ Body lead; }",
        { 1, 2, 3, 4 }, 16, RENUMBERED }
};

static void say_list(host_t *h, const bridge_buffer_t *was, uint32_t count,
    uint32_t i)
{
    uint32_t out[8] = { 99, 99, 99, 99, 99, 99, 99, 99 };
    bridge_relay_t r = { was, count, CASES[i].size, CASES[i].value,
        { out, sizeof(out) }, {} };
    int64_t n = bridge_relay(h->w, &r);

    printf("%.*s: %lld, out %u %u %u %u %u %u %u %u\n",
        (int)strcspn(CASES[i].arg, "-"), CASES[i].arg, (long long)n, out[0],
        out[1], out[2], out[3], out[4], out[5], out[6], out[7]);
}

static void relay_one(host_t *h, uint32_t i)
{
    old_t o[3];
    bridge_buffer_t was[3];
    uint32_t count = 1;
    const char *team = CASES[i].team;

    was[0] = test_make_old(&o[0], CASES[i].name, BRIDGE_STRUCT,
        CASES[i].size, CASES[i].desc);
    if (team) {
        was[count] = test_make_old(&o[count], "game:team_t", BRIDGE_ENUM,
            strncmp(team, "uint16", 6) ? 1 : 2, team);
        o[count].d.declaration.align = o[count].d.declaration.size;
        count++;
    }
    if (!strcmp(CASES[i].arg, "crew")) {
        was[count] = test_make_old(&o[count], "game:Body", BRIDGE_STRUCT, 16,
            BODY);
        count++;
    }
    say_list(h, was, count, i);
}

void test_relay_list(host_t *h)
{
    bridge_artifact_t a;
    uint32_t i = 0;

    while (i < sizeof(CASES) / sizeof(*CASES) && strcmp(h->arg, CASES[i].arg))
        i++;
    if (i == sizeof(CASES) / sizeof(*CASES) || host_open(h))
        return;
    test_state_guarded(&a, CASES[i].team ? "game:nested@0.1.0"
        : "bag:bag@0.1.0", CASES[i].file);
    host_load(h, &a);
    relay_one(h, i);
    host_close(h);
}
