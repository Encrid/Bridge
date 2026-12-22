/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdlib.h>
#include <string.h>

#include "bridge_backend.h"
#include "cases.h"

static const struct {
    const char *name;
    int64_t lacks;
} KEPT[] = {
    { "no-side", BACKEND_SIDE_BY_SIDE }, { "no-copy", BACKEND_COPY },
    { "both", 0 },
};

static void keep_less(host_t *h, const char *name, bridge_setting_t *told)
{
    for (size_t i = 0; i < sizeof(KEPT) / sizeof(*KEPT); i++) {
        if (strcmp(name, KEPT[i].name))
            continue;
        memcpy(told, h->backends[0].settings, 4 * sizeof(*told));
        told[0].v.i &= ~KEPT[i].lacks;
        h->backends[0].settings = told;
    }
}

void test_split_header(host_t *h)
{
    bridge_artifact_t a;
    bridge_setting_t told[4];
    char name[32] = {};
    const char *gap = strchr(h->arg, ' ');
    size_t len = gap ? (size_t)(gap - h->arg) : 0;

    if (len >= sizeof(name))
        return;
    memcpy(name, h->arg, len);
    keep_less(h, name, told);
    if (host_open(h))
        return;
    if (!strcmp(name, "plain"))
        test_state_plain(&a, "laid:laid@0.1.0", "laid");
    else if (h->backends[0].settings == told)
        test_state_guarded(&a, "laid:laid@0.1.0", "laid");
    else
        test_state_guarded(&a, "laid:laid@0.1.0", name);
    a.cfg.split = (uint8_t)atoi(gap + 1);
    host_load(h, &a);
    host_run_frames(h, 1);
    host_close(h);
}
