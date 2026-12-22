/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "cases.h"

static const char ME[] = "shown:shown@0.1.0";
static const char *const NAMES[5] = { "shown:Pos", "shown:Lit", "shown:Mark",
    "shown:Near", "shown:Cell" };

static int write_all(host_t *h, uint64_t id, const bool *on, bool bare)
{
    static const int32_t pos[2] = { 11, 12 };
    static const int32_t v[3] = { 5, 7, 9 };
    bridge_edit_t e[6] = {
        { BRIDGE_EDIT_ATTACH, test_find_type(h, NAMES[0]), id, pos },
        { BRIDGE_EDIT_ATTACH, test_find_type(h, NAMES[1]), id, v },
        { BRIDGE_EDIT_ATTACH, test_find_type(h, NAMES[2]), id, nullptr },
        { BRIDGE_EDIT_ATTACH, test_find_type(h, NAMES[3]), id, v + 1 },
        { BRIDGE_EDIT_ATTACH, test_find_type(h, NAMES[4]), id, v + 2 },
        { BRIDGE_EDIT_TOGGLE, test_find_type(h, NAMES[1]), id, on } };

    return (bridge_write(h->w, ME, e, bare ? 1 : 6));
}

static uint64_t make(host_t *h)
{
    static const bool yes = true;
    bool on = !strcmp(h->arg, "value-all") || !strcmp(h->arg, "value-short");
    uint64_t id = 0;
    bridge_edit_t then = { BRIDGE_EDIT_TOGGLE, test_find_type(h, NAMES[1]),
        0, &yes };

    if (bridge_spawn(h->w, ME, &id, 1))
        return (0);
    printf("made %d\n", write_all(h, id, &on, !strcmp(h->arg, "value-bare")));
    then.id = id;
    if (!strcmp(h->arg, "value-dead"))
        then = (bridge_edit_t){ BRIDGE_EDIT_DESTROY, 0, id, nullptr };
    if (!strcmp(h->arg, "value-on") || !strcmp(h->arg, "value-dead"))
        printf("then %d\n", bridge_write(h->w, ME, &then, 1));
    return (id);
}

static void say_reads(host_t *h, uint64_t id)
{
    uint64_t len = strcmp(h->arg, "value-short") ? 8 : 4;
    int32_t v[2];
    int n;

    for (int i = 0; i < 5; i++) {
        v[0] = 99;
        v[1] = 99;
        n = bridge_read_value(h->w, id, test_find_type(h, NAMES[i]),
            (bridge_buffer_t){ v, len });
        printf("%s %d %d %d\n", NAMES[i] + 6, n, v[0], v[1]);
    }
}

static void say_edges(host_t *h, uint64_t id)
{
    uint32_t pos = test_find_type(h, NAMES[0]);

    printf("old generation %d, bare %d\n", bridge_read_value(h->w,
        id ^ (1ull << 32), pos, (bridge_buffer_t){}),
        bridge_read_value(h->w, id, pos, (bridge_buffer_t){}));
}

static const struct {
    const char *arg;
    int id;
    const char *type;
    uint64_t len;
} CALLS[] = {
    { "value-id0-pos", 0, "shown:Pos", 0 },
    { "value-id-pos", 1, "shown:Pos", 0 },
    { "value-id0-world", 0, "shown:World", 4 },
    { "value-id-world", 1, "shown:World", 4 },
    { "value-past", 1, nullptr, 0 },
    { "value-dead-short", 2, "shown:Pos", 4 },
    { "value-dead-long", 2, "shown:Pos", 8 },
};

void test_say_value_call(host_t *h)
{
    uint64_t made = make(h);
    uint64_t id[3] = { 0, made, made ^ (1ull << 32) };
    int32_t v[2] = { 99, 99 };
    uint32_t type;
    int n;

    for (size_t i = 0; i < sizeof(CALLS) / sizeof(*CALLS); i++) {
        if (strcmp(h->arg, CALLS[i].arg))
            continue;
        type = CALLS[i].type ? test_find_type(h, CALLS[i].type) : 999;
        n = bridge_read_value(h->w, id[CALLS[i].id], type,
            (bridge_buffer_t){ CALLS[i].len ? v : nullptr, CALLS[i].len });
        printf("read %d %d\n", n, v[0]);
    }
}

void test_say_value(host_t *h)
{
    uint64_t id = make(h);

    say_reads(h, id);
    say_edges(h, id);
}
