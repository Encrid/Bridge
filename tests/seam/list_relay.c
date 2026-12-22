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
static const char SQUAD[] = "{ struct { bridge_items_t head; team_t "
    "items[2]; } teams; }";

static const struct {
    const char *arg;
    const char *file;
    const char *desc;
    uint32_t value[8];
    uint32_t size;
    const char *team;
} CASES[] = {
    { "grow", "bag-room", BAG2, { 0, 2, 7, 9, 5, 6 }, 24, nullptr },
    { "grow-one", "bag-room", BAG2, { 0, 1, 7, 9, 5, 6 }, 24, nullptr },
    { "shrink", "bag", BAG4, { 0, 3, 7, 9, 11, 0, 5, 6 }, 32, nullptr },
    { "shrink-fits", "bag", BAG4, { 0, 2, 7, 9, 11, 0, 5, 6 }, 32, nullptr },
    { "teams-same", "nested-squad", SQUAD, { 0, 2, 0x0201 }, 12,
        "uint8_t { RED, GREEN, BLUE }" },
    { "teams-renumbered", "nested-squad", SQUAD, { 0, 2, 0x0201 }, 12,
        "uint8_t { RED, GREEN = 5, BLUE }" },
    { "teams-wide", "nested-squad", SQUAD, { 0, 2, 0x00020001 }, 12,
        "uint16_t { RED, GREEN, BLUE }" }
};

static void say_list(host_t *h, const char *label, const bridge_buffer_t *was,
    uint32_t i)
{
    uint32_t out[8] = { 99, 99, 99, 99, 99, 99, 99, 99 };
    bridge_relay_t r = { was, CASES[i].team ? 2 : 1, CASES[i].size,
        CASES[i].value, { out, sizeof(out) }, {} };
    int64_t n = bridge_relay(h->w, &r);

    printf("%s: %lld, out %u %u %u %u %u %u %u %u\n", label, (long long)n,
        out[0], out[1], out[2], out[3], out[4], out[5], out[6], out[7]);
}

static void relay_one(host_t *h, uint32_t i)
{
    old_t o[2];
    bridge_buffer_t was[2];
    char label[16];
    bool bag = CASES[i].team == nullptr;

    was[0] = test_make_old(&o[0], bag ? "bag:Bag" : "game:Squad",
        BRIDGE_STRUCT, CASES[i].size, CASES[i].desc);
    if (!bag) {
        was[1] = test_make_old(&o[1], "game:team_t", BRIDGE_ENUM,
            strncmp(CASES[i].team, "uint16", 6) ? 1 : 2, CASES[i].team);
        o[1].d.declaration.align = o[1].d.declaration.size;
    }
    snprintf(label, sizeof(label), "%.*s", (int)strcspn(CASES[i].arg, "-"),
        CASES[i].arg);
    say_list(h, label, was, i);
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
