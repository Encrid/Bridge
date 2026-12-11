/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "stress.h"

uint32_t nstress_state = SEED;

static uint32_t draw_number(void)
{
    nstress_state = nstress_state * 1'664'525u + 1'013'904'223u;
    return (nstress_state >> 8);
}

static void set_value(const test_api_t *api, uint32_t slot, uint32_t kind)
{
    v_t value = { draw_number() };

    TEST_ATTACH(api, nstress_ids[slot], nstress_kinds[kind], value);
    nstress_has[slot] |= (uint8_t)(1u << kind);
    nstress_values[slot][kind] = value.v;
}

static void make_entity(const test_api_t *api, uint32_t slot)
{
    uint32_t k;

    nstress_ids[slot] = api->spawn(api);
    nstress_has[slot] = 0;
    k = 1 + draw_number() % 3;
    while (k) {
        set_value(api, slot, draw_number() % KINDS);
        k--;
    }
}

static void change_entity(const test_api_t *api, uint32_t slot,
    uint32_t what, uint32_t kind)
{
    if (what < 15) {
        api->destroy(api, nstress_ids[slot]);
        nstress_ids[slot] = 0;
    } else if (what < 70) {
        set_value(api, slot, kind);
    } else {
        api->detach(api, nstress_ids[slot], nstress_kinds[kind]);
        nstress_has[slot] &= (uint8_t)~(1u << kind);
    }
}

TEST(work)
{
    uint32_t slot;
    uint32_t what;
    uint32_t kind;
    uint32_t n = 0;

    while (n < CHANGES) {
        slot = draw_number() % SLOTS;
        what = draw_number() % 100;
        kind = draw_number() % KINDS;
        if (!nstress_ids[slot])
            make_entity(api, slot);
        else
            change_entity(api, slot, what, kind);
        n++;
    }
    return (0);
}
