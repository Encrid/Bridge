/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "shown_relay.h"

static const char BODY[] = "{ vec2_t at; team_t team; flags_t flags; "
    "float mass; }";

static const struct {
    const char *arg;
    const char *name;
    enum bridge_kind kind;
    uint32_t size;
    const char *desc;
} OLDS[] = {
    { "same", "game:team_t", BRIDGE_ENUM, 1,
        "uint8_t { RED, GREEN, BLUE }" },
    { "added", "game:team_t", BRIDGE_ENUM, 1, "uint8_t { RED, GREEN }" },
    { "renumbered", "game:team_t", BRIDGE_ENUM, 1,
        "uint8_t { RED, GREEN = 5, BLUE }" },
    { "narrower", "game:team_t", BRIDGE_ENUM, 2,
        "uint16_t { RED, GREEN, BLUE }" },
    { "wider", "game:flags_t", BRIDGE_BITMASK, 1,
        "uint8_t { SOLID = 1, HIDDEN = 2 }" }
};

static void relay_body(host_t *h)
{
    static const int32_t body[4] = { 1, 2, 3, 4 };
    old_t o[2];
    bridge_buffer_t was[2];

    for (size_t i = 0; i < sizeof(OLDS) / sizeof(*OLDS); i++) {
        if (strcmp(h->arg, OLDS[i].arg))
            continue;
        was[0] = test_make_old(&o[0], "game:Body", BRIDGE_STRUCT, 16, BODY);
        was[1] = test_make_old(&o[1], OLDS[i].name, OLDS[i].kind,
            OLDS[i].size, OLDS[i].desc);
        o[1].d.declaration.align = OLDS[i].size;
        test_say_one_relay(h, OLDS[i].arg, was, 2, body, 16);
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
