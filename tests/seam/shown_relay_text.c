/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "shown_relay.h"

void test_say_relay_text(host_t *h)
{
    static const bridge_text_t text = { 0, 2 };
    uint8_t out[sizeof(bridge_text_t) + 1];
    old_t o;
    bridge_buffer_t was = test_make_old(&o, "shown:Label", BRIDGE_STRUCT,
        sizeof(text), "{ bridge_text_t text; }");
    bridge_relay_t r = { &was, 1, sizeof(text), &text,
        { out, sizeof(bridge_text_t) }, {} };
    int64_t n;
    bridge_text_t got;
    size_t past = strcmp(h->arg, "relay-text-inside") ? sizeof(bridge_text_t)
        : sizeof(bridge_text_t) - 8;

    memset(out, 0xAB, sizeof(out));
    n = bridge_relay(h->w, &r);
    memcpy(&got, out, sizeof(got));
    printf("label: %lld, len %u, the byte past the room %s\n", (long long)n,
        got.len, out[past] == 0xAB ? "kept" : "written");
}
