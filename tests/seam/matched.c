/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "cases.h"

bridge_system_term_t test_term(host_t *h, const char *name,
    enum bridge_oper oper)
{
    return ((bridge_system_term_t){ .type = test_find_type(h, name),
        .access = BRIDGE_READ, .oper = oper });
}

void test_say_match(host_t *h, const char *label,
    const bridge_system_term_t *terms, uint32_t count)
{
    uint64_t ids[8];
    bridge_match_t q = { terms, count, 0 };
    int n = bridge_match(h->w, &q, ids, 8);

    printf("%s %d:", label, n);
    for (int i = 0; i < n && i < 8; i++)
        printf(" %u", (uint32_t)ids[i]);
    printf("\n");
}

static void load_matched(host_t *h)
{
    bridge_artifact_t a;

    host_state_guarded(&a, "match:matched@0.1.0", "matched");
    a.cfg.spawns = 8;
    host_load(h, &a);
}

static const struct {
    const char *arg;
    void (*say)(host_t *h);
} SAYS[] = {
    { "tables", test_say_match_tables }, { "sparse", test_say_match_sparse },
    { "mixed", test_say_match_mixed }, { "room", test_say_match_room },
    { "refused", test_say_match_refused },
    { "tables-and", test_say_match_tables },
    { "sparse-void", test_say_match_sparse },
    { "mixed-not", test_say_match_mixed },
    { "room-two", test_say_match_room },
    { "refused-valid", test_say_match_refused },
    { "access", test_say_match_access },
    { "access-and", test_say_match_access },
    { "toggle", test_say_match_toggle },
    { "toggle-detached", test_say_match_toggle },
};

void test_matched(host_t *h)
{
    h->cfg.budget.sparse_sets = 3;
    h->cfg.budget.direct_indexed = 1;
    h->cfg.budget.terms = 4;
    if (host_open(h))
        return;
    load_matched(h);
    for (size_t i = 0; i < sizeof(SAYS) / sizeof(*SAYS); i++)
        if (!strcmp(h->arg, SAYS[i].arg))
            SAYS[i].say(h);
    host_close(h);
}
