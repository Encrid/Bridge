/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>

#include "cases.h"

static void say_terms(host_t *h, uint32_t system)
{
    bridge_system_term_t terms[4];
    uint32_t after[4];
    int n = bridge_system_terms(h->w, system, terms, 4);
    int m = bridge_system_after(h->w, system, after, 4);

    for (int i = 0; i < n && i < 4; i++)
        printf(" term %u %u %u", terms[i].type, terms[i].access,
            terms[i].oper);
    for (int i = 0; i < m && i < 4; i++)
        printf(" after %u", after[i]);
    printf("\n");
}

static void say_bounds(host_t *h, int n)
{
    bridge_system_term_t term;
    uint32_t after;

    printf("counted systems %d, one row %d\n",
        bridge_list_systems(h->w, nullptr, 0),
        bridge_list_systems(h->w, &(bridge_system_row_t){}, 1));
    printf("counted terms %d, one term %d, no such system %d\n",
        bridge_system_terms(h->w, (uint32_t)n - 1, nullptr, 0),
        bridge_system_terms(h->w, (uint32_t)n - 1, &term, 1),
        bridge_system_terms(h->w, (uint32_t)n, &term, 1));
    printf("counted after %d, one after %d, no such system %d\n",
        bridge_system_after(h->w, (uint32_t)n - 1, nullptr, 0),
        bridge_system_after(h->w, (uint32_t)n - 1, &after, 1),
        bridge_system_after(h->w, (uint32_t)n, &after, 1));
}

void test_say_systems(host_t *h)
{
    bridge_system_row_t rows[8];
    int n = bridge_list_systems(h->w, rows, 8);

    printf("systems %d\n", n);
    for (int i = 0; i < n && i < 8; i++) {
        printf("system %d %s %s %s events %u terms %u level %u:", i,
            rows[i].identity, rows[i].name,
            rows[i].phase ? rows[i].phase : "(observer)", rows[i].events,
            rows[i].terms, rows[i].level);
        say_terms(h, (uint32_t)i);
    }
    if (n > 0)
        say_bounds(h, n);
}

void test_say_systems_two(host_t *h)
{
    bridge_artifact_t a;
    uint32_t after[4] = {};
    int n;

    if (bridge_set_order(h->w, (bridge_order_t[4]){
        { "shown:shown:empty", "shown:again:empty" },
        { "shown:shown:second", "shown:again:first" },
        { "shown:shown:first", "shown:again:second" },
        { "shown:shown:second", "shown:again:second" } }, 4))
        return;
    host_state_guarded(&a, "shown:again@0.1.0", "shown");
    a.cfg.spawns = 8;
    a.cfg.persistent = 256;
    host_load(h, &a);
    n = bridge_system_after(h->w, 7, after, 4);
    printf("systems %d, the last runs after %d: %u, into no room %d\n",
        bridge_list_systems(h->w, nullptr, 0), n, after[0],
        bridge_system_after(h->w, 7, after, 0));
}

void test_say_systems_kinds(host_t *h)
{
    bridge_artifact_t a;
    uint32_t after[4] = {};
    int n;

    if (bridge_set_order(h->w, (bridge_order_t[4]){
        { "shown:shown:empty", "shown:kinds:empty" },
        { "shown:shown:second", "shown:kinds:first" },
        { "shown:shown:first", "shown:kinds:second" },
        { "shown:shown:second", "shown:kinds:second" } }, 4))
        return;
    host_state_guarded(&a, "shown:kinds@0.1.0", "shown-kinds");
    a.cfg.spawns = 8;
    a.cfg.persistent = 256;
    host_load(h, &a);
    n = bridge_system_after(h->w, 7, after, 4);
    printf("the last runs after %d:", n);
    for (int i = 0; i < n && i < 4; i++)
        printf(" %u", after[i]);
    printf("\n");
}
