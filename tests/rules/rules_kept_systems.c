/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "rules_kept.h"
#include "rules_spoiled.h"

constexpr uint32_t SYSTEM_MOST = 16;
constexpr uint32_t WRONG_KINDS = 5;

static const char RULE[] = "a system breaks a rule of the systems";
static const char MANY[] = "a system matches more tables than [budget] "
    "tables";

/* Finds the word of each system in the section, and gives their count. */
static uint32_t find_systems(const uint32_t *v, uint64_t words, uint64_t *at)
{
    uint32_t n = 0;
    uint64_t i = 0;

    while (i + 6 <= words && n < SYSTEM_MOST) {
        at[n++] = i;
        i += 6ull + (v[i + 4] + 1u) / 2u * 2u;
    }
    return (n);
}

/* Gives 1 table to a system that matches none, and states the new lengths. */
static void put_table(rules_bytes_t *b, uint64_t head, uint32_t *system)
{
    uint8_t *end = (uint8_t *)(system + 6);
    const uint32_t table[2] = { 1, 0 };
    uint64_t len;

    memmove(end + 8, end, (size_t)(b->at + b->len - end));
    memcpy(end, table, sizeof(table));
    system[4] = 1;
    b->len += 8;
    memcpy(&len, b->at + head + 8, 8);
    len += 8;
    memcpy(b->at + head + 8, &len, 8);
    len = (uint64_t)b->len;
    memcpy(b->at + 24, &len, 8);
}

/* Breaks 1 fact of 1 system, and gives the text that its refusal has. */
static const char *break_one(rules_bytes_t *b, rules_rng_t *r, uint32_t kind,
    uint32_t tables)
{
    uint64_t at[SYSTEM_MOST];
    uint64_t head = 0;
    const uint64_t len = rules_section(*b, SPOIL_SYSTEMS, &head);
    uint32_t *v = (uint32_t *)(void *)(b->at + head + 16);
    const uint32_t n = find_systems(v, len / 4u, at);
    uint32_t *system = v + at[rules_below(r, n)];

    if (kind == 0)
        system[5] ^= 1u << (rules_below(r, 2) ? 0 : 2 + rules_below(r, 30));
    if (kind == 1)
        system[0] |= 1u << (2 + rules_below(r, 30));
    if (kind == 2)
        system[4] = tables + 2 + rules_below(r, 1000);
    if (kind < 3)
        return (kind == 2 ? MANY : RULE);
    for (uint32_t i = 0; i < n; i++)
        if (!v[at[i] + 4] && !v[at[i] + 5]) {
            if (kind == 3)
                put_table(b, head, v + at[i]);
            else
                v[at[i] + 5] = 2;
            return (RULE);
        }
    return (nullptr);
}

/*
** A system of an image that breaks a rule is refused with the text of that
** rule: a wrong flag, and a table or a flag for a system with no terms, never
** tell of [budget] tables. Only too many tables do.
*/
bool rules_systems(rules_try_t *t)
{
    static rules_world_t s;
    rules_rng_t r = { t->seed ^ 0xe7037ed1a0b428dbull };
    bool ok = !rules_open(&s, t->seed, RULES_SMALL)
        || kept_fail(t, "no world: %.300s", rules_last_say());
    const rules_bytes_t good = ok ? rules_take(s.h.w, -1) : (rules_bytes_t){};
    rules_bytes_t bad = { ok ? malloc((size_t)good.len + 8u) : nullptr, 0 };
    const char *want;

    for (uint32_t i = 0; ok && i < 8 * WRONG_KINDS; i++) {
        bad.len = good.len;
        memcpy(bad.at, good.at, (size_t)good.len);
        want = break_one(&bad, &r, i % WRONG_KINDS, s.h.cfg.budget.tables
            + s.h.cfg.budget.sparse_sets);
        rules_forget();
        if (!want || bridge_apply_image(s.h.w, bad.at, (uint64_t)bad.len)
            != 1 || !strstr(rules_last_say(), want))
            ok = kept_fail(t, "fault %u is not refused with '%s': %.300s",
                i % WRONG_KINDS, want ? want : "none", rules_last_say());
    }
    free(good.at);
    free(bad.at);
    if (s.h.w)
        rules_close(&s, t);
    return (ok);
}
