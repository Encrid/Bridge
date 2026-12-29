/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdlib.h>
#include <string.h>

#include "rules_kept_exact.h"
#include "rules_kept_handover.h"
#include "rules_spoiled.h"

constexpr uint32_t FORGED_COPIES = 32;

/* The source and the new id of each clone that waits, module after module. */
typedef struct {
    handover_t s;
    uint64_t pairs[FORGED_COPIES][2];
    uint32_t count;
    uint64_t mark;
} forged_t;

static void find_pairs(forged_t *f)
{
    const plan_record_t *k = plan_heard.r;

    for (uint32_t i = 0; i < plan_heard.count && i < PLAN_HEARD; i++) {
        if (!strcmp(k[i].text, "mark"))
            f->mark = KEPT_FIRST | (k[i].arg[0] & 0xffff);
        if (strcmp(k[i].text, "copy") || f->count == FORGED_COPIES)
            continue;
        f->pairs[f->count][0] = KEPT_FIRST | k[i].arg[1];
        f->pairs[f->count][1] = (uint64_t)(k[i].arg[0] >> 16) << 32
            | (k[i].arg[0] & 0xffff);
        f->count++;
    }
}

/* Puts another new id in 1 pair of the queues, which follow the tables. */
static bool forge(rules_bytes_t image, const uint64_t pair[2], uint64_t made)
{
    for (int64_t i = image.len - 16; i >= 0; i -= 4)
        if (!memcmp(image.at + i, pair, 16)) {
            memcpy(image.at + i + 8, &made, sizeof(made));
            return (true);
        }
    return (false);
}

/*
** The new id gets another generation, is an entity with a component in a
** table or in a sparse set, or is the new id of another pair, of the same
** module or of the other one.
*/
static bool judge(forged_t *f, uint32_t how, rules_rng_t *r, rules_try_t *t)
{
    const uint32_t i = rules_below(r, f->count);
    const uint32_t j = (i + 1 + rules_below(r, f->count - 1)) % f->count;
    const uint64_t made[4] = { f->pairs[i][1] + KEPT_FIRST, KEPT_FIRST | 1,
        f->pairs[j][1], f->mark };
    rules_bytes_t was = rules_take(f->s.w.h.w, -1);
    rules_bytes_t bad = rules_take(f->s.w.h.w, -1);
    rules_bytes_t now;
    bool ok = forge(bad, f->pairs[i], made[how]) || kept_fail(t, "the image "
        "has no pair %u of %u", i, f->count);

    plan_forget();
    if (ok && (!bridge_apply_image(f->s.w.h.w, bad.at, (uint64_t)bad.len)
        || !plan_said("holds an id that its module does not hold")))
        ok = kept_fail(t, "forged in way %u, pair %u with %u: %s", how, i, j,
            plan_heard.error);
    now = rules_take(f->s.w.h.w, -1);
    ok = ok && rules_same(was, now, t, "the world after a refusal");
    free(was.at);
    free(bad.at);
    free(now.at);
    return (ok);
}

/* The clones of 2 modules wait. The ids of a drawn part left their block. */
static bool open_world(forged_t *f, rules_rng_t *r)
{
    static const char *const NAMES[2] = { "handover:handover@0.1.0",
        "handover:second@0.1.0" };
    uint64_t ids[HANDOVER_SPAWNS];
    bool ok;

    f->s.w.wide = true;
    ok = !plan_open(&f->s.w);
    f->s.given[HANDOVER_FIRST] = 1;
    for (uint32_t i = 0; ok && i < 2; i++) {
        f->s.given[HANDOVER_COUNT] = 2 + rules_below(r, 11);
        f->s.given[HANDOVER_HEARD] = 1 + rules_below(r, 2) + 0x100 * !i;
        f->s.second = i;
        ok = !handover_load(&f->s, false);
    }
    find_pairs(f);
    for (uint32_t i = 0; ok && i < 2; i++)
        ok = !rules_below(r, 2) || !bridge_spawn(f->s.w.h.w, NAMES[i], ids,
            HANDOVER_SPAWNS);
    return (ok);
}

/*
** 3 observers of pa:one attach its own type to an entity, and the 3 changes
** wait in the image, each with a mark of its run. pa:one also declares the type of the other module, which
** it may only read.
*/
static bool open_reader(plan_world_t *w, uint64_t *id)
{
    static const char *const READS[1] = { "pb:Seen" };
    static const uint32_t zero;
    const plan_module_t two = { .identity = "pb:two@0.1.0",
        .file = "planned-two" };
    const plan_module_t one = { .identity = "pa:one@0.1.0",
        .file = "planned", .reads = READS, .read_count = 1 };
    bridge_edit_t e = { .kind = BRIDGE_EDIT_ATTACH, .value = &zero };
    plan_t p = {};
    bool ok;

    *w = (plan_world_t){ .wide = true };
    plan_add(&p, "t 1 1 4 4 pb:Seen { uint32_t v; }");
    ok = !plan_open(w) && !plan_load(w, &p, &two);
    plan_add(&p, "t 1 1 4 4 pa:T0 { uint32_t v; }");
    plan_add(&p, "t 1 1 4 4 pa:T1 { uint32_t v; }");
    plan_add(&p, "o %u 1.1.1 - 2 2", (uint32_t)BRIDGE_ON_ENTER);
    plan_add(&p, "o %u 1.1.1 0 2 2", (uint32_t)BRIDGE_ON_ENTER);
    plan_add(&p, "o %u 1.1.1 1 2 2", (uint32_t)BRIDGE_ON_ENTER);
    ok = ok && !plan_load(w, &p, &one) && !bridge_spawn(w->h.w,
        one.identity, id, 1);
    e.id = *id;
    e.type = ok ? plan_find_type(w->h.w, "pa:T0") : 0;
    return (ok && !bridge_write(w->h.w, one.identity, &e, 1));
}

/*
** The third mark of the queue is in a change, at the second one, at the first
** one, or at the end of the queue.
*/
static bool move_mark(uint8_t *at, uint64_t len, uint32_t i)
{
    uint32_t *queue = spoil_queue(at, len, 3);
    const uint32_t places[4] = { queue ? queue[12] + 8u : 0,
        queue ? queue[8] : 0, 0, queue ? queue[0] : 0 };

    if (queue && i > 1)
        queue[12] = places[i - 2u];
    return (queue != nullptr);
}

/*
** A change that waits cannot name a type that its module may only read, and
** the marks of its queue start a change each, in their order. An image counts the types from 0, in the
** order of their declarations.
*/
static bool try_reader(rules_try_t *t)
{
    static plan_world_t w;
    static const uint32_t TYPES[6] = { 0, 2, 2, 2, 2, 2 };
    const uint32_t first = plan_room.far ? PLAN_FILLS : 0;
    static const char *const TEXTS[6] = {
        "a queued change breaks a rule of its op", "",
        "a mark of a queue is not at the start of a change",
        "a mark of a queue is out of its order",
        "a mark of a queue is out of its order",
        "a mark of a queue is out of its order" };
    rules_bytes_t bad;
    uint64_t at = 0;
    uint64_t len;
    uint64_t id;
    bool ok = open_reader(&w, &id) || kept_fail(t, "no reader: %s",
        plan_heard.error);

    for (uint32_t i = 0; ok && i < 6; i++) {
        bad = rules_take(w.h.w, -1);
        len = rules_section(bad, SPOIL_CHANGES, &at);
        ok = (spoil_queued_type(bad.at + at + 16, len, first + TYPES[i])
            && move_mark(bad.at + at + 16, len, i))
            || kept_fail(t, "no 3 changes wait");
        plan_forget();
        if (ok && (bridge_apply_image(w.h.w, bad.at, (uint64_t)bad.len) != 0)
            != (i != 1))
            ok = kept_fail(t, "a change that waits names type %u: %s",
                TYPES[i], plan_heard.error);
        ok = ok && (plan_said(TEXTS[i]) || i == 1
            || kept_fail(t, "no text of the change: %s", plan_heard.error));
        free(bad.at);
    }
    plan_close(&w);
    return (ok);
}

/* The 2 lists of a value name 1 block, and the other block has no list. */
static bool name_twice(rules_bytes_t b)
{
    const spoil_heap_t h = spoil_heap(b);
    const uint32_t *other = h.block + 6 + h.block[1] / 4u;
    uint32_t *word = (uint32_t *)(void *)b.at;
    uint32_t count = 0;

    for (int64_t i = 0; h.count == 2 && i < b.len / 4; i++)
        if (word + i != other && word[i] == other[0]) {
            word[i] = h.block[0];
            count++;
        }
    return (count == 1);
}

static bool try_twice(rules_try_t *t)
{
    static const struct {
        bridge_text_t text[2];
        char is[2][8];
    } VALUE = { { { 16, 8 }, { 24, 8 } }, { "first", "second" } };
    static plan_world_t w;
    const plan_module_t one = { .identity = "pa:one@0.1.0",
        .file = "planned" };
    bridge_edit_t e = { .kind = BRIDGE_EDIT_ATTACH, .value = &VALUE };
    rules_bytes_t bad = {};
    plan_t p = {};
    bool ok;

    w = (plan_world_t){ .wide = true };
    plan_add(&p, "t 1 1 16 4 pa:L { bridge_text_t a; bridge_text_t b; }");
    ok = !plan_open(&w) && !plan_load(&w, &p, &one) && !bridge_spawn(w.h.w,
        one.identity, &e.id, 1);
    e.type = ok ? plan_find_type(w.h.w, "pa:L") : 0;
    ok = ok && !bridge_write(w.h.w, one.identity, &e, 1);
    bad = ok ? rules_take(w.h.w, -1) : bad;
    ok = (ok && name_twice(bad)) || kept_fail(t, "no value with 2 blocks: %s",
        plan_heard.error);
    plan_forget();
    ok = ok && ((bridge_apply_image(w.h.w, bad.at, (uint64_t)bad.len)
        && plan_said("a list of a value names no block of its own"))
        || kept_fail(t, "2 lists name 1 block: %s", plan_heard.error));
    free(bad.at);
    plan_close(&w);
    return (ok);
}

/*
** An image whose clone makes an id that is not free for it is refused, and
** the world stays as it was: *bridge_apply_image* in docs/extern/bridge.h.md.
*/
bool rules_forged(rules_try_t *t)
{
    static forged_t f;
    rules_rng_t r = { t->seed ^ 0x1d8e4e27c47d124full };
    bool ok;

    f = (forged_t){};
    ok = open_world(&f, &r) || kept_fail(t, "no world: %s", plan_heard.error);
    ok = ok && (f.count > 1 || kept_fail(t, "%u clones wait", f.count));
    for (uint32_t i = 0; ok && i < 24; i++)
        ok = judge(&f, i % 4, &r, t);
    ok = ok && handover_retake(&f.s, "the good image", t);
    plan_close(&f.s.w);
    return (ok && try_reader(t) && try_twice(t) && kept_misstated(t));
}
