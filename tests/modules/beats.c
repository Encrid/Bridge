/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "test_module.h"

/*
** Writes 3 words of its share in each run, and takes no more bytes. So a
** delta of the world holds runs of the share, with a gap between them. The
** last word is in the last chunk, which is not whole. Each run also sends 2
** messages.
*/
constexpr uint32_t BYTES = 1000;
constexpr uint32_t STRIDE = 128;

#define HIT_FIELDS { uint32_t n; }

BRIDGE_SCHEMA_STRUCT_TYPE(hit_t, HIT_FIELDS);
BRIDGE_SCHEMA_STRUCT_DESC(hit_t, HIT_FIELDS);

typedef struct {
    uint32_t hit;
    uint32_t at;
    uint32_t runs;
} beats_t;

static int start(const test_api_t *api)
{
    beats_t *p = (beats_t *)(void *)api->own;

    p->at = api->alloc(api, BYTES);
    p->runs = 0;
    p->hit = TEST_COMPONENT(api, "beats:Hit", hit_t, BRIDGE_DELETE,
        BRIDGE_MESSAGE);
    TEST_ADD_SYSTEM(api, "beat", "update", nullptr, 0, &p->hit, 1, nullptr,
        0);
    return (0);
}

TEST(init)
{
    return (start(api));
}

TEST(beat)
{
    beats_t *p = (beats_t *)(void *)api->own;
    uint8_t *share = api->shared_base + p->at;

    p->runs++;
    memcpy(share + p->runs % 2u * STRIDE, &p->runs, sizeof(p->runs));
    memcpy(share + (4u + p->runs % 4u) * STRIDE - 32u, &p->runs,
        sizeof(p->runs));
    memcpy(share + BYTES - 8u, &p->runs, sizeof(p->runs));
    for (uint32_t i = 0; i < 2; i++)
        api->send(api, p->hit, test_lend(api, &p->runs, sizeof(p->runs)));
    return (0);
}

TEST(reload)
{
    return (start(api));
}

TEST(shutdown)
{
    (void)api;
    return (0);
}
