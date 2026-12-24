/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>

#include "rules.h"

static char said[512];

uint64_t rules_next(rules_rng_t *r)
{
    uint64_t x = r->state ? r->state : 0x9e3779b97f4a7c15ull;

    x ^= x >> 12;
    x ^= x << 25;
    x ^= x >> 27;
    r->state = x;
    return (x * 0x2545f4914f6cdd1dull);
}

uint32_t rules_below(rules_rng_t *r, uint32_t n)
{
    return (n ? (uint32_t)(rules_next(r) % n) : 0);
}

const char *rules_last_say(void)
{
    return (said);
}

void rules_forget(void)
{
    said[0] = '\0';
}

void rules_hear([[maybe_unused]] void *ud, const bridge_record_t *r)
{
    if (r->level <= BRIDGE_WARN)
        snprintf(said, sizeof(said), "%.*s", (int)r->len, r->text);
}
