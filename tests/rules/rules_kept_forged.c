/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdlib.h>
#include <string.h>

#include "rules_kept_handover.h"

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
    return (ok);
}
