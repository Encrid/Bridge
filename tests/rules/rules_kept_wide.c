/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "rules_kept.h"

/*
** 2 sums that 32 bits do not hold, and a place that 16 bits do not hold. Each
** text of a value names the same bytes of the scratch arena, so the change takes
** 4 GiB, and the queue refuses it. An
** observer hears that a type of 128 MiB goes: the room for its removed values
** is what its spans can hold, and not 1 value for each trigger of 16 bytes. A
** target term follows the term at the place 65,536: the reference of the term at
** the place 0 names another entity, with no mark. The terms between them name a
** type that no entity has.
*/
constexpr uint32_t WIDE_TEXTS = 1 << 12;
constexpr uint32_t WIDE_SCRATCH = 1 << 20;
constexpr uint32_t WIDE_ENTITIES = 64;
constexpr uint32_t WIDE_COLUMNS = 1 << 22;
constexpr uint32_t WIDE_SPANS = 1 << 25;
constexpr uint32_t WIDE_NUMBERS = 1 << 25;
constexpr uint32_t WIDE_PLACE = 1 << 16;

static const char ME[] = "pa:one@0.1.0";

static void set_scratch(bridge_module_config_t *cfg, void *ud)
{
    cfg->scratch = *(const uint32_t *)ud;
}

static void set_spans(bridge_module_config_t *cfg, void *)
{
    cfg->spans = WIDE_SPANS;
}

static void set_entities(host_t *h, void *)
{
    h->cfg.budget.entities = WIDE_ENTITIES;
}

/* The texts times the bytes of the scratch arena are 2^32. */
static bool write_texts(bridge_world_t *w, uint32_t texts, uint32_t scratch)
{
    static union {
        bridge_text_t head[WIDE_TEXTS];
        uint8_t bytes[4 * WIDE_SCRATCH];
    } value;
    bridge_edit_t e = { BRIDGE_EDIT_ATTACH, plan_find_type(w, "pa:T0"), 0,
        &value };

    for (uint32_t i = 0; i < texts; i++)
        value.head[i] = (bridge_text_t){ 8, scratch - 8 };
    return (!bridge_spawn(w, ME, &e.id, 1) && bridge_write(w, ME, &e, 1) == 1
        && plan_said("are used up"));
}

static bool try_texts(rules_rng_t *r, rules_try_t *t)
{
    const uint32_t less = rules_below(r, 3);
    const uint32_t texts = WIDE_TEXTS >> less;
    uint32_t scratch = WIDE_SCRATCH << less;
    const plan_module_t m = { .identity = ME, .file = "planned",
        .state = set_scratch, .ud = &scratch, .spawns = 1 };
    plan_world_t w = { .columns = WIDE_COLUMNS, .set = set_entities };
    plan_t p = {};
    bool ok;

    plan_add(&p, "t 1 1 %u 4 pa:T0 { bridge_text_t v[%u]; }", 8 * texts,
        texts);
    ok = !plan_open(&w) && !plan_load(&w, &p, &m) && write_texts(w.h.w,
        texts, scratch);
    plan_close(&w);
    return (ok || kept_fail(t, "%u texts of %u bytes each do not use up the "
        "changes: %s", texts, scratch - 8, plan_heard.error));
}

static bool try_removed(rules_try_t *t)
{
    const plan_module_t m = { .identity = ME, .file = "planned",
        .state = set_spans };
    plan_world_t w = {};
    plan_t p = {};
    bool ok;

    plan_add(&p, "t 1 1 %u 4 pa:T0 { uint32_t v[%u]; }", 4 * WIDE_NUMBERS,
        WIDE_NUMBERS);
    plan_add(&p, "o %u 0.%u.%u - - -", (uint32_t)BRIDGE_ON_LEAVE,
        (uint32_t)BRIDGE_READ, (uint32_t)BRIDGE_AND);
    ok = !plan_open(&w) && !plan_load(&w, &p, &m);
    plan_close(&w);
    return (ok || kept_fail(t, "an observer of a type of %u bytes does not "
        "load: %s", 4 * WIDE_NUMBERS, plan_heard.error));
}

static void set_terms(host_t *h, void *)
{
    h->cfg.budget.terms = WIDE_PLACE + 2;
    h->cfg.budget.systems = 1;
}

/* The rows of the first "ran", or UINT32_MAX. */
static uint32_t get_walked(void)
{
    for (uint32_t i = 0; i < plan_heard.count && i < PLAN_HEARD; i++)
        if (!strcmp(plan_heard.r[i].text, "ran"))
            return (plan_heard.r[i].arg[0]);
    return (UINT32_MAX);
}

/* The place of the holder is place, and a term of the type Far has the first. */
static bool try_place(uint32_t place, rules_try_t *t)
{
    static const char *const TYPES[3] = { "pa:Far", "pa:Near", "pa:Mark" };
    uint32_t scratch = WIDE_SCRATCH;
    const plan_module_t m = { .identity = ME, .file = "planned",
        .state = set_scratch, .ud = &scratch, .spawns = 3 };
    plan_world_t w = { .wide = true, .set = set_terms };
    uint64_t ids[3] = {};
    bridge_edit_t e[3] = {};
    plan_t p = {};
    bool ok;

    plan_add(&p, "t 1 1 8 8 pa:Far { bridge_ref_clear_t to; }");
    plan_add(&p, "t 1 1 8 8 pa:Near { bridge_ref_clear_t to; }");
    plan_add(&p, "t 1 1 4 4 pa:Mark { uint32_t v; }");
    plan_add(&p, "t 1 1 4 4 pa:None { uint32_t v; }");
    plan_add(&p, "s update 0.%u.%u,3.%u.%u,1.%u.%u,2.%u.%u - -",
        (uint32_t)BRIDGE_READ, (uint32_t)BRIDGE_AND, BRIDGE_READ + 256 * (place
        - 2), (uint32_t)BRIDGE_NOT, (uint32_t)BRIDGE_READ, (uint32_t)BRIDGE_AND,
        (uint32_t)BRIDGE_READ, (uint32_t)BRIDGE_TARGET_AND);
    ok = !plan_open(&w) && !plan_load(&w, &p, &m)
        && !bridge_spawn(w.h.w, ME, ids, 3);
    for (uint32_t i = 0; ok && i < 3; i++)
        e[i] = (bridge_edit_t){ BRIDGE_EDIT_ATTACH, plan_find_type(w.h.w,
            TYPES[i]), ids[i / 2 * 2], &ids[1 + i % 2] };
    ok = ok && !bridge_write(w.h.w, ME, e, 3);
    plan_forget();
    ok = ok && !bridge_run_phase(w.h.w, "update") && get_walked() == 1;
    plan_close(&w);
    return (ok || kept_fail(t, "a target term that follows the term %u does "
        "not walk 1 entity: %s", place, plan_heard.error));
}

bool rules_kept_wide(rules_rng_t *r, rules_try_t *t)
{
    return (try_texts(r, t) && try_removed(t) && try_place(WIDE_PLACE, t));
}
