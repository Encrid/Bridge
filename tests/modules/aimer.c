/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "aimer.h"

uint32_t aimer_slot[TYPES];
uint32_t aimer_queries[3];

static void declare_all(void)
{
    aimer_slot[LINK] = BRIDGE_COMPONENT("aimer:Link", link_t, BRIDGE_DELETE,
        BRIDGE_TABLE);
    aimer_slot[LIT] = BRIDGE_COMPONENT("aimer:Lit", lit_t, BRIDGE_DELETE,
        BRIDGE_TOGGLE);
    aimer_slot[NEAR] = BRIDGE_COMPONENT("aimer:Near", lit_t, BRIDGE_DELETE,
        BRIDGE_SPARSE_SET);
    aimer_slot[PAD] = BRIDGE_COMPONENT("aimer:Pad", lit_t, BRIDGE_DELETE,
        BRIDGE_TABLE);
}

/*
** aim writes the toggle of the target of each link, and a term of it may write
** the sparse set. near writes the toggle and the pad of each entity of the
** sparse set. look reads each toggle after them.
*/
BRIDGE_EXPORT(init) int init(void)
{
    bridge_term_t aim[3];
    bridge_term_t near[3];
    bridge_term_t look;

    declare_all();
    aim[0] = (bridge_term_t){ aimer_slot[LINK], BRIDGE_READ, BRIDGE_AND, 0 };
    aim[1] = (bridge_term_t){ aimer_slot[LIT], BRIDGE_WRITE,
        BRIDGE_TARGET_AND, 0 };
    aim[2] = (bridge_term_t){ aimer_slot[NEAR], BRIDGE_WRITE,
        BRIDGE_OPTIONAL, 0 };
    near[0] = (bridge_term_t){ aimer_slot[NEAR], BRIDGE_READ, BRIDGE_AND, 0 };
    near[1] = (bridge_term_t){ aimer_slot[LIT], BRIDGE_WRITE,
        BRIDGE_OPTIONAL, 0 };
    near[2] = (bridge_term_t){ aimer_slot[PAD], BRIDGE_WRITE,
        BRIDGE_OPTIONAL, 0 };
    look = (bridge_term_t){ aimer_slot[LIT], BRIDGE_READ, BRIDGE_AND, 0 };
    aimer_queries[0] = BRIDGE_ADD_SYSTEM("aim", "update", aim, 3, nullptr, 0,
        nullptr, 0);
    aimer_queries[1] = BRIDGE_ADD_SYSTEM("near", "update", near, 3, nullptr, 0,
        aimer_queries, 1);
    aimer_queries[2] = BRIDGE_ADD_SYSTEM("look", "update", &look, 1, nullptr, 0,
        aimer_queries, 2);
    aimer_add_end();
    return (0);
}

/* Flips the bit of an entity, past the count of its table, and names it. */
void aimer_flip(uint64_t id)
{
    uint64_t at = bridge_get_location(id);
    uint32_t table = bridge_get_entity_table(at);
    uint32_t row = bridge_get_entity_row(at);
    uint64_t word;
    uint32_t bits;

    if (!table || !bridge_has_column(aimer_slot[LIT], table))
        return;
    bits = acc_get_toggle_bits(aimer_slot[LIT], table, row);
    word = acc_get_shared_64(bits) ^ ((uint64_t)1 << (row & 63u));
    acc_copy_to_shared(bits, &word, sizeof(word));
    BRIDGE_LOG(BRIDGE_LOG_INFO, "flip", (uint32_t)id, table);
}

/* Adds 1 to the pad of an entity, if it has one. */
bool aimer_press(uint64_t id)
{
    const uint64_t at = bridge_get_location(id);
    const uint32_t table = bridge_get_entity_table(at);
    const uint32_t row = bridge_get_entity_row(at);

    if (!table || !bridge_has_column(aimer_slot[PAD], table))
        return (false);
    BRIDGE_SET(lit_t, n, aimer_slot[PAD], table, row, 1 + BRIDGE_GET(lit_t,
        n, aimer_slot[PAD], table, row));
    return (true);
}

BRIDGE_EXPORT(aim) int aim(void)
{
    uint64_t at;

    for (uint32_t i = 0; i < bridge_get_span_count(aimer_queries[0]); i++) {
        at = bridge_get_location(bridge_get_listed(aimer_queries[0], i));
        aimer_flip(BRIDGE_GET(link_t, to, aimer_slot[LINK],
            bridge_get_entity_table(at),
            bridge_get_entity_row(at)));
    }
    return (0);
}

BRIDGE_EXPORT(near) int near(void)
{
    uint32_t span;
    uint64_t id;

    for (uint32_t s = 0; s < bridge_get_span_count(aimer_queries[1]); s++) {
        span = bridge_get_span(aimer_queries[1], s);
        for (uint32_t r = 0; r < bridge_get_rows(span); r++) {
            id = bridge_get_entity(bridge_get_span_table(span), r);
            aimer_flip(id);
            if (aimer_press(id))
                BRIDGE_LOG(BRIDGE_LOG_INFO, "press", (uint32_t)id,
                    bridge_get_entity_table(bridge_get_location(id)));
        }
    }
    return (0);
}
