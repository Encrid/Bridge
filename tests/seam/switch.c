/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>

#include "cases.h"

static void state_switcher(bridge_artifact_t *a, const char *file)
{
    host_state_guarded(a, "sw:switcher@0.1.0", file);
    a->cfg.spawns = 4;
    a->cfg.reloadable = BRIDGE_TRUE;
    a->cfg.hot_reload = BRIDGE_TRUE;
}

static bool step_module(host_t *h, const char *word)
{
    static const char *const FILES[3] = { "switcher", "switcher-new",
        "switcher-fail" };
    bridge_artifact_t a;
    int which = (word[0] == 'R') + 2 * (word[0] == 'F');

    if (word[0] == 'u') {
        host_unload(h, "sw:switcher@0.1.0");
        return (true);
    }
    if (word[0] == 'l' || word[0] == 'r' || word[0] == 'R' || word[0] == 'F')
        state_switcher(&a, FILES[which]);
    if (word[0] == 'l')
        host_load(h, &a);
    else if (word[0] == 'r' || word[0] == 'R' || word[0] == 'F')
        host_reload(h, &a);
    return (word[0] == 'l' || word[0] == 'r' || word[0] == 'R'
        || word[0] == 'F');
}

static void step(host_t *h, const char *word)
{
    if (step_module(h, word))
        return;
    if (word[0] == 'f')
        host_run_frames(h, atoi(word + 1));
    else if (word[0] == '-' || word[0] == '+')
        test_switch_set(h, word + 1, word[0] == '+');
    else if (word[0] == '?')
        test_switch_on(h, word + 1);
    else if (word[0] == '@')
        printf("on place %d: %d\n", atoi(word + 1),
            bridge_system_on(h->w, (uint32_t)atoi(word + 1)));
    else if (word[0] == 'c')
        test_switch_calls(h, word + 1);
    else if (word[0] == 'x')
        test_switch_past(h, (uint32_t)atoi(word + 1));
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
    state_switcher(&a, at[0] == '2' ? "switcher-two" : "switcher");
    host_load(h, &a);
    while (sscanf(at, "%31s%n", word, &used) == 1) {
        step(h, word);
        at += used;
    }
    host_close(h);
}
