/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "cases.h"

static const bridge_order_t FIRST_SAYS_FIRST = {
    "chat:first:say",
    "chat:second:say"
};

static const bridge_order_t SECOND_SAYS_FIRST = {
    "chat:second:say",
    "chat:first:say"
};

static void load_chat(host_t *h, const char *identity, const char *file)
{
    bridge_artifact_t a;

    test_state_guarded(&a, identity, file);
    host_load(h, &a);
}

void test_hold_chat(host_t *h)
{
    bool turned = !strcmp(h->arg, "turned");

    h->cfg.order = turned ? &SECOND_SAYS_FIRST : &FIRST_SAYS_FIRST;
    h->cfg.order_count = 1;
    if (host_open(h))
        return;
    load_chat(h, "chat:first@0.1.0", "chat");
    load_chat(h, "chat:second@0.1.0", "chat-second");
    host_run_frames(h, 2);
    host_unload(h, "chat:first@0.1.0");
    host_unload(h, "chat:second@0.1.0");
    host_close(h);
}
