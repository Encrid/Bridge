/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdatomic.h>
#include <stdio.h>
#include <string.h>

#include "cases.h"

static char heard[256];
static atomic_uint heard_len;

static void hear_steps(void *ud, const bridge_trace_t *t)
{
    unsigned at = atomic_fetch_add(&heard_len, 1);
    char kind = t->barrier ? 'b' : 's';

    if (t->observer)
        kind = 'o';
    if (t->barrier && (t->name_len != 7 || memcmp(t->name, "barrier", 7)))
        kind = '?';
    if (ud)
        kind = '?';
    if (at < sizeof(heard) - 1)
        heard[at] = t->step == BRIDGE_TRACE_BEGIN ? (char)(kind - 32) : kind;
}

static void say_steps(const char *what, int frame)
{
    unsigned len = atomic_exchange(&heard_len, 0);

    if (len > sizeof(heard) - 1)
        len = sizeof(heard) - 1;
    printf("%s %d: %.*s|\n", what, frame, (int)len, heard);
}

static void write_one(host_t *h)
{
    bridge_edit_t e = { BRIDGE_EDIT_DESTROY, 0, 0, nullptr };

    printf("spawned %d\n", bridge_spawn(h->w, "alone:alone@0.1.0", &e.id, 1));
    printf("wrote %d\n", bridge_write(h->w, "alone:alone@0.1.0", &e, 1));
    say_steps("write", 1);
}

void test_trace_barriers(host_t *h)
{
    bool off = !strcmp(h->arg, "off");
    bridge_artifact_t a;

    atomic_store(&heard_len, 0);
    if (host_open(h))
        return;
    test_state_guarded(&a, "alone:alone@0.1.0", off ? "alone-shared" : h->arg);
    a.cfg.spawns = 4;
    host_load(h, &a);
    printf("set %d\n", bridge_set_trace(h->w, hear_steps, nullptr));
    if (off)
        printf("off %d\n", bridge_set_trace(h->w, nullptr, nullptr));
    for (int frame = 1; frame <= 4; frame++) {
        host_run_frames(h, 1);
        say_steps("frame", frame);
    }
    write_one(h);
    host_close(h);
}
