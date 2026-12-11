/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "shown_relay.h"

bridge_buffer_t test_make_old(old_t *o, const char *name,
    enum bridge_kind kind, uint32_t size, const char *desc)
{
    uint32_t n = (uint32_t)strlen(name);
    uint32_t k = (uint32_t)strlen(desc);

    memset(o, 0, sizeof(*o));
    o->d.declaration = (bridge_declaration_t){
        .struct_size = sizeof(bridge_description_t), .name = sizeof(o->d),
        .name_len = n, .kind = kind, .size = size, .align = size ? 4 : 1,
        .desc = (uint32_t)sizeof(o->d) + n, .desc_len = k };
    memcpy(o->text, name, n);
    memcpy(o->text + n, desc, k);
    return ((bridge_buffer_t){ o, sizeof(o->d) + n + k });
}

void test_say_one_relay(host_t *h, const char *what,
    const bridge_buffer_t *was, uint32_t count, const int32_t *bytes,
    uint32_t len)
{
    int32_t out[4] = { -1, -1, -1, -1 };
    char lost[64] = "";
    bridge_relay_t r = { was, count, len, bytes, { out, sizeof(out) },
        { lost, sizeof(lost) } };
    int64_t n = bridge_relay(h->w, &r);

    printf("%s: %lld, out %d %d %d, lost [%s]\n", what, (long long)n,
        out[0], out[1], out[2], lost);
}

static void relay_right(host_t *h)
{
    static const int32_t pos[3] = { 20, 99, 10 };
    static const int32_t zone[3] = { 5, 2, 1 };
    static const int32_t one[1] = { 1 };
    old_t o[2];
    bridge_buffer_t was[2] = {
        test_make_old(&o[0], "shown:Pos", BRIDGE_STRUCT, 12,
            "{ int32_t y; int32_t w; int32_t x; }") };

    test_say_one_relay(h, "pos", was, 1, pos, 12);
    was[0] = test_make_old(&o[0], "shown:Zone", BRIDGE_STRUCT, 12,
        "{ int32_t r; Pos at; }");
    was[1] = test_make_old(&o[1], "shown:Pos", BRIDGE_STRUCT, 8,
        "{ int32_t y; int32_t x; }");
    test_say_one_relay(h, "zone with the old pos", was, 2, zone, 12);
    test_say_one_relay(h, "zone with the pos of now", was, 1, zone, 12);
    was[0] = test_make_old(&o[0], "shown:Zeal", BRIDGE_ENUM, 4,
        "int32_t { Calm, Keen }");
    test_say_one_relay(h, "zeal", was, 1, one, 4);
    was[0] = test_make_old(&o[0], "shown:Mark", BRIDGE_TAG, 0, "");
    test_say_one_relay(h, "mark", was, 1, one, 0);
}

void test_say_relay_sized(host_t *h)
{
    static const int32_t two[2] = { 7, 9 };
    bool larger = !strcmp(h->arg, "relay-larger");
    old_t o;
    bridge_buffer_t was = test_make_old(&o, "shown:Pos", BRIDGE_STRUCT, 8,
        "{ int32_t x; int32_t y; }");

    o.d.declaration.struct_size = larger ? sizeof(o.d) + 4 : 32;
    o.d.declaration.storage = (enum bridge_storage)99;
    o.d.field_count = 1000;
    o.d.constants = 1000;
    test_say_one_relay(h, larger ? "larger" : "smaller", &was, 1, two, 8);
}

void test_say_relay(host_t *h)
{
    relay_right(h);
    test_say_relay_wrong(h);
}
