/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "storage_test.h"

typedef struct {
    bridge_description_t d;
    char text[64];
} old_x_t;

static void relay_old(bridge_world_t *w, const char *what, const char *desc)
{
    static const uint16_t value[4] = { 5, 0, 7, 9 };
    old_x_t o = { .d.declaration = { sizeof(o.d), sizeof(o.d), .name_len = 4,
        .kind = BRIDGE_STRUCT, .size = 8, .align = 4,
        .desc = sizeof(o.d) + 4, .desc_len = (uint32_t)strlen(desc) } };
    bridge_buffer_t was = { &o, sizeof(o) };
    uint16_t out[16] = {};
    char lost[64] = "";
    bridge_relay_t r = { &was, 1, 8, value, { out, sizeof(out) },
        { lost, sizeof(lost) } };
    int64_t n;

    memcpy(o.text, "st:X", 4);
    memcpy(o.text + 4, desc, strlen(desc));
    n = bridge_relay(w, &r);
    printf("%s: %lld, a %u, bee %u, lost [%s]\n", what, (long long)n,
        out[0], out[2], lost);
}

enum storage_test_end storage_test_renamed(storage_test_t *t)
{
    bridge_artifact_t a = storage_test_state(LAYOUT22_PATH, 8, 1 << 20, 4096);

    if (bridge_load(t->w, &a))
        return (STORAGE_TEST_DONE);
    relay_old(t->w, "b, renamed bee", "{ uint32_t a; uint16_t b; }");
    relay_old(t->w, "b and bee both old",
        "{ uint32_t a; uint16_t b; uint16_t bee; }");
    return (STORAGE_TEST_DONE);
}
