/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdlib.h>

#include "host.h"

static uint64_t hash_sections(const uint8_t *at, int64_t len)
{
    uint64_t hash = 1'469'598'103'934'665'603ull;

    for (int64_t i = 40; i < len; i++)
        hash = (hash ^ at[i]) * 1'099'511'628'211ull;
    return (hash);
}

static bool is_round(bridge_world_t *w, const uint8_t *at, int64_t len,
    uint64_t sum)
{
    uint64_t again = 0;

    return (!bridge_apply_image(w, at, (uint64_t)len)
        && !bridge_checksum(w, &again) && again == sum);
}

void host_check_image(bridge_world_t *w)
{
    int64_t len = w ? bridge_take_image(w, (bridge_buffer_t){}) : -1;
    uint8_t *at = len > 0 ? malloc((size_t)len) : nullptr;
    uint64_t sum = 0;
    bool same;

    if (!at)
        return;
    same = bridge_take_image(w, (bridge_buffer_t){ at, (uint64_t)len })
        == len && !bridge_checksum(w, &sum) && sum == hash_sections(at, len)
        && is_round(w, at, len, sum);
    free(at);
    if (!same)
        abort();
}
