/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "shown_relay.h"

static const char BODY[] = "{ vec2_t at; team_t team; flags_t flags; "
    "float mass; }";
static const char MOVED[] = "{ vec2_t at; flags_t flags; team_t team; "
    "float mass; }";

static const struct {
    const char *arg;
    const char *body;
    const char *name;
    enum bridge_kind kind;
    uint32_t size;
    const char *desc;
} OLDS[] = {
    { "same", BODY, "game:team_t", BRIDGE_ENUM, 1,
        "uint8_t { RED, GREEN, BLUE }" },
    { "same-moved", MOVED, "game:team_t", BRIDGE_ENUM, 1,
        "uint8_t { RED, GREEN, BLUE }" },
    { "added", BODY, "game:team_t", BRIDGE_ENUM, 1,
        "uint8_t { RED, GREEN }" },
    { "added-moved", MOVED, "game:team_t", BRIDGE_ENUM, 1,
        "uint8_t { RED, GREEN }" },
    { "renumbered", BODY, "game:team_t", BRIDGE_ENUM, 1,
        "uint8_t { RED, GREEN = 5, BLUE }" },
    { "dropped", BODY, "game:team_t", BRIDGE_ENUM, 1,
        "uint8_t { RED, GREEN, BLUE, GOLD }" },
    { "narrower", BODY, "game:team_t", BRIDGE_ENUM, 2,
        "uint16_t { RED, GREEN, BLUE }" },
    { "wider", BODY, "game:flags_t", BRIDGE_BITMASK, 1,
        "uint8_t { SOLID = 1, HIDDEN = 2 }" },
    { "undescribed", BODY, "game:team_t", BRIDGE_ENUM, 1,
        "uint8_t { RED, GREEN, BLUE }" },
    { "undescribed-team", BODY, "game:flags_t", BRIDGE_BITMASK, 2,
        "uint16_t { SOLID = 1, HIDDEN = 2 }" }
};

static uint32_t make_other(old_t *o, bridge_buffer_t *was, size_t i)
{
    bool team = !strcmp(OLDS[i].name, "game:team_t");

    if (!strncmp(OLDS[i].arg, "undescribed", 11))
        return (2);
    *was = team ? test_make_old(o, "game:flags_t", BRIDGE_BITMASK, 2,
        "uint16_t { SOLID = 1, HIDDEN = 2 }") : test_make_old(o,
        "game:team_t", BRIDGE_ENUM, 1, "uint8_t { RED, GREEN, BLUE }");
    o->d.declaration.align = o->d.declaration.size;
    return (3);
}

static void relay_body(host_t *h)
{
    static const int32_t body[4] = { 1, 2, 3, 4 };
    old_t o[3];
    bridge_buffer_t was[3];
    char label[16];
    uint32_t count;

    for (size_t i = 0; i < sizeof(OLDS) / sizeof(*OLDS); i++) {
        if (strcmp(h->arg, OLDS[i].arg))
            continue;
        was[0] = test_make_old(&o[0], "game:Body", BRIDGE_STRUCT, 16,
            OLDS[i].body);
        was[1] = test_make_old(&o[1], OLDS[i].name, OLDS[i].kind,
            OLDS[i].size, OLDS[i].desc);
        o[1].d.declaration.align = OLDS[i].size;
        count = make_other(&o[2], &was[2], i);
        snprintf(label, sizeof(label), "%.*s",
            (int)strcspn(OLDS[i].arg, "-"), OLDS[i].arg);
        test_say_one_relay(h, label, was, count, body, 16);
    }
}

void test_relay_held(host_t *h)
{
    bridge_artifact_t a;

    if (host_open(h))
        return;
    test_state_guarded(&a, "game:nested@0.1.0", "nested");
    host_load(h, &a);
    relay_body(h);
    host_close(h);
}
