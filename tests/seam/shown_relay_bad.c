/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>

#include "shown_relay.h"

static const int32_t VALUE[3] = { 1, 2, 3 };

static void bend(old_t *o, bridge_buffer_t *b, int k)
{
    bridge_declaration_t *d = &o->d.declaration;

    if (k == 0)
        d->name_len = 0;
    if (k == 1)
        d->name_len = 128;
    if (k == 2)
        d->kind = (enum bridge_kind)0;
    if (k == 3)
        d->kind = (enum bridge_kind)(BRIDGE_TAG + 1);
    if (k == 4)
        d->name = 1000;
    if (k == 5)
        d->desc = 1000;
    if (k == 6)
        b->at = nullptr;
}

static void relay_bent(host_t *h)
{
    old_t o;
    bridge_buffer_t was;
    int32_t out[2];
    bridge_relay_t r = { &was, 1, 8, VALUE, { out, 8 }, {} };

    for (int k = 0; k < 7; k++) {
        was = test_make_old(&o, "shown:Pos", BRIDGE_STRUCT, 8,
            "{ int32_t x; int32_t y; }");
        bend(&o, &was, k);
        printf("bent %d: %lld\n", k, (long long)bridge_relay(h->w, &r));
    }
}

static void relay_odd(host_t *h)
{
    old_t o[4];
    bridge_buffer_t was[4] = {
        test_make_old(&o[0], "shown:Pos", BRIDGE_STRUCT, 8,
            "{ int32_t x; int32_t y; }") };

    o[0].d.declaration.align = 8;
    test_say_one_relay(h, "another alignment", was, 1, VALUE, 8);
    was[0] = test_make_old(&o[0], "shown:Zeal", BRIDGE_STRUCT, 4,
        "{ int32_t v; }");
    test_say_one_relay(h, "a struct now an enum", was, 1, VALUE, 4);
    was[0] = test_make_old(&o[0], "shown:Zone", BRIDGE_STRUCT, 12,
        "{ int32_t r; Pos at; }");
    was[1] = test_make_old(&o[1], "other:Pos", BRIDGE_STRUCT, 4,
        "{ int32_t q; }");
    was[2] = test_make_old(&o[2], "shown:Pos", BRIDGE_STRUCT, 8,
        "{ int32_t y; int32_t x; }");
    was[3] = test_make_old(&o[3], "shown:Mark", BRIDGE_TAG, 0, "");
    test_say_one_relay(h, "zone among four", was, 4, VALUE, 12);
}

void test_say_relay_bad(host_t *h)
{
    relay_bent(h);
    relay_odd(h);
}
