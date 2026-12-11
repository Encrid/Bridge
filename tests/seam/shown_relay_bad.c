/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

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
    if (k == 7)
        b->len = 2;
}

static void relay_bent(host_t *h)
{
    old_t o;
    bridge_buffer_t was;
    int32_t out[2];
    bridge_relay_t r = { &was, 1, 8, VALUE, { out, 8 }, {} };

    for (int k = 0; k < 8; k++) {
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

static const char LONG[] = "shown:Pos{ int32_t x; int32_t y; "
    "int32_t a_field_whose_name_runs_0; int32_t a_field_whose_name_runs_1; "
    "int32_t a_field_whose_name_runs_2; int32_t a_field_whose_name_runs_3; "
    "int32_t a_field_whose_name_runs_4; int32_t a_field_whose_name_runs_5; "
    "int32_t a_field_whose_name_runs_6; int32_t a_field_whose_name_runs_7; }";

static void relay_long(host_t *h)
{
    static const int32_t many[10] = {};
    alignas(8) char room[sizeof(bridge_description_t) + sizeof(LONG)];
    bridge_description_t *d = (void *)room;
    char lost[400] = "";
    int32_t out[2];
    bridge_buffer_t was = { room, sizeof(room) };
    bridge_relay_t r = { &was, 1, 40, many, { out, 8 }, { lost, 400 } };
    int64_t n;

    memcpy(room + sizeof(*d), LONG, sizeof(LONG));
    *d = (bridge_description_t){ .declaration = { sizeof(*d), sizeof(*d),
        .name_len = 9, .kind = BRIDGE_STRUCT, .size = 40, .align = 4,
        .desc = sizeof(*d) + 9, .desc_len = sizeof(LONG) - 10 } };
    n = bridge_relay(h->w, &r);
    printf("a long loss: %lld, text of %zu\n", (long long)n, strlen(lost));
}

void test_say_relay_bad(host_t *h)
{
    relay_bent(h);
    relay_odd(h);
    relay_long(h);
}
