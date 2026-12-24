/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "cases.h"

static void load_settings(host_t *h, int64_t persistent)
{
    bridge_artifact_t a;

    test_state_configured(h, &a, "game:settings@0.1.0");
    a.cfg.persistent = persistent;
    host_load(h, &a);
}

void test_keep_two_shares(host_t *h)
{
    bridge_setting_t *path = &test_get_noted(h)->settings[5];
    bridge_artifact_t a;

    h->cfg.budget.persistent = 1024;
    if (host_open(h))
        return;
    test_state_guarded_minting(&a, "game:other@0.1.0", "settings");
    host_load(h, &a);
    load_settings(h, 128);
    host_unload(h, "game:settings@0.1.0");
    path->v.s = "a/path/that/is/longer/than/the/first/one.cfg";
    load_settings(h, 128);
    host_unload(h, "game:settings@0.1.0");
    load_settings(h, 128);
    host_unload(h, "game:settings@0.1.0");
    if (strcmp(h->arg, "kept"))
        host_unload(h, "game:other@0.1.0");
    load_settings(h, 1024);
    test_say_modules(h);
    host_close(h);
}

void test_keep_for_another(host_t *h)
{
    bridge_artifact_t a;

    h->cfg.budget.persistent = 1024;
    if (host_open(h))
        return;
    test_state_guarded_minting(&a, "game:other@0.1.0", "settings");
    host_load(h, &a);
    load_settings(h, 128);
    host_unload(h, "game:settings@0.1.0");
    test_state_configured(h, &a, "game:third@0.1.0");
    a.cfg.persistent = strtoll(h->arg, nullptr, 10);
    host_load(h, &a);
    test_say_modules(h);
    host_close(h);
}

void test_keep_text_refused(host_t *h)
{
    bridge_setting_t *s = test_get_noted(h)->settings;
    bridge_artifact_t a;

    h->cfg.budget.persistent = 1024;
    if (host_open(h))
        return;
    test_state_guarded_minting(&a, "game:other@0.1.0", "settings");
    host_load(h, &a);
    load_settings(h, 128);
    host_run_frames(h, 1);
    host_unload(h, "game:settings@0.1.0");
    s[5].v.s = "fresh/path.cfg";
    if (!strcmp(h->arg, "refused"))
        s[6].v.i = 300;
    load_settings(h, 128);
    host_run_frames(h, 1);
    host_close(h);
}

static void say_heap(host_t *h)
{
    bridge_budget_t used;
    uint64_t sum = 0;

    (void)bridge_usage(h->w, &used, nullptr);
    (void)bridge_checksum(h->w, &sum);
    printf("heap in use %lld, sum %llx\n", (long long)used.heap,
        (unsigned long long)sum);
}

/* Seeds a kept row 8 times with a text of some length, in 4096 bytes of heap. */
void test_keep_text_heap(host_t *h)
{
    static char text[8192];
    bridge_artifact_t a;

    h->cfg.budget.persistent = 1024;
    h->cfg.budget.heap = 4096;
    if (host_open(h))
        return;
    test_state_guarded_minting(&a, "game:other@0.1.0", "settings");
    host_load(h, &a);
    load_settings(h, 128);
    host_unload(h, "game:settings@0.1.0");
    say_heap(h);
    memset(text, 0, sizeof(text));
    memset(text, 'x', strtoull(h->arg, nullptr, 10));
    test_get_noted(h)->settings[5].v.s = text;
    for (int i = 0; i < 8; i++) {
        load_settings(h, 128);
        host_unload(h, "game:settings@0.1.0");
    }
    say_heap(h);
    (void)bridge_destroy(h->w);
    printf("alive\n");
}
