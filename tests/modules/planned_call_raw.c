/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "planned.h"

enum raw_entry : uint32_t { RAW_DESCRIBE, RAW_QUEUED = 2, RAW_FIND, RAW_CLONE,
    RAW_RESIZE, RAW_SEND, RAW_ATTACH, RAW_DETACH };

constexpr uint8_t RAW_FILL = 0xA5;
constexpr uint32_t RAW_NAME = 128;
constexpr uint32_t RAW_MOST = 10;
constexpr uint64_t RAW_GIVEN = 3;
constexpr uint32_t RAW_VALUE = 77 * 0x01010101u;

typedef struct {
    uint32_t entry;
    uint32_t slot;
    uint64_t id;
    uint32_t len;
    uint32_t extra;
    char name[RAW_NAME];
    uint32_t name_len;
} raw_call_t;

/* The calls of the init. planned.raw_count tells how many of them count. */
static raw_call_t raw_kept[RAW_MOST];

/* A room of len bytes that each hold RAW_FILL. */
static uint32_t get_room(const test_api_t *api, uint32_t len)
{
    bridge_header_t *h = test_get_header(api);
    const uint32_t at = (h->scratch_used + 7u) & ~7u;

    h->scratch_used = at + len + 8;
    memset(api->private_base + h->scratch + at, RAW_FILL, len);
    return (h->scratch + at);
}

/* Puts the name, where a tilde is a zero byte: no text of a plan can hold one. */
static uint32_t put_name(const test_api_t *api, const raw_call_t *c)
{
    char name[RAW_NAME] = {};

    for (uint32_t i = 0; i < c->name_len; i++)
        name[i] = c->name[i] == '~' ? '\0' : c->name[i];
    return (test_put(api, name, c->name_len));
}

static void find(const test_api_t *api, const raw_call_t *c)
{
    const uint32_t slot = api->find(api, TEST_STATE(api, bridge_lookup_t,
        put_name(api, c), c->name_len, 0, 0, 0));

    planned_say(api, "sought", slot, 0);
}

static void look(const test_api_t *api, const raw_call_t *c)
{
    const uint32_t name = put_name(api, c);
    const uint32_t room = get_room(api, c->len);
    const uint32_t size = api->describe(api, TEST_STATE(api, bridge_lookup_t,
        name, c->name_len, c->extra, room, c->len));

    planned_say(api, "gave", size, api->private_base[room] != RAW_FILL);
}

/*
** A value of zeros, or 77 as each of the 4 bytes of a type of that size. A list has
** extra items, in the place of the second.
*/
static uint32_t put_value(const test_api_t *api, const raw_call_t *c)
{
    uint32_t value[8] = {};

    if (c->extra) {
        value[0] = get_room(api, 4 * c->extra);
        value[1] = c->extra;
    } else if (c->len == sizeof(value[0]))
        value[0] = RAW_VALUE;
    return (test_put(api, value, c->len));
}

/*
** Says "shown" for each change that the room shows: its kind, its slot + 1,
** and which id it has, then its size. A value of 4 bytes that is 77 adds
** 10000. An odd place, or a byte of another value or of the padding that is not
** 0, gives a kind of its own.
*/
static void show(const test_api_t *api, uint32_t room, uint32_t len)
{
    bridge_change_t s;
    uint32_t who;
    uint32_t end;
    uint32_t value;
    bool clean;

    for (uint32_t at = 0; at < len; at += BRIDGE_CHANGE_BYTES(s.size)) {
        memcpy(&s, api->private_base + room + at, sizeof(s));
        who = !s.id ? 0 : s.id == (77ull << 32 | 5) ? 2 : 1;
        end = at + BRIDGE_CHANGE_BYTES(s.size);
        value = 0;
        if (s.size == sizeof(value) && end <= len)
            memcpy(&value, api->private_base + room + at + sizeof(s),
                sizeof(value));
        clean = end <= len && !s.pad && (!value || value == RAW_VALUE);
        for (uint32_t i = at + (uint32_t)sizeof(s) + s.size; clean && i < end;
            i++)
            clean = !api->private_base[room + i];
        planned_say(api, "shown", clean ? s.kind + 10 * who + 100 * (s.slot
            + 1) + 10000 * (value != 0) : UINT32_MAX, s.size);
        if (!clean)
            return;
    }
}

static void look_queued(const test_api_t *api, const raw_call_t *c)
{
    const uint32_t room = get_room(api, c->len);
    const uint32_t len = api->queued(api, room, c->len);

    planned_say(api, "gave", len, c->len > 16
        && api->private_base[room + 16] != RAW_FILL);
    if (len <= c->len)
        show(api, room, len);
}

/*
** The id is of a new entity (1), of no entity (2), or 0. From 3 on, it is one of
** the ids of the letter i.
*/
static void make_call(const test_api_t *api, const raw_call_t *c)
{
    uint64_t id = c->id;

    if (id == 1)
        id = api->spawn(api);
    else if (id == 2)
        id = 77ull << 32 | 5;
    else if (id >= RAW_GIVEN && id - 2 < planned.made_count)
        id = planned.made[id - 2];
    if (c->entry == RAW_DESCRIBE)
        look(api, c);
    else if (c->entry == RAW_QUEUED)
        look_queued(api, c);
    else if (c->entry == RAW_FIND)
        find(api, c);
    else if (c->entry == RAW_CLONE)
        (void)api->clone(api, TEST_STATE(api, bridge_clone_t, 1, test_put(api,
            &id, sizeof(id)), get_room(api, sizeof(id))));
    else if (c->entry == RAW_RESIZE)
        api->resize(api, TEST_STATE(api, bridge_resize_t, c->slot, id, 0,
            c->extra));
    else if (c->entry == RAW_SEND)
        api->send(api, c->slot, put_value(api, c));
    else if (c->entry == RAW_ATTACH)
        api->attach(api, id, c->slot, put_value(api, c));
    else if (c->entry == RAW_DETACH)
        api->detach(api, id, c->slot);
    else
        api->destroy(api, id);
}

/* Makes the calls of the init again, in the first run of the actor ca. */
void planned_repeat_raw(const test_api_t *api)
{
    for (uint32_t i = 0; i < planned.raw_count; i++)
        make_call(api, &raw_kept[i]);
}

/*
** e <entry> <slot> <id> <len> <extra> <name>: 1 call. The id is 0, a new entity
** (1), an id of no entity (2), or from 3 on 1 of the letter i. The len is of the
** value or of the room, and extra counts items or is the place of a description. The module says "gave" with the
** result of a description or of a row of changes, and with 1 if the room has it,
** then "shown" for each change. A find says "sought" with the slot.
*/
void planned_call_raw(const test_api_t *api, planned_line_t *l)
{
    raw_call_t c = {};
    const char *name;

    c.entry = planned_read_number(l);
    c.slot = planned_read_number(l);
    c.id = planned_read_number(l);
    c.len = planned_read_number(l);
    c.extra = planned_read_number(l);
    c.name_len = planned_read_word(l, &name);
    memcpy(c.name, name, c.name_len);
    if (planned.raw_count < RAW_MOST)
        raw_kept[planned.raw_count++] = c;
    make_call(api, &c);
}
