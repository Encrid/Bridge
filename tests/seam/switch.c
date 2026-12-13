/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>

#include "cases.h"

static void state_switcher(bridge_artifact_t *a)
{
    host_state_guarded(a, "sw:switcher@0.1.0", "switcher");
    a->cfg.spawns = 4;
    a->cfg.reloadable = BRIDGE_TRUE;
    a->cfg.hot_reload = BRIDGE_TRUE;
}

static void reload_switcher(host_t *h)
{
    bridge_artifact_t a;

    state_switcher(&a);
    host_reload(h, &a);
}

static void step(host_t *h, const char *word)
{
    if (word[0] == 'f')
        host_run_frames(h, atoi(word + 1));
    else if (word[0] == '-' || word[0] == '+')
        test_switch_set(h, word + 1, word[0] == '+');
    else if (word[0] == '?')
        test_switch_on(h, word + 1);
    else if (word[0] == 'c')
        test_switch_calls(h, word + 1);
    else if (word[0] == 'r')
        reload_switcher(h);
    else if (word[0] == 'x')
        test_switch_past(h);
}

void test_switch(host_t *h)
{
    bridge_artifact_t a;
    const char *at = h->arg;
    char word[32];
    int used = 0;

    h->cfg.track_changes = BRIDGE_TRUE;
    h->cfg.profile = BRIDGE_TRUE;
    if (host_open(h))
        return;
    state_switcher(&a);
    host_load(h, &a);
    while (sscanf(at, "%31s%n", word, &used) == 1) {
        step(h, word);
        at += used;
    }
    host_close(h);
}
