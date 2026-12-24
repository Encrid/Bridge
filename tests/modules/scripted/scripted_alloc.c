/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "scripted.h"

static uint8_t get_mark(uint32_t k, uint32_t i)
{
    return ((uint8_t)(k * 37u + i * 11u + 1u));
}

/*
** Allocates len bytes of the persistent arena, says where, and fills them
** with a mark of this allocation, which a check reads again.
*/
void scripted_alloc(const test_api_t *api, scripted_t *p, uint32_t len)
{
    uint32_t at = api->alloc(api, len);
    uint32_t k = p->alloc_count;

    if (!at || k == SCRIPTED_ALLOCS)
        return;
    say(api, "alloc", at, len);
    p->at[k] = at;
    p->len[k] = len;
    p->alloc_count++;
    for (uint32_t i = 0; i < len; i++)
        api->shared_base[at + i] = get_mark(k, i);
}

/* Says kept when each allocation still holds its mark, else clobbered. */
void scripted_check(const test_api_t *api, const scripted_t *p)
{
    for (uint32_t k = 0; k < p->alloc_count; k++)
        for (uint32_t i = 0; i < p->len[k]; i++)
            if (api->shared_base[p->at[k] + i] != get_mark(k, i)) {
                say(api, "clobbered", k, i);
                return;
            }
    say(api, "kept", p->alloc_count, 0);
}
