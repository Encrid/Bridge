/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "cases.h"

constexpr int64_t BEYOND = 1ll << 24;
constexpr int64_t PAST = 1ll << 32;

static const test_edit_t TEST_DEPLOYMENT_EDITS[] = {
    { "backends=0", offsetof(bridge_config_t, backend_count), 4, 0 },
    { "backends=1", offsetof(bridge_config_t, backend_count), 4, 1 },
    { "abi=0", offsetof(bridge_config_t, abi), 4, 0 },
    { "abi=this", offsetof(bridge_config_t, abi), 4, BRIDGE_HOST_ABI },
    { "abi=next", offsetof(bridge_config_t, abi), 4, BRIDGE_HOST_ABI + 1 },
    { "phases=0", offsetof(bridge_config_t, phase_count), 4, 0 },
    { "phases=1", offsetof(bridge_config_t, phase_count), 4, 1 },
    { "entities=0", offsetof(bridge_config_t, budget.entities), 8, 0 },
    { "entities=4096", offsetof(bridge_config_t, budget.entities), 8, 4096 },
    { "entities=past", offsetof(bridge_config_t, budget.entities), 8, PAST },
    { "tables=0", offsetof(bridge_config_t, budget.tables), 4, 0 },
    { "tables=64", offsetof(bridge_config_t, budget.tables), 4, 64 },
    { "types=0", offsetof(bridge_config_t, budget.types), 4, 0 },
    { "types=64", offsetof(bridge_config_t, budget.types), 4, 64 },
    { "systems=0", offsetof(bridge_config_t, budget.systems), 4, 0 },
    { "systems=128", offsetof(bridge_config_t, budget.systems), 4, 128 },
    { "terms=0", offsetof(bridge_config_t, budget.terms), 4, 0 },
    { "terms=8", offsetof(bridge_config_t, budget.terms), 4, 8 },
    { "modules=0", offsetof(bridge_config_t, budget.modules), 4, 0 },
    { "persistent=0", offsetof(bridge_config_t, budget.persistent), 8, 0 },
    { "persistent=4096", offsetof(bridge_config_t, budget.persistent), 8,
        4096 },
    { "persistent=4294967295", offsetof(bridge_config_t, budget.persistent), 8,
        UINT32_MAX },
    { "columns=0", offsetof(bridge_config_t, budget.columns), 8, 0 },
    { "columns=1048576", offsetof(bridge_config_t, budget.columns), 8,
        1048576 },
    { "direct_indexed=8", offsetof(bridge_config_t, budget.direct_indexed),
        8, 8 },
    { "sparse_sets=0", offsetof(bridge_config_t, budget.sparse_sets), 8, 0 },
    { "sparse_sets=-5", offsetof(bridge_config_t, budget.sparse_sets), 8,
        -5 },
    { "sparse_sets=beyond", offsetof(bridge_config_t, budget.sparse_sets),
        8, BEYOND },
    { "sparse_sets=past", offsetof(bridge_config_t, budget.sparse_sets),
        8, PAST },
    { "persistent=past", offsetof(bridge_config_t, budget.persistent), 8,
        PAST },
    { "columns=past", offsetof(bridge_config_t, budget.columns), 8, PAST },
    { "direct_indexed=0", offsetof(bridge_config_t, budget.direct_indexed),
        8, 0 },
    { "direct_indexed=no limit",
        offsetof(bridge_config_t, budget.direct_indexed), 8, BRIDGE_NO_LIMIT },
    { "direct_indexed=beyond",
        offsetof(bridge_config_t, budget.direct_indexed), 8, BEYOND },
    { "references=0", offsetof(bridge_config_t, budget.references), 8, 0 },
    { "references=8", offsetof(bridge_config_t, budget.references), 8, 8 },
    { "references=no limit",
        offsetof(bridge_config_t, budget.references), 8, BRIDGE_NO_LIMIT },
    { "heap=8", offsetof(bridge_config_t, budget.heap), 8, 8 },
    { "messages=0", offsetof(bridge_config_t, budget.messages), 8, 0 },
    { "messages=-5", offsetof(bridge_config_t, budget.messages), 8, -5 },
    { "heap=no limit",
        offsetof(bridge_config_t, budget.heap), 8, BRIDGE_NO_LIMIT },
    { "profile=0", offsetof(bridge_config_t, profile), 1, 0 },
    { "profile=3", offsetof(bridge_config_t, profile), 1, 3 },
    { "validate=0", offsetof(bridge_config_t, validate), 1, 0 },
    { "validate=3", offsetof(bridge_config_t, validate), 1, 3 },
    { "track_changes=0", offsetof(bridge_config_t, track_changes), 1, 0 },
    { "track_changes=3", offsetof(bridge_config_t, track_changes), 1, 3 },
    { "stack=0", offsetof(bridge_config_t, stack), 8, 0 },
    { "table_growth=0", offsetof(bridge_config_t, table_growth), 4, 0 },
    { "table_growth=99", offsetof(bridge_config_t, table_growth), 4, 99 },
    { "table_growth=100", offsetof(bridge_config_t, table_growth), 4, 100 },
    { "table_hash_fill=0", offsetof(bridge_config_t, table_hash_fill), 4, 0 },
    { "table_hash_fill=99", offsetof(bridge_config_t, table_hash_fill), 4,
        99 },
    { "table_hash_fill=100", offsetof(bridge_config_t, table_hash_fill), 4,
        100 },
    { "observer_passes=0", offsetof(bridge_config_t, observer_passes), 4, 0 },
    { "table_retry=0", offsetof(bridge_config_t, table_retry), 4, 0 },
    { "table_retry=99", offsetof(bridge_config_t, table_retry), 4, 99 },
    { "table_retry=100", offsetof(bridge_config_t, table_retry), 4, 100 },
    { "table_keep=0", offsetof(bridge_config_t, table_keep), 4, 0 },
    { "failure_gap=0", offsetof(bridge_config_t, failure_gap), 4, 0 },
    { "failure_gap=-1", offsetof(bridge_config_t, failure_gap), 4, -1 },
    { "clock_ud=1", offsetof(bridge_config_t, clock_ud), 8, 1 }
};

void test_put_key(void *key, size_t size, int64_t value)
{
    memcpy(key, &value, size);
}

const test_edit_t *test_find_edit(const test_edit_t *rows, const char *name)
{
    while (strcmp(rows->name, name))
        rows++;
    return (rows);
}

void test_edit_deployment(host_t *h)
{
    const test_edit_t *e = test_find_edit(TEST_DEPLOYMENT_EDITS, h->arg);

    test_put_key((char *)&h->cfg + e->at, e->size, e->value);
    host_open_only(h);
}

void test_edit_backend(host_t *h)
{
    if (!strcmp(h->arg, "name"))
        h->backends[1].name = nullptr;
    if (!strcmp(h->arg, "library"))
        h->backends[1].library = nullptr;
    if (!strcmp(h->arg, "twice"))
        h->backends[1].name = h->backends[0].name;
    if (!strcmp(h->arg, "hollow"))
        h->backends[1].library = BRIDGE_HOLLOW_PATH;
    if (!strcmp(h->arg, "refusing"))
        h->backends[1] = (bridge_backend_t){ "plain", BRIDGE_PLAIN_REFUSING_PATH };
    if (!strcmp(h->arg, "module"))
        h->backends[1].library = OK_PATH;
    if (!strcmp(h->arg, "copyless"))
        h->backends[0].library = BRIDGE_COPYLESS_PATH;
    if (!strcmp(h->arg, "untold"))
        h->backends[1] = (bridge_backend_t){ "plain", BRIDGE_TESTS_PATH };
    host_open_only(h);
}

void test_edit_phases(host_t *h)
{
    if (!strcmp(h->arg, "nameless"))
        h->phases[1] = nullptr;
    if (!strcmp(h->arg, "twice"))
        h->phases[1] = h->phases[0];
    if (!strcmp(h->arg, "empty"))
        h->phases[1] = "";
    host_open_only(h);
}
