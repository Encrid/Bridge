/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_schema.h"
#include "test_offsets.h"

#if defined(POST_TEXT)
    #define HIT_FIELDS { uint32_t who; uint32_t damage; bridge_text_t why; }
#else
    #define HIT_FIELDS { uint32_t who; uint32_t damage; }
#endif

BRIDGE_SCHEMA_STRUCT_TYPE(hit_t, HIT_FIELDS);
BRIDGE_SCHEMA_STRUCT_DESC(hit_t, HIT_FIELDS);

typedef struct {
    uint32_t value;
} mark_t;

static const char mark_t_desc[] = "{ uint32_t value; }";

typedef struct {
    uint8_t bytes[2048];
} big_t;

[[maybe_unused]] static const char big_t_desc[] = "{ uint8_t bytes[2048]; }";

#if defined(POST_UNSTATED)
    #define POST_SENT 2
#else
    #define POST_SENT 3
#endif
#if defined(POST_TWO)
    #define POST_TERMS 2
#else
    #define POST_TERMS 1
#endif

static uint32_t hit;
static uint32_t ping;
static uint32_t mark;
static uint32_t heard;
static uint32_t pinged;
static uint32_t frame;

static void send_hits(uint32_t count, uint32_t first)
{
    hit_t h = { 7, 0 };

    for (uint32_t i = 0; i < count; i++) {
        h.damage = first + i;
        bridge_send(hit, bridge_put(&h, sizeof(h)));
    }
}

static void send_odd(void)
{
#if defined(POST_TAG_VALUE)
    bridge_send(ping, bridge_put(&frame, 4));
#elif defined(POST_OUTSIDE)
    bridge_send(hit, 8);
#elif defined(POST_COMPONENT)
    bridge_send(mark, BRIDGE_ZEROED);
#elif defined(POST_ATTACH)
    BRIDGE_ATTACH(bridge_spawn(), hit, ((hit_t){ 1, 1 }));
#elif defined(POST_UNSTATED)
    bridge_send(ping, BRIDGE_ZEROED);
#elif defined(POST_MANY)
    send_hits(300, 1);
#elif defined(POST_NEAR)
    send_hits(40, 1);
#endif
}

BRIDGE_EXPORT(shoot) int shoot(void)
{
    frame++;
    if (frame == 1)
        send_hits(3, 1);
    if (frame == 3)
        send_hits(2, 10);
    if (frame == 1)
        send_odd();
    return (0);
}

BRIDGE_EXPORT(hear) int hear(void)
{
    uint32_t count = bridge_get_trigger_count(heard);
    uint32_t at = bridge_get_trigger(heard, 0);
    uint32_t sum = 0;

    for (uint32_t i = 0; i < count; i++)
        sum += acc_get_own_32(at + i * (uint32_t)sizeof(hit_t) + 4);
    BRIDGE_LOG(BRIDGE_LOG_INFO, "heard", count, sum);
    bridge_send(ping, BRIDGE_ZEROED);
    return (0);
}

BRIDGE_EXPORT(echo) int echo(void)
{
    return (0);
}

BRIDGE_EXPORT(pong) int pong(void)
{
    BRIDGE_LOG(BRIDGE_LOG_INFO, "pinged", bridge_get_trigger_count(pinged),
        0);
    return (0);
}

static void observe(void)
{
    bridge_term_t t[2] = {{ hit, BRIDGE_READ, BRIDGE_AND, 0 },
        { hit, BRIDGE_READ, BRIDGE_AND, 0 }};
    uint32_t events = BRIDGE_ON_MESSAGE;

#if defined(POST_MIXED)
    events |= BRIDGE_ON_ENTER;
#elif defined(POST_WRITE)
    t[0].access = BRIDGE_WRITE;
#elif defined(POST_OPTIONAL)
    t[0].oper = BRIDGE_OPTIONAL;
#elif defined(POST_NOT_MESSAGE)
    t[0].slot = mark;
#elif defined(POST_NEAR)
    (void)BRIDGE_OBSERVER("echo", events, t, 1, nullptr, 0, nullptr, 0);
#endif
    heard = BRIDGE_OBSERVER("hear", events, t, POST_TERMS, &ping, 1, nullptr,
        0);
    t[0].slot = ping;
    pinged = BRIDGE_OBSERVER("pong", BRIDGE_ON_MESSAGE, t, 1, nullptr, 0,
        nullptr, 0);
}

static int declare(void)
{
    uint32_t sent[3];
    bridge_term_t t[1] = {{ 0, BRIDGE_READ, BRIDGE_AND, 0 }};

    hit = BRIDGE_COMPONENT("post:Hit", hit_t, BRIDGE_DELETE, BRIDGE_MESSAGE);
    ping = BRIDGE_DECLARE_TAG("post:Ping", BRIDGE_DELETE, BRIDGE_MESSAGE);
    mark = BRIDGE_COMPONENT("post:Mark", mark_t, BRIDGE_DELETE, BRIDGE_TABLE);
#if defined(POST_BIG)
    (void)BRIDGE_COMPONENT("post:Big", big_t, BRIDGE_DELETE, BRIDGE_MESSAGE);
#endif
    sent[0] = hit;
    sent[1] = mark;
    sent[2] = ping;
    t[0].slot = hit;
#if defined(POST_SYSTEM_TERM)
    (void)BRIDGE_ADD_SYSTEM("pong", "update", t, 1, nullptr, 0, nullptr, 0);
#endif
    (void)BRIDGE_ADD_SYSTEM("shoot", "update", nullptr, 0, sent, POST_SENT,
        nullptr, 0);
    observe();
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
    send_hits(1, 50);
    bridge_send(ping, BRIDGE_ZEROED);
    return (0);
}
