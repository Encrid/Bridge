/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "storage.h"
#include "storage_carried.h"
#include "storage_read.h"
#include "storage_set.h"

static bool is_husk_fit(const storage_t *r, uint32_t e)
{
    uint64_t kept = 0;
    uint64_t lost = 0;

    get_carried(r, e, r->scratch);
    for (uint32_t w = 0; w < r->words; w++) {
        kept |= r->scratch[w] & r->husk_types[w];
        lost |= r->scratch[w] & ~r->husk_types[w];
    }
    return (kept && !lost);
}

bool storage_check_husks(const storage_t *r, image_in_t *in)
{
    uint32_t e = 1;

    while (e < r->high && (!set_has(r->husks, e) || is_husk_fit(r, e)))
        e++;
    return (image_check(in, e >= r->high, "a husk carries no component that "
        "a destroy keeps, or another one"));
}
