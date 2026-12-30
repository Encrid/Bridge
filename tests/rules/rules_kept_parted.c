/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdlib.h>

#include "rules_kept.h"
#include "rules_spoiled.h"

constexpr uint32_t PARTED_IDS = 32;

static const char ME[] = "pa:one@0.1.0";

/* How many bytes the cells take in a delta since a tick, or in an image. */
static uint64_t measure(plan_world_t *w, int64_t since)
{
    const rules_bytes_t b = rules_take(w->h.w, since);
    uint64_t at = 0;
    const uint64_t len = b.at ? rules_section(b, SPOIL_CELLS, &at) : 0;

    free(b.at);
    return (len);
}

/*
** The cells of a delta are the changed ones, or all as in an image. A delta has
** 8 bytes more, which tell which of the 2 they are.
*/
static bool judge(plan_world_t *w, uint32_t since, bool all,
    const char *when, rules_try_t *t)
{
    const bool ran = !bridge_run_phase(w->h.w, "update");
    const uint64_t delta = measure(w, since);
    const uint64_t image = measure(w, -1);

    return ((ran && delta && (all ? delta <= image + 8 : delta < image))
        || kept_fail(t, "the cells of a delta %s take %llu bytes, and those "
            "of an image %llu: %s", when, (unsigned long long)delta,
            (unsigned long long)image, plan_heard.error));
}

static bool load(plan_world_t *w, uint32_t size, bool again)
{
    const plan_module_t m = { .identity = ME, .file = "planned",
        .reload = again };
    plan_t p = {};

    plan_add(&p, "t 1 %u %u 4 pa:T { uint32_t v[%u]; }",
        (uint32_t)BRIDGE_DIRECT_INDEXED, 4 * size, size);
    plan_add(&p, "s update - - -");
    return (!plan_load(w, &p, &m));
}

/*
** The same bytes of a type: 2 numbers, and with each reload 1 of them is lost
** and gives its place to the head of a text.
*/
static bool load_texts(plan_world_t *w, uint32_t form)
{
    static const char *const LOST[] = { "", "pa:T.a", "pa:T.z" };
    static const char *const FIELDS[] = { "8 pa:T { uint64_t a; uint64_t z",
        "8 pa:T { bridge_text_t b; uint64_t z",
        "4 pa:T { bridge_text_t b; bridge_text_t c" };
    const plan_module_t m = { .identity = ME, .file = "planned",
        .spawns = PARTED_IDS, .reload = form, .losses = &LOST[form],
        .loss_count = form != 0 };
    plan_t p = {};

    plan_add(&p, "t 1 %u 16 %s; }", (uint32_t)BRIDGE_DIRECT_INDEXED,
        FIELDS[form]);
    plan_add(&p, "s update - - -");
    return (!plan_load(w, &p, &m));
}

/* Each id of the world but 0 is an entity with the type. */
static void set_ids(host_t *h, [[maybe_unused]] void *ud)
{
    h->cfg.budget.entities = PARTED_IDS + 1;
}

/*
** Each cell changes with the reloads, so its runs are longer than all of them.
** After the second one the type has its first id again. Its size and storage are
** as before, and only its lists tell that it is another type. No law takes an
** image between the 2: that take would see the type at the other id.
*/
static bool judge_texts(rules_try_t *t)
{
    static const uint64_t VALUE[2] = { UINT64_MAX, UINT64_MAX };
    plan_world_t w = { .wide = true, .set = set_ids };
    uint64_t ids[PARTED_IDS];
    uint32_t tick = 0;
    bool ok = !plan_open(&w) && load_texts(&w, 0)
        && !bridge_spawn(w.h.w, ME, ids, PARTED_IDS);

    for (uint32_t i = 0; ok && i < PARTED_IDS; i++) {
        const bridge_edit_t e = { BRIDGE_EDIT_ATTACH, plan_find_type(w.h.w,
            "pa:T"), ids[i], VALUE };

        ok = !bridge_write(w.h.w, ME, &e, 1);
    }
    if (ok) {
        free(rules_take(w.h.w, -1).at);
        tick = (uint32_t)bridge_read_tick(w.h.w);
    }
    inputs_be_calm(true);
    ok = (ok && load_texts(&w, 1) && load_texts(&w, 2)) || kept_fail(t, "no "
        "text in place of a number: %s", plan_heard.error);
    ok = ok && judge(&w, tick, true, "after 2 reloads with texts", t);
    inputs_be_calm(false);
    plan_close(&w);
    return (ok);
}

/* A world with the type as it was is told of the type, and not of a length. */
static bool refuse(plan_world_t *w, rules_bytes_t image, uint32_t tick,
    rules_try_t *t)
{
    const rules_bytes_t b = rules_take(w[0].h.w, tick);
    bool ok = !bridge_apply_image(w[1].h.w, image.at, (uint64_t)image.len);

    plan_forget();
    ok = ok && b.at && bridge_apply_image(w[1].h.w, b.at, (uint64_t)b.len)
        && plan_said("the image is refused: type 'pa:T' is");
    free(b.at);
    return (ok || kept_fail(t, "a delta with a type of another size gives: "
        "%s", plan_heard.error));
}

/*
** A delta names the changed cells one run after another. That is longer than
** all the cells when each one counts as changed: after an apply, and after a
** reload that gave a type another size. Then the delta holds them as an image
** does: docs/intern/storage/storage_image_cell_part.c.md. The one after it is
** short again.
*/
bool rules_kept_parted(rules_rng_t *r, rules_try_t *t)
{
    static plan_world_t w[2];
    const uint32_t size = 8 + rules_below(r, 4);
    rules_bytes_t image = {};
    uint64_t ids[8];
    uint32_t tick;
    bool ok = true;

    for (uint32_t i = 0; i < 2; i++) {
        w[i] = (plan_world_t){ .wide = true };
        ok = ok && !plan_open(&w[i]) && load(&w[i], size, false)
            && !bridge_spawn(w[i].h.w, ME, ids, 8)
            && !bridge_run_phase(w[i].h.w, "update");
    }
    ok = ok || kept_fail(t, "no world: %s", plan_heard.error);
    if (ok)
        image = rules_take(w[0].h.w, -1);
    tick = ok ? (uint32_t)bridge_read_tick(w[0].h.w) : 0;
    ok = ok && judge(&w[0], tick, false, "after a take", t);
    ok = ok && (!bridge_apply_image(w[1].h.w, image.at, (uint64_t)image.len)
        || kept_fail(t, "no apply: %s", plan_heard.error));
    ok = ok && judge(&w[1], tick, true, "after an apply", t)
        && judge(&w[1], (uint32_t)bridge_read_tick(w[1].h.w), false,
            "after the one after an apply", t);
    ok = ok && (load(&w[0], size + 1, true) || kept_fail(t, "no reload: %s",
        plan_heard.error));
    ok = ok && judge(&w[0], tick, true, "after a reload", t)
        && refuse(w, image, tick, t);
    free(image.at);
    plan_close(&w[0]);
    plan_close(&w[1]);
    return (ok && judge_texts(t));
}
