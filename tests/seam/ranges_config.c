/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "cases.h"

static char test_long_module[140];

static const struct {
    const char *arg;
    bridge_range_t one;
    bridge_range_t two;
} RANGES[] = {
    { "zero", { nullptr, 0, 4 }, { nullptr, 10, 2 } },
    { "empty", { nullptr, 10, 0 }, { nullptr, 20, 2 } },
    { "all", { nullptr, 1, 4096 }, { nullptr, 20, 2 } },
    { "past", { nullptr, 4094, 4 }, { nullptr, 20, 2 } },
    { "bare", { "game", 10, 2 }, { nullptr, 20, 2 } },
    { "open", { ":x", 10, 2 }, { nullptr, 20, 2 } },
    { "end", { "game:", 10, 2 }, { nullptr, 20, 2 } },
    { "three", { "game:a:b", 10, 2 }, { nullptr, 20, 2 } },
    { "version", { "game:a@0.1.0", 10, 2 }, { nullptr, 20, 2 } },
    { "long", { test_long_module, 10, 2 }, { nullptr, 20, 2 } },
    { "twice", { "game:a", 20, 2 }, { "game:a", 10, 2 } },
    { "twiceup", { "game:a", 10, 2 }, { "game:a", 20, 2 } },
    { "overlap", { nullptr, 12, 4 }, { "game:a", 10, 3 } },
    { "overlapup", { nullptr, 10, 3 }, { "game:a", 12, 4 } },
    { "taken", { "game:a", 4095, 1 }, { "game:b", 1, 4 } },
};

void test_ranges_refused(host_t *h)
{
    bridge_range_t two[2] = {};

    memset(test_long_module, 'o', sizeof(test_long_module) - 1);
    memcpy(test_long_module, "game:", 5);
    for (size_t i = 0; i < sizeof(RANGES) / sizeof(*RANGES); i++)
        if (!strcmp(h->arg, RANGES[i].arg)) {
            two[0] = RANGES[i].one;
            two[1] = RANGES[i].two;
        }
    h->cfg.ranges = strcmp(h->arg, "nolist") ? two : nullptr;
    h->cfg.range_count = 2;
    if (host_open(h))
        return;
    printf("created\n");
    host_close(h);
}
