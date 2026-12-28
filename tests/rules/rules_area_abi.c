/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "rules_word.h"

constexpr uint32_t ABI_KINDS = 64;

static const rules_entry_t RULES_ABI[] = {
    { "abi-fault", rules_abi_fault },
    { "word", rules_word }
};

static uint64_t abi_counts[ABI_KINDS][2];

uint32_t rules_area_abi(const rules_entry_t **rules)
{
    *rules = RULES_ABI;
    return (sizeof(RULES_ABI) / sizeof(*RULES_ABI));
}

/*
** Runs each place of 1 fault 2 times: with the fault, which must be
** refused with its text, and as its twin, which must load.
*/
static bool run_fault(abi_world_t *x, const abi_fault_t *f, uint32_t k,
    rules_try_t *t)
{
    rules_rng_t r = { t->seed * 0x9e3779b97f4a7c15ull + k + 1 };
    abi_plan_t p;
    char why[sizeof(t->why)];
    bool ok = true;

    for (uint32_t i = 0; ok && i < 2 * f->places; i++) {
        p = (abi_plan_t){ .persistent = BRIDGE_NONE, .spawns = BRIDGE_NONE };
        abi_base(&p, &r);
        f->make(&p, &r, i / 2, i % 2 == 0);
        if (p.where == ABI_AT_LOAD)
            abi_go_on(&p);
        ok = abi_try(x, &p, t);
        if (ok && p.where == ABI_AT_LOAD && abi_said(x, "went on"))
            ok = abi_say_fault(t, x, "a call after the refused one acted");
        abi_counts[k][i % 2] += ok;
        if (ok)
            continue;
        memcpy(why, t->why, sizeof(why));
        snprintf(t->why, sizeof(t->why), "%s, place %u, %s: %s", f->name,
            i / 2, i % 2 ? "twin" : "fault", why);
    }
    return (ok);
}

/* Each fault is refused, and each twin loads. A flag asks for 1 of them. */
static void say_reach(const abi_fault_t *f, uint32_t n, const char *flag)
{
    for (uint32_t k = 0; k < n && k < ABI_KINDS; k++)
        rules_need(f[k].name, flag && strcmp(flag, f[k].name) ? 1
            : abi_counts[k][0] < abi_counts[k][1] ? abi_counts[k][0]
            : abi_counts[k][1]);
}

/*
** Each call with exactly 1 fault of the table is refused with the text of
** that fault, the module makes no call after it, and the world keeps its state; its twin, the same call with
** that field valid, loads and works. The flag names 1 fault.
*/
bool rules_abi_fault(rules_try_t *t)
{
    static abi_world_t x;
    const abi_fault_t *f;
    uint32_t n = abi_faults(&f);
    uint32_t picked = 0;
    bool ok = !abi_open(&x, false);

    if (t->seed == t->first)
        memset(abi_counts, 0, sizeof(abi_counts));
    if (!ok)
        snprintf(t->why, sizeof(t->why), "no world: %.400s", x.heard);
    for (uint32_t k = 0; ok && k < n; k++)
        if (!t->flag || !strcmp(t->flag, f[k].name)) {
            picked++;
            ok = run_fault(&x, &f[k], k, t);
        }
    if (ok && !picked)
        snprintf(t->why, sizeof(t->why), "no fault '%s'", t->flag);
    abi_close(&x);
    say_reach(f, n, t->flag);
    return (ok && picked);
}
