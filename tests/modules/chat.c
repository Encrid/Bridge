/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_schema.h"
#include "test_offsets.h"

#define WORD_FIELDS { uint32_t value; }

BRIDGE_SCHEMA_STRUCT_TYPE(word_t, WORD_FIELDS);
BRIDGE_SCHEMA_STRUCT_DESC(word_t, WORD_FIELDS);

#if defined(CHAT_SECOND)
constexpr uint32_t FIRST_WORD = 3;
#else
constexpr uint32_t FIRST_WORD = 1;
#endif

static uint32_t word;
static uint32_t heard;
static uint32_t frame;

BRIDGE_EXPORT(say) int say(void)
{
    word_t w = {};

    frame++;
    if (frame != 1)
        return (0);
    for (uint32_t i = 0; i < 2; i++) {
        w.value = FIRST_WORD + i;
        bridge_send(word, bridge_put(&w, sizeof(w)));
    }
    return (0);
}

BRIDGE_EXPORT(hear) int hear(void)
{
    uint32_t count = bridge_get_trigger_count(heard);
    uint32_t at = bridge_get_trigger(heard, 0);
    uint32_t order = 0;

    for (uint32_t i = 0; i < count; i++)
        order = order * 10 + acc_get_own_32(at + i * (uint32_t)sizeof(word_t));
    BRIDGE_LOG(BRIDGE_LOG_INFO, "heard", count, order);
    return (0);
}

static int declare(void)
{
    bridge_term_t t = { 0, BRIDGE_READ, BRIDGE_AND, 0 };

    word = BRIDGE_COMPONENT("chat:Word", word_t, BRIDGE_DELETE,
        BRIDGE_MESSAGE);
    t.slot = word;
    (void)BRIDGE_ADD_SYSTEM("say", "update", nullptr, 0, &word, 1, nullptr,
        0);
#if !defined(CHAT_SECOND)
    heard = BRIDGE_OBSERVER("hear", BRIDGE_ON_MESSAGE, &t, 1, nullptr, 0,
        nullptr, 0);
#endif
    return (0);
}

BRIDGE_EXPORT(init) int init(void)
{
    frame = 0;
    return (declare());
}

BRIDGE_EXPORT(reload) int reload(void)
{
    return (declare());
}

BRIDGE_EXPORT(shutdown) int shutdown(void)
{
    return (0);
}
