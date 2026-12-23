/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "rules.h"

static const char ME[] = "shown:shown@0.1.0";

enum { WRITE_NO_LIST, WRITE_BAD_TYPE, WRITE_TAG_VALUE, WRITE_KINDS };

static const char *const KINDS[WRITE_KINDS] = { "no list", "an unknown type",
    "a value of a tag" };
static const char *const TEXTS[WRITE_KINDS] = { "it gives no list",
    "which it did not declare", "is a tag, and is handed a value" };

/* Writes 0 to 3 good edits and then 1 bad one: gives what the call gave. */
static int write_bad(const rules_world_t *s, rules_rng_t *r, uint32_t kind)
{
    static const int32_t v[3] = { 1, 2, 3 };
    bridge_edit_t e[4];
    uint32_t n = rules_below(r, 4);

    for (uint32_t i = 0; i < n; i++)
        e[i] = (bridge_edit_t){ BRIDGE_EDIT_ATTACH, s->types[RULES_POS],
            s->ids[rules_below(r, s->count)], v };
    e[n] = (bridge_edit_t){ BRIDGE_EDIT_ATTACH, kind == WRITE_BAD_TYPE
        ? 100000 + rules_below(r, 9) : s->types[RULES_MARK],
        s->ids[rules_below(r, s->count)], v };
    rules_forget();
    return (bridge_write(s->h.w, ME, kind ? e : nullptr, n + 1));
}

static bool judge(rules_world_t *s, rules_rng_t *r, uint32_t kind,
    rules_try_t *t)
{
    rules_bytes_t was = rules_take(s->h.w, -1);
    int got = write_bad(s, r, kind);
    rules_bytes_t now = rules_take(s->h.w, -1);

    if (got != 1 || !strstr(rules_last_say(), TEXTS[kind]))
        snprintf(t->why, sizeof(t->why), "%s: the write gave %d and said "
            "'%s'", KINDS[kind], got, rules_last_say());
    else
        (void)rules_same(was, now, t, KINDS[kind]);
    free(was.at);
    free(now.at);
    return (!t->why[0]);
}

/*
** A refused write writes nothing: the image is the same, byte by byte, also
** when good edits come before the bad one. docs/extern/bridge.h.md,
** bridge_write.
*/
static bool rules_write(rules_try_t *t)
{
    static rules_world_t s;
    rules_rng_t r = { t->seed ^ 0x1f83d9abfb41bd6bull };
    uint32_t seen[WRITE_KINDS] = {};
    bool ok = !rules_open(&s, t->seed, RULES_SMALL);

    if (!ok)
        snprintf(t->why, sizeof(t->why), "no world: %s", rules_last_say());
    for (uint32_t i = 0; ok && i < 4 * WRITE_KINDS; i++) {
        ok = judge(&s, &r, i % WRITE_KINDS, t);
        seen[i % WRITE_KINDS] += ok;
    }
    if (s.h.w)
        rules_close(&s, t);
    printf("write: seed %llu: reached %s %u, %s %u, %s %u\n",
        (unsigned long long)t->seed, KINDS[0], seen[0], KINDS[1], seen[1],
        KINDS[2], seen[2]);
    return (ok);
}

uint32_t rules_area_write(const rules_entry_t **rules)
{
    static const rules_entry_t RULES[1] = { { "write", rules_write } };

    *rules = RULES;
    return (1);
}
