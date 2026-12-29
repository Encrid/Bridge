/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "rules_kept.h"

/*
** Two worlds have the same modules and as many types, but each world drew
** the names, the sizes, the fields and the storage of its types. Types of a
** module that is gone moved the ids and the places of the others. An image of
** one world goes into the other one only if each type is the same. Else the
** line tells what differs in the first type of the image that is not the type
** of the world: docs/extern/bridge.h.md, *An image refused*.
*/
constexpr uint32_t MOVED_NAMES = 4;
constexpr uint32_t MOVED_TYPES = 6;
constexpr uint32_t MOVED_ROOM = PLAN_FILLS + 16;

static const char *const IDENTITIES[3] = { "pa:one@0.1.0", "pb:two@0.1.0",
    "pc:three@0.1.0" };

/* A type, its fields: 1 word, 2 words or 1 signed word, its id and place. */
typedef struct {
    uint32_t module;
    uint32_t name;
    uint32_t kept;
    uint32_t fields;
    uint32_t id;
    uint32_t place;
} moved_type_t;

typedef struct {
    plan_world_t w;
    moved_type_t type[MOVED_TYPES];
    uint32_t gone;
    uint32_t gone_kept[MOVED_NAMES];
    uint32_t first;
} moved_t;

/* The first id that no type has, and the same for the place of a storage. */
static void place(moved_t *s, uint32_t count, bool filled, moved_type_t *c)
{
    bool ids[MOVED_ROOM] = {};
    bool places[MOVED_ROOM] = {};
    const bool placed = c->kept == BRIDGE_SPARSE_SET
        || c->kept == BRIDGE_DIRECT_INDEXED;
    uint32_t held = 0;

    for (uint32_t i = 0; filled && i < s->gone; i++) {
        ids[i + (plan_room.far ? PLAN_FILLS : 0)] = true;
        if (s->gone_kept[i] == c->kept)
            places[held++] = true;
    }
    for (uint32_t i = 0; i < count; i++) {
        ids[s->type[i].id] = true;
        if (s->type[i].kept == c->kept)
            places[s->type[i].place] = true;
    }
    c->id = plan_room.far ? PLAN_FILLS : 0;
    c->place = 0;
    while (ids[c->id])
        c->id++;
    while (placed && places[c->place])
        c->place++;
}

/* The second world has the types of the first one, but for some changes. */
static void draw(moved_t *s, const moved_t *other, uint32_t types,
    rules_rng_t *r)
{
    const uint32_t change = rules_below(r, 5);

    s->gone = rules_below(r, MOVED_NAMES);
    s->first = 1 + rules_below(r, MOVED_NAMES);
    s->first = s->first < types ? s->first : types - 1;
    s->first = types - s->first > MOVED_NAMES ? types - MOVED_NAMES
        : s->first;
    for (uint32_t i = 0; i < MOVED_NAMES; i++)
        s->gone_kept[i] = 1 + rules_below(r, 4);
    if (other && change) {
        s->first = other->first;
        memcpy(s->type, other->type, sizeof(s->type));
    }
    for (uint32_t i = 0; i < types; i++) {
        moved_type_t *c = &s->type[i];

        if (!other || !change) {
            c->module = i >= s->first;
            c->name = c->module ? i - s->first : i;
            c->kept = 1 + rules_below(r, 4);
            c->fields = rules_below(r, 3);
        } else if (change > 1 && !rules_below(r, types)) {
            c->kept = change == 2 ? 1 + rules_below(r, 4) : c->kept;
            c->fields = change == 3 ? rules_below(r, 3) : c->fields;
            c->name += change == 4 ? MOVED_NAMES : 0;
        }
        place(s, i, i < s->first, c);
    }
}

static bool open_world(moved_t *s, uint32_t which, uint32_t types)
{
    static const char *const FILES[2][3] = { { "planned", "planned-two",
        "planned" }, { "planned-three", "planned-four", "planned-three" } };
    static const char *const FIELDS[3] = { "4 4 p%c:T%u { uint32_t v; }",
        "8 4 p%c:T%u { uint32_t v; uint32_t w; }",
        "4 4 p%c:T%u { int32_t v; }" };
    bool ok;

    s->w = (plan_world_t){ .wide = true, .roomy = true };
    ok = !plan_open(&s->w);
    for (uint32_t i = 0; ok && i < 3; i++) {
        const uint32_t m = (i + 2) % 3;
        plan_module_t load = { .identity = IDENTITIES[m],
            .file = FILES[which][m] };
        plan_t p = {};

        for (uint32_t k = 0; m == 2 && k < s->gone; k++)
            plan_add(&p, "t 1 %u 4 4 pc:T%u { uint32_t v; }",
                s->gone_kept[k], k);
        for (uint32_t k = 0; m < 2 && k < types; k++) {
            char line[80];

            (void)snprintf(line, sizeof(line), "t 1 %u %s", s->type[k].kept,
                FIELDS[s->type[k].fields]);
            if (s->type[k].module == m)
                plan_add(&p, line, "ab"[m], s->type[k].name);
        }
        if (m == 1)
            ok = !bridge_unload(s->w.h.w, IDENTITIES[2]);
        ok = ok && !plan_load(&s->w, &p, &load);
    }
    return (ok);
}

/* What the line tells of a type of the image, or false if it is the same. */
static bool tell_type(const moved_type_t *is, const moved_t *in, uint32_t types,
    char *want, uint32_t *seen)
{
    static const uint32_t BYTES[3] = { 4, 8, 4 };
    const moved_type_t *c = in->type;
    uint32_t what = 5;
    int len;

    while (c < in->type + types && (c->module != is->module
        || c->name != is->name))
        c++;
    len = snprintf(want, PLAN_LINE, "type 'p%c:T%u' ", "ab"[is->module],
        is->name);
    if (c == in->type + types)
        what = 0;
    else if (c->id != is->id)
        what = 1;
    else if (BYTES[c->fields] != BYTES[is->fields])
        what = 2;
    else if (c->fields != is->fields || c->kept != is->kept)
        what = 3;
    else if (c->place != is->place)
        what = 4;
    want += len;
    if (!what)
        (void)snprintf(want, 80, "of the image is not in this world");
    if (what == 1)
        (void)snprintf(want, 80, "is at id %u in the image and at id %u in "
            "this world", is->id, c->id);
    if (what == 2)
        (void)snprintf(want, 80, "is %u bytes in the image and %u bytes in "
            "this world", BYTES[is->fields], BYTES[c->fields]);
    if (what == 3)
        (void)snprintf(want, 80, "has other fields or another storage in the "
            "image");
    if (what == 4)
        (void)snprintf(want, 80, "has another place among the types of its "
            "storage in the image");
    seen[what]++;
    return (what < 5);
}

static bool judge(moved_t *s, uint32_t types, uint32_t *seen,
    rules_try_t *t)
{
    rules_bytes_t image = rules_take(s[0].w.h.w, -1);
    char want[PLAN_LINE] = "";
    bool differs = false;
    int refused;

    for (uint32_t id = 0; !differs && id < MOVED_ROOM; id++)
        for (uint32_t i = 0; !differs && i < types; i++)
            if (s[0].type[i].id == id)
                differs = tell_type(&s[0].type[i], &s[1], types, want, seen);
    plan_forget();
    refused = bridge_apply_image(s[1].w.h.w, image.at, (uint64_t)image.len);
    free(image.at);
    if (!refused == differs || (differs && !plan_said(want)))
        return (kept_fail(t, "the image gives %d, and not %d: \"%s\", and it "
            "must say \"%s\"", refused, differs, plan_heard.error, want));
    return (true);
}

bool rules_shape_moved(rules_rng_t *r, rules_try_t *t)
{
    static const char *const WHAT[6] = { "a type that is not in the world",
        "a type at another id", "a type of another size",
        "a type of other fields or storage", "a type at another place",
        "a type that is the same" };
    static uint32_t seen[6];
    static moved_t s[2];
    const uint32_t types = 2 + rules_below(r, MOVED_TYPES - 1);
    bool ok;

    memset(s, 0, sizeof(s));
    draw(&s[0], nullptr, types, r);
    draw(&s[1], &s[0], types, r);
    ok = (open_world(&s[0], 0, types) && open_world(&s[1], 1, types))
        || kept_fail(t, "no world: %s", plan_heard.error);
    ok = ok && judge(s, types, seen, t);
    plan_close(&s[1].w);
    plan_close(&s[0].w);
    for (uint32_t i = 0; i < 6; i++)
        rules_need(WHAT[i], seen[i]);
    return (ok);
}
