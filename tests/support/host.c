/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "host.h"

static const bridge_setting_t HOST_KEEPS[4] = {
    { "capabilities", BRIDGE_INT, {}, { .i = HOST_TESTS_KEEPS } },
    { "reservation", BRIDGE_INT, {}, { .i = 0 } },
    { "guard", BRIDGE_INT, {}, { .i = 0 } },
    { "granule", BRIDGE_INT, {}, { .i = 0 } }
};

static const bridge_setting_t HOST_KEEPS_ALL[4] = {
    { "capabilities", BRIDGE_INT, {}, { .i = HOST_TESTS_KEEPS_ALL } },
    { "reservation", BRIDGE_INT, {}, { .i = HOST_TESTS_RESERVES } },
    { "guard", BRIDGE_INT, {}, { .i = HOST_TESTS_GRANULE } },
    { "granule", BRIDGE_INT, {}, { .i = HOST_TESTS_GRANULE } }
};

void host_init(host_t *h)
{
    bridge_budget_t budget = { .entities = 4096, .tables = 64, .types = 64,
        .systems = 128, .terms = 8, .modules = 8, .persistent = 4096,
        .columns = 1 << 20, .sparse_sets = BRIDGE_NONE,
        .direct_indexed = BRIDGE_NONE, .references = BRIDGE_NONE,
        .heap = 4096, .messages = 4096 };

    *h = (host_t){};
    h->backends[0] = (bridge_backend_t){ "guarded", BRIDGE_TESTS_ALL_PATH,
        HOST_KEEPS_ALL, 4 };
    h->backends[1] = (bridge_backend_t){ "plain", BRIDGE_TESTS_PATH, HOST_KEEPS, 4 };
    h->phases[0] = "update";
    h->phases[1] = "present";
    h->cfg = (bridge_config_t){ .abi = BRIDGE_HOST_ABI, .threads = 1,
        .profile = BRIDGE_FALSE, .validate = BRIDGE_FALSE,
        .track_changes = BRIDGE_FALSE, .observer_passes = 1,
        .stack = 1 << 20, .table_growth = 150, .table_hash_fill = 50,
        .table_retry = 50, .table_keep = 1, .failure_gap = BRIDGE_NONE };
    h->cfg.backends = h->backends;
    h->cfg.backend_count = 2;
    h->cfg.phases = h->phases;
    h->cfg.phase_count = 2;
    h->cfg.budget = budget;
}

static void ignore([[maybe_unused]] void *ud,
    [[maybe_unused]] const bridge_record_t *r)
{
}

bool host_is_alone(void)
{
    bridge_setting_t own[2][5];
    host_t h;

    host_init(&h);
    for (uint32_t i = 0; i < 2; i++) {
        own[i][0] = (bridge_setting_t){ "alone", BRIDGE_INT, {}, { .i = 1 } };
        memcpy(own[i] + 1, h.backends[i].settings, 4 * sizeof(**own));
        h.backends[i].settings = own[i];
        h.backends[i].setting_count = 5;
    }
    h.w = bridge_create(&h.cfg, ignore, nullptr);
    return (h.w && !bridge_destroy(h.w));
}
