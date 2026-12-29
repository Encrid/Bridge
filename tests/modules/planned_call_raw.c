/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "planned.h"

/*
** Where a range of a call lies: at a multiple of 8, 4 bytes past one, 8
** bytes below the scratch arena, 8 bytes across its end, far past it, at
** its last bytes, or BRIDGE_ZEROED. tests/rules/rules_called.c has the same
** list.
*/
enum raw_place : uint32_t { AT_GOOD, AT_ODD, AT_BELOW, AT_ACROSS, AT_FAR,
    AT_END, AT_ZEROED };

enum raw_entry : uint32_t { RAW_DESCRIBE, RAW_FIND, RAW_QUEUED, RAW_HOLDERS,
    RAW_CLONE, RAW_RESIZE, RAW_SEND, RAW_ATTACH, RAW_DETACH, RAW_DESTROY };

constexpr uint8_t RAW_FILL = 0xA5;
constexpr uint32_t RAW_NAME = 160;
constexpr uint32_t RAW_MOST = 10;
constexpr uint32_t RAW_LATER = 100;

typedef struct {
    uint32_t entry;
    uint32_t delta;
    uint32_t stated;
    uint32_t slot;
    uint64_t id;
    uint32_t at[2];
    uint32_t len[2];
    uint32_t extra;
    char name[RAW_NAME];
    uint32_t name_len;
} raw_call_t;

/* The calls of the init. planned.raw_count tells how many of them count. */
static raw_call_t raw_kept[RAW_MOST];

static uint32_t get_place(const test_api_t *api, uint32_t place, uint32_t len)
{
    bridge_header_t *h = test_get_header(api);
    const uint32_t end = h->scratch + h->scratch_len;
    const uint32_t used = (h->scratch_used + 7u) & ~7u;

    if (place == AT_BELOW)
        return (h->scratch - 8);
    if (place == AT_ACROSS)
        return (end - ((len + 7u) & ~7u) + 8);
    if (place == AT_FAR)
        return (UINT32_MAX - 7);
    if (place == AT_END)
        return (end - ((len + 7u) & ~7u));
    if (place == AT_ZEROED)
        return (BRIDGE_ZEROED);
    if (len <= h->scratch_len - used - 8)
        h->scratch_used = used + len + 8;
    return (h->scratch + used + (place == AT_ODD ? 4 : 0));
}

/* Writes the bytes, or 1 byte len times, where they are in the scratch. */
static void fill(const test_api_t *api, uint32_t at, const void *bytes,
    uint32_t len)
{
    const bridge_header_t *h = test_get_header(api);
    const uint32_t end = h->scratch + h->scratch_len;

    if (at < h->scratch || at >= end)
        return;
    if (len > end - at)
        len = end - at;
    if (bytes)
        memcpy(api->private_base + at, bytes, len);
    else
        memset(api->private_base + at, RAW_FILL, len);
}

static uint32_t put(const test_api_t *api, uint32_t place, const void *bytes,
    uint32_t len)
{
    const uint32_t at = get_place(api, place, len);

    fill(api, at, bytes, len);
    return (at);
}

/* The name of a call, with a zero byte in the place of each ~. */
static uint32_t put_name(const test_api_t *api, const raw_call_t *c)
{
    char name[RAW_NAME];
    const uint32_t len = c->name_len < RAW_NAME ? c->name_len : RAW_NAME;

    memcpy(name, c->name, len);
    for (uint32_t i = 0; i < len; i++)
        name[i] = (char)(name[i] == '~' ? 0 : name[i]);
    return (put(api, c->at[0], name, len));
}

/* In a full scratch arena the lookup lies over the room, so it is no filler. */
static void look(const test_api_t *api, const raw_call_t *c)
{
    const uint32_t name = put_name(api, c);
    const uint32_t room = put(api, c->at[1], nullptr, c->len[1]);
    const bridge_lookup_t l = { sizeof(l) + c->delta, name, c->name_len,
        c->extra, room, c->len[1] };
    const uint32_t at = put(api, c->stated, &l, sizeof(l));
    const bool inside = c->len[1] && (c->at[1] <= AT_ODD
        || c->at[1] == AT_END);
    const uint8_t was = inside ? api->private_base[room] : 0;
    uint32_t r;

    if (c->entry == RAW_FIND) {
        planned_say(api, "gave", api->find(api, at), 0);
        return;
    }
    r = api->describe(api, at);
    planned_say(api, "gave", r, inside && api->private_base[room] != was);
}

static uint32_t put_clone(const test_api_t *api, const raw_call_t *c)
{
    uint64_t ids[8];
    bridge_clone_t s = { sizeof(s) + c->delta, c->extra, 0, 0 };

    for (uint32_t i = 0; i < 8; i++)
        ids[i] = c->id;
    s.from = put(api, c->at[0], ids, c->len[0]);
    s.out = put(api, c->at[1], nullptr, c->len[1]);
    return (put(api, c->stated, &s, sizeof(s)));
}

/*
** A value of zeros, or 77 as the 4 bytes of a type of that size. A list has
** extra items, in the place of the second.
*/
static uint32_t put_value(const test_api_t *api, const raw_call_t *c)
{
    uint32_t value[8] = {};

    if (c->len[1]) {
        value[0] = c->at[1] == AT_ZEROED ? 0 : put(api, c->at[1], nullptr,
            c->len[1]);
        value[1] = c->extra;
    } else if (c->len[0] == sizeof(value[0]))
        value[0] = 77;
    return (put(api, c->at[0], value, c->len[0]));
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
        clean = end <= len && !s.pad && value % 77 == 0;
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
    const uint32_t room = put(api, c->at[0], nullptr, c->len[0]);
    const uint32_t len = api->queued(api, room, c->len[0]);

    planned_say(api, "gave", len, len && c->len[0] > 16
        && api->private_base[room + 16] != RAW_FILL);
    if (len <= c->len[0])
        show(api, room, len);
}

static void hold(const test_api_t *api, const raw_call_t *c)
{
    const bridge_holders_t h = { sizeof(h) + c->delta, c->slot, c->id,
        put(api, c->at[1], nullptr, c->len[1]), c->len[1] };

    planned_say(api, "gave", api->holders(api, put(api, c->stated, &h,
        sizeof(h))), 0);
}

static void resize(const test_api_t *api, const raw_call_t *c)
{
    const bridge_resize_t z = { sizeof(z) + c->delta, c->slot, c->id,
        c->len[0], c->extra };

    api->resize(api, put(api, c->stated, &z, sizeof(z)));
    planned_say(api, "gave", 0, 0);
}

static void change(const test_api_t *api, const raw_call_t *c)
{
    if (c->entry == RAW_CLONE) {
        planned_say(api, "gave", api->clone(api, put_clone(api, c)), 0);
        return;
    }
    if (c->entry == RAW_SEND)
        api->send(api, c->slot, put_value(api, c));
    else if (c->entry == RAW_ATTACH)
        api->attach(api, c->id, c->slot, put_value(api, c));
    else if (c->entry == RAW_DETACH)
        api->detach(api, c->id, c->slot);
    else
        api->destroy(api, c->id);
    planned_say(api, "gave", 0, 0);
}

/* The id is of a new entity (1), of no entity (2), or 0. */
static void make_call(const test_api_t *api, const raw_call_t *kept)
{
    raw_call_t c = *kept;

    if (kept->id == 1)
        c.id = api->spawn(api);
    else if (kept->id == 2)
        c.id = 77ull << 32 | 5;
    if (c.entry <= RAW_FIND)
        look(api, &c);
    else if (c.entry == RAW_QUEUED)
        look_queued(api, &c);
    else if (c.entry == RAW_HOLDERS)
        hold(api, &c);
    else if (c.entry == RAW_RESIZE)
        resize(api, &c);
    else
        change(api, &c);
}

/* Makes the calls of the init again, in the first run of the actor ca. */
void planned_repeat_raw(const test_api_t *api)
{
    for (uint32_t i = 0; i < planned.raw_count; i++)
        make_call(api, &raw_kept[i]);
}

/*
** e <entry> <delta> <stated> <slot> <id> <at> <len> <at 2> <len 2> <extra>
** <name>: 1 call. An entry of RAW_LATER more is a call that only the system
** makes. The size of the statement is delta too large. The id is
** 0, a new entity (1) or an id of no entity (2). The name "-" is an empty
** one. The module says "gave" with the result, and for a description or a
** row of changes with 1 if the room has it, then "shown" for each change.
*/
void planned_call_raw(const test_api_t *api, planned_line_t *l)
{
    const uint32_t entry = planned_read_number(l);
    raw_call_t c = {};
    const char *name;

    c.entry = entry % RAW_LATER;
    c.delta = planned_read_number(l);
    c.stated = planned_read_number(l);
    c.slot = planned_read_number(l);
    c.id = planned_read_number(l);
    for (uint32_t i = 0; i < 2; i++) {
        c.at[i] = planned_read_number(l);
        c.len[i] = planned_read_number(l);
    }
    c.extra = planned_read_number(l);
    c.name_len = planned_read_word(l, &name);
    if (c.name_len == 1 && name[0] == '-')
        c.name_len = 0;
    memcpy(c.name, name, c.name_len < RAW_NAME ? c.name_len : RAW_NAME);
    if (planned.raw_count < RAW_MOST)
        raw_kept[planned.raw_count++] = c;
    if (entry < RAW_LATER)
        make_call(api, &c);
}
