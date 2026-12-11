/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>

#include "shown_relay.h"

static const int32_t VALUE[3] = { 1, 2, 3 };

static void relay_one(host_t *h, const char *what, const char *name,
    enum bridge_kind kind, uint32_t size, const char *desc)
{
    old_t o;
    bridge_buffer_t was = test_make_old(&o, name, kind, size, desc);

    test_say_one_relay(h, what, &was, 1, VALUE, size);
}

static void relay_layouts(host_t *h)
{
    relay_one(h, "no such type", "shown:Gone", BRIDGE_STRUCT, 4,
        "{ int32_t x; }");
    relay_one(h, "no colon", "Pos", BRIDGE_STRUCT, 4, "{ int32_t x; }");
    relay_one(h, "another kind", "shown:Pos", BRIDGE_ENUM, 4,
        "int32_t { A }");
    relay_one(h, "another field type", "shown:Pos", BRIDGE_STRUCT, 8,
        "{ float x; int32_t y; }");
    relay_one(h, "no descriptor", "shown:Pos", BRIDGE_STRUCT, 8,
        "{ int32_t x }");
    relay_one(h, "another size", "shown:Pos", BRIDGE_STRUCT, 12,
        "{ int32_t x; int32_t y; }");
    relay_one(h, "holds itself", "shown:Zone", BRIDGE_STRUCT, 4,
        "{ Zone z; }");
    relay_one(h, "another constant", "shown:Zeal", BRIDGE_ENUM, 4,
        "int32_t { Keen, Calm }");
}

static void relay_rooms(host_t *h)
{
    old_t o;
    bridge_buffer_t was = test_make_old(&o, "shown:Pos", BRIDGE_STRUCT, 12,
        "{ int32_t x; int32_t y; int32_t w; }");
    int32_t out[2];
    bridge_relay_t r = { &was, 1, 12, VALUE, { out, 8 }, { out, 2 } };

    printf("short loss room %lld, ", (long long)bridge_relay(h->w, &r));
    r.lost = (bridge_buffer_t){ nullptr, 64 };
    printf("no loss room %lld, ", (long long)bridge_relay(h->w, &r));
    r.out.len = 4;
    printf("short room %lld, ", (long long)bridge_relay(h->w, &r));
    r.len = 8;
    printf("short value %lld\n", (long long)bridge_relay(h->w, &r));
}

static void relay_nulls(host_t *h)
{
    old_t o;
    bridge_buffer_t was = test_make_old(&o, "shown:Pos", BRIDGE_STRUCT, 8,
        "{ int32_t x; int32_t y; }");
    int32_t out[2];
    bridge_relay_t r = { &was, 1, 8, nullptr, { out, 8 }, {} };

    printf("no value %lld, ", (long long)bridge_relay(h->w, &r));
    r.bytes = VALUE;
    r.out.at = nullptr;
    printf("no room %lld, ", (long long)bridge_relay(h->w, &r));
    r.was_count = 0;
    printf("no description %lld, ", (long long)bridge_relay(h->w, &r));
    r.was = nullptr;
    printf("no list %lld, ", (long long)bridge_relay(h->w, &r));
    was.len = 8;
    r = (bridge_relay_t){ &was, 1, 8, VALUE, { out, 8 }, {} };
    printf("short description %lld, null %lld\n",
        (long long)bridge_relay(h->w, &r),
        (long long)bridge_relay(h->w, nullptr));
}

void test_say_relay_wrong(host_t *h)
{
    relay_layouts(h);
    relay_rooms(h);
    relay_nulls(h);
}
