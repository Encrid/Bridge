/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "store.h"
#include "reach.h"

#if !defined(BIG) && !defined(TABLES)
constexpr uint32_t KEPT = 64;

uint64_t nstore_old[COUNT];
static uint64_t gone[KEPT];
uint32_t nstore_gone_count;
uint32_t nstore_reused;

TEST(destroy_half)
{
    uint32_t i = COUNT / 2;

    while (i < COUNT) {
        nstore_old[i] = nstore_ids[i];
        if (nstore_gone_count < KEPT) {
            gone[nstore_gone_count] = nstore_ids[i];
            nstore_gone_count++;
        }
        api->destroy(api, nstore_ids[i]);
        api->destroy(api, nstore_ids[i]);
        i++;
    }
    return (0);
}

static bool is_alive(const test_api_t *api, uint64_t id)
{
    const bridge_header_t *h = test_get_header(api);
    const bridge_entity_t *index = get_entity_index(api);

    return ((uint32_t)id < h->entities
        && index[(uint32_t)id].generation == (uint32_t)(id >> 32));
}

static uint32_t count_whole(uint64_t id)
{
    uint32_t same = 0;
    uint32_t k = 0;

    while (k < nstore_gone_count) {
        if ((uint32_t)id == (uint32_t)gone[k]) {
            nstore_reused = 1;
            same += id == gone[k];
        }
        k++;
    }
    return (same);
}

TEST(respawn_half)
{
    uint32_t same = 0;
    uint32_t dead = 0;
    uint32_t i = COUNT / 2;
    uint32_t k = 0;

    while (i < COUNT) {
        nstore_ids[i] = api->spawn(api);
        same += count_whole(nstore_ids[i]);
        i++;
    }
    while (k < nstore_gone_count) {
        dead += !is_alive(api, gone[k]);
        k++;
    }
    say(api, "destroyed ids that read as dead, of", dead, nstore_gone_count);
    say(api, "ids that came back whole", same, 0);
    return (0);
}

TEST(recycled)
{
    say(api, "an index was used again", nstore_reused, 0);
    return (0);
}

#endif
