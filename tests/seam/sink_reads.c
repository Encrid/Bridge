/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "cases.h"

static struct {
    bool armed;
    uint32_t type;
    uint64_t id;
} heard;

static int read_one(host_t *h, const char *name)
{
    bridge_system_term_t pos = { heard.type, BRIDGE_READ, BRIDGE_AND, 0 };
    bridge_match_t q = { &pos, 1, 0 };
    int32_t v = 0;

    if (!strcmp(name, "bridge_read_value"))
        return (bridge_read_value(h->w, heard.id, heard.type,
            (bridge_buffer_t){ &v, sizeof(v) }));
    if (!strcmp(name, "bridge_match"))
        return (bridge_match(h->w, &q, nullptr, 0));
    return (bridge_system_on(h->w, 0));
}

static void hear_and_read(void *ud, const bridge_record_t *r)
{
    host_t *h = ud;
    const char *name = strchr(h->arg, ' ') + 1;

    host_print_record(nullptr, r);
    if (!heard.armed)
        return;
    heard.armed = false;
    printf("%s gave %d\n", name, read_one(h, name));
}

void test_set_reading(host_t *h)
{
    h->cfg.backend_count = 1;
    h->sink = hear_and_read;
    h->ud = h;
}

void test_read_in_sink(host_t *h)
{
    const char *name = strchr(h->arg, ' ') + 1;
    bool sink = !strncmp(h->arg, "sink ", 5);
    bridge_system_term_t pos;
    bridge_artifact_t a;

    heard.armed = false;
    h->cfg.budget.sparse_sets = 3;
    h->cfg.budget.direct_indexed = 1;
    if (host_open(h))
        return;
    test_state_module(&a, "test:chatty@0.1.0", "chatty");
    host_load(h, &a);
    host_state_guarded(&a, "match:matched@0.1.0", "matched");
    a.cfg.spawns = 8;
    host_load(h, &a);
    pos = test_term(h, "match:Pos", BRIDGE_AND);
    heard.type = pos.type;
    (void)bridge_match(h->w, &(bridge_match_t){ &pos, 1, 0 }, &heard.id, 1);
    heard.armed = sink;
    host_run_frames(h, 1);
    printf("the outer call ended\n");
    if (!sink)
        printf("%s gave %d\n", name, read_one(h, name));
    host_close(h);
}
