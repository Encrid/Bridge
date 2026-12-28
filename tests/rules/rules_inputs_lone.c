/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define INPUTS_OWN
#include "played.h"
#include "rules_plan.h"

constexpr uint32_t BYTES = 4096;
constexpr uint32_t DESCRIBED = 1 << 14;

/* The types that the module planned keeps, and the answer that attaches. */
constexpr uint32_t PLACES = 16;
constexpr uint32_t ATTACHES = 7;

/*
** The value of a singleton that no module names, and its description, which
** tells where each field is. A type that ended in between has no value.
*/
typedef struct {
    alignas(8) uint8_t value[BYTES];
    alignas(8) uint8_t text[DESCRIBED];
    bool stays;
} lone_t;

static lone_t kept[INPUTS_LONE];
static lone_t now;

/* The bytes of 1 number of a kind, or 0 for a field that is no number. */
static uint32_t count_bytes(enum bridge_field_kind kind)
{
    static const uint8_t BYTES_OF[BRIDGE_FIELD_LIST + 1] = {
        [BRIDGE_FIELD_CHAR] = 1, [BRIDGE_FIELD_INT8] = 1,
        [BRIDGE_FIELD_UINT8] = 1, [BRIDGE_FIELD_INT16] = 2,
        [BRIDGE_FIELD_UINT16] = 2, [BRIDGE_FIELD_INT32] = 4,
        [BRIDGE_FIELD_UINT32] = 4, [BRIDGE_FIELD_INT64] = 8,
        [BRIDGE_FIELD_UINT64] = 8, [BRIDGE_FIELD_FLOAT] = 4,
        [BRIDGE_FIELD_DOUBLE] = 8
    };

    return (BYTES_OF[kind]);
}

static const bridge_field_t *get_fields(const lone_t *l, uint32_t *count)
{
    const bridge_description_t *d = (const void *)l->text;

    *count = d->field_count;
    return ((const void *)(l->text + d->fields));
}

static uint32_t count_all(const bridge_field_t *f)
{
    return (count_bytes(f->kind) * (f->count ? f->count : 1));
}

static bool describe(bridge_world_t *w, const char *name, lone_t *l)
{
    const int64_t len = bridge_describe(w, name, 0, (bridge_buffer_t){
        l->text, sizeof(l->text) });

    if (len > 0 && len <= (int64_t)sizeof(l->text))
        return (true);
    inputs_break("has a singleton with a description that its law cannot "
        "read", (uint64_t)len, sizeof(l->text));
    return (false);
}

/*
** The singleton k gets a value from the module: each number of it has other
** bytes than 0, and each other field is 0.
*/
bool inputs_give_lone(bridge_world_t *w, const char *by, const char *name,
    uint32_t k)
{
    lone_t *l = &kept[k];
    bridge_edit_t e = { BRIDGE_EDIT_ATTACH, plan_find_type(w, name), 0,
        nullptr };
    const bridge_field_t *f;
    uint32_t count;

    memset(l->value, 0, sizeof(l->value));
    if (!describe(w, name, l))
        return (false);
    f = get_fields(l, &count);
    e.value = count ? l->value : nullptr;
    for (uint32_t i = 0; i < count; i++)
        for (uint32_t x = 0; x < count_all(&f[i]); x++)
            l->value[f[i].offset + x] = (uint8_t)(1 + (i + x) % 60);
    l->stays = true;
    return (!bridge_write(w, by, &e, 1));
}

/*
** The field of now that lost its number: each one that both layouts have under 1
** name keeps its bytes. Gives the count of fields if none did, and adds each
** comparison to numbers.
*/
static uint32_t find_lost(const lone_t *l, uint32_t *fields, uint32_t *numbers)
{
    uint32_t count[2];
    const bridge_field_t *was = get_fields(l, &count[0]);
    const bridge_field_t *is = get_fields(&now, &count[1]);

    *fields = count[1];
    for (uint32_t i = 0; i < count[0] * count[1]; i++) {
        const bridge_field_t *a = &was[i / count[1]];
        const bridge_field_t *b = &is[i % count[1]];
        const uint32_t len = count_all(count_all(a) < count_all(b) ? a : b);

        if (!len || a->kind != b->kind || a->name_len != b->name_len
            || memcmp(l->text + a->name, now.text + b->name, a->name_len))
            continue;
        *numbers += 1;
        if (memcmp(l->value + a->offset, now.value + b->offset, len))
            return (i % count[1]);
    }
    return (*fields);
}

/*
** A singleton keeps its value while something holds its type, also when no
** module declares it. After its type ended, one of the same name has none. Gives
** whether it has one, and how many numbers of it were compared.
*/
bool inputs_judge_lone(bridge_world_t *w, const char *name, uint32_t k,
    uint32_t *numbers)
{
    lone_t *l = &kept[k];
    const uint32_t type = plan_find_type(w, name);
    uint32_t count = 0;
    uint32_t at;
    int is;

    *numbers = 0;
    l->stays &= type != UINT32_MAX;
    if (type == UINT32_MAX || !describe(w, name, &now))
        return (false);
    is = bridge_read_value(w, 0, type, (bridge_buffer_t){ now.value,
        sizeof(now.value) });
    if (is != l->stays)
        inputs_break("has a singleton with no module, and whether it has a "
            "value is", (uint64_t)is, l->stays);
    at = is == 1 ? find_lost(l, &count, numbers) : 0;
    if (at != count)
        inputs_break("has a singleton with no module, and it loses the number "
            "of a field", at, count);
    return (is == 1);
}

/* The type that a line of a plan gives a place, if it gives one. */
static bool read_type(const char *line, char name[128])
{
    unsigned size = 0;

    if (sscanf(line, "f %127s %u", name, &size) == 2)
        return (size != 0);
    return (sscanf(line, "t %*u %*u %*u %*u %127s", name) == 1
        || sscanf(line, "d %*u %*u %*u %*u %*u %*u %*u %*u %127s", name) == 1);
}

/* The places that the type of this name has in a plan, as bits. */
static uint32_t find_places(const bridge_setting_list_t *plan,
    const char *name)
{
    uint32_t places = 0;
    uint32_t n = 0;
    char is[128];

    for (uint32_t k = 0; k < plan->count; k++)
        if (read_type(plan->items[k].s, is))
            places |= (uint32_t)!strcmp(is, name) << n++ % PLACES;
    return (places);
}

/* Whether a call of the list attaches or detaches a type of places at id 0. */
static bool calls_lone(const char *at, uint32_t places)
{
    unsigned w[PLAYED_WORDS];
    int len = 0;
    bool calls = false;

    while (sscanf(at, "%u,%u,%u,%u%n", &w[0], &w[1], &w[2], &w[3], &len)
        == 4) {
        calls |= (w[0] == PLAYED_ATTACH || w[0] == PLAYED_DETACH) && !w[1]
            && places >> w[2] % PLACES & 1;
        at += len;
        at += *at == ',';
    }
    return (calls);
}

/*
** Whether a module of a plan can write the singleton of this name by one of the
** actors, which are bits: tests/modules/planned.h. That is by a call of the
** letter c, or by an answer that attaches the first type. An observer can attach a
** type to what it hears of. A raw call writes any singleton: its slot is no place.
*/
bool inputs_writes_lone(const bridge_setting_list_t *plan, const char *name,
    uint32_t actors)
{
    const uint32_t places = plan ? find_places(plan, name) : 0;
    bool writes = false;
    unsigned kind;
    unsigned actor;
    int at;

    for (uint32_t k = 0; plan && k < plan->count; k++) {
        const char *line = plan->items[k].s;
        const char *last = strrchr(line, ' ');

        at = 0;
        if (sscanf(line, "c %u %*u %n", &actor, &at) == 1 && at)
            writes |= actors >> actor & 1 && calls_lone(line + at, places);
        else if (sscanf(line, "r %u %u %n", &kind, &actor, &at) == 2 && at)
            writes |= kind && actors >> (actor + (kind == 1 ? 2 : 0)) & 1
                && places & 1 && strchr(line + at, '0' + ATTACHES);
        else if (line[0] == 'o' && last && last[1] != '-')
            writes |= places >> strtoul(last + 1, nullptr, 10) % PLACES & 1;
        else
            writes |= line[0] == 'e';
    }
    return (writes);
}
