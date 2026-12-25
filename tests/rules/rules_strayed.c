/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "rules_kept.h"
#include "strayed.h"

/*
** Rule: with validate, each run that changes a column with no write term for
** its type gives 1 warning for the column, with the name of the system. A run
** with the term, a barrier, an edit of the host and an applied image give
** none. With no validate nothing is told, and the values are the same.
*/
constexpr uint32_t FRAMES = 12;

static const char ME[] = "st:strayed@0.1.0";
static const char *const TYPES[STRAYED_TYPES] = { "st:Row", "st:Bit",
    "st:Near", "st:Cell", "st:World" };

typedef struct {
    uint8_t value[STRAYED_TYPES][STRAYED_ENTITIES][STRAYED_BYTES];
    bool off[STRAYED_ENTITIES];
} strayed_model_t;

typedef struct {
    plan_world_t w;
    uint64_t ids[STRAYED_ENTITIES];
    uint32_t types[STRAYED_TYPES];
    rules_bytes_t image;
    strayed_model_t m;
    strayed_model_t kept;
    uint32_t warned[STRAYED_SYSTEMS];
    uint32_t seed;
} strayed_t;

/* How often a seed reached a write of each layout with no term. */
static uint32_t strays[STRAYED_TYPES];
static uint32_t flips;
static uint32_t granted;
static uint32_t applied;

static void set_checks(host_t *h, void *ud)
{
    const bool *checks = ud;

    h->cfg.validate = *checks ? BRIDGE_TRUE : BRIDGE_FALSE;
    h->cfg.threads = *checks ? 4 : 1;
}

static bool open_one(strayed_t *s, bool *checks, rules_try_t *t)
{
    const bridge_setting_t seed = { "seed", BRIDGE_INT, {},
        { .i = s->seed } };
    bridge_artifact_t a;
    uint32_t found = 0;

    s->w.wide = true;
    s->w.set = set_checks;
    s->w.ud = checks;
    if (plan_open(&s->w))
        return (kept_fail(t, "no world: %s", plan_heard.error));
    host_state_plain(&a, ME, nullptr);
    host_name_module(&a, "strayed");
    a.cfg.spawns = STRAYED_ENTITIES;
    a.cfg.settings = &seed;
    a.cfg.setting_count = 1;
    if (bridge_load(s->w.h.w, &a))
        return (kept_fail(t, "no load: %s", plan_heard.error));
    for (uint32_t i = 0; i < plan_heard.count; i++)
        if (!strcmp(plan_heard.r[i].text, "made") && found < STRAYED_ENTITIES)
            s->ids[found++] = (uint64_t)plan_heard.r[i].arg[1] << 32
                | plan_heard.r[i].arg[0];
    for (uint32_t i = 0; i < STRAYED_TYPES; i++)
        s->types[i] = plan_find_type(s->w.h.w, TYPES[i]);
    return (found == STRAYED_ENTITIES || kept_fail(t, "%u entities", found));
}

/* The host gives a value, or turns a toggle, of 1 random entity. */
static bool edit(strayed_t *s, rules_rng_t *r, rules_try_t *t)
{
    const uint32_t type = rules_below(r, STRAYED_TYPES);
    const uint32_t k = type == STRAYED_WORLD ? 0 : 2 * rules_below(r,
        STRAYED_ENTITIES / 2);
    const bool turns = type == STRAYED_BIT && rules_below(r, 2);
    uint8_t value[STRAYED_BYTES];
    uint32_t on = rules_below(r, 2);
    bridge_edit_t e = { turns ? BRIDGE_EDIT_TOGGLE : BRIDGE_EDIT_ATTACH,
        s->types[type], type == STRAYED_WORLD ? 0 : s->ids[k], value };

    memset(value, (int)rules_below(r, 256), sizeof(value));
    if (turns)
        memcpy(value, &on, sizeof(on));
    else
        memcpy(s->m.value[type][k], value, sizeof(value));
    if (turns)
        s->m.off[k] = !on;
    return (!bridge_write(s->w.h.w, ME, &e, 1) || kept_fail(t,
        "an edit was refused: %s", plan_heard.error));
}

/* What 1 run of a system changes, and how many warnings it must give. */
static void play(strayed_t *s, uint32_t run, uint32_t system)
{
    strayed_poke_t p;
    uint32_t k;

    s->warned[system] = 0;
    for (uint32_t type = 0; type < STRAYED_TYPES; type++) {
        p = strayed_poke(s->seed, run, system, type);
        if (!p.made || !strayed_has(p.entity, type))
            continue;
        k = type == STRAYED_WORLD ? 0 : p.entity;
        if (p.flips)
            s->m.off[k] = !s->m.off[k];
        else
            s->m.value[type][k][p.byte] ^= p.mask;
        if (strayed_access(s->seed, system, type) == STRAYED_WRITES) {
            granted++;
            continue;
        }
        s->warned[system]++;
        strays[type]++;
        flips += p.flips;
    }
}

static bool check_values(const strayed_t *s, const char *who, rules_try_t *t)
{
    uint8_t got[STRAYED_BYTES];
    int want;
    int gave;

    for (uint32_t i = 0; i < STRAYED_TYPES * STRAYED_ENTITIES; i++) {
        const uint32_t type = i / STRAYED_ENTITIES;
        const uint32_t k = i % STRAYED_ENTITIES;

        if (!strayed_has(k, type) || (type == STRAYED_WORLD && k))
            continue;
        want = type == STRAYED_BIT && s->m.off[k] ? BRIDGE_READ_OFF : 1;
        gave = bridge_read_value(s->w.h.w, type == STRAYED_WORLD ? 0
            : s->ids[k], s->types[type], (bridge_buffer_t){ got,
            sizeof(got) });
        if (gave != want || memcmp(got, s->m.value[type][k], sizeof(got)))
            return (kept_fail(t, "%s: %s of entity %u gives %d and not %d, "
                "or its bytes differ", who, TYPES[type], k, gave, want));
    }
    return (true);
}

static bool check_warned(const strayed_t *s, bool checks, uint32_t run,
    rules_try_t *t)
{
    static const char TEXT[] = "system 's%c' wrote a column that it did not "
        "declare to write";
    char text[96];
    uint32_t want;
    uint32_t total = 0;
    uint32_t got;

    for (uint32_t i = 0; i < STRAYED_SYSTEMS; i++) {
        snprintf(text, sizeof(text), TEXT, (char)('a' + i));
        want = checks ? s->warned[i] : 0;
        got = plan_count_said(text, ME);
        total += want;
        if (got != want)
            return (kept_fail(t, "run %u: system s%c is named %u times, and "
                "it wrote %u columns with no term", run, (char)('a' + i), got,
                want));
    }
    for (uint32_t i = 0; i < plan_heard.count; i++)
        total -= plan_heard.r[i].level <= BRIDGE_WARN;
    return (!total || kept_fail(t, "run %u: another record: %s", run,
        plan_heard.error));
}

/* The barrier after the system late gives 1 entity the number of the run. */
static bool end_frame(strayed_t *s, uint32_t run, rules_try_t *t)
{
    memset(s->m.value[STRAYED_ROW][run % STRAYED_ENTITIES], (int)run,
        STRAYED_BYTES);
    return (!bridge_run_phase(s->w.h.w, "present") || kept_fail(t,
        "the phase present failed: %s", plan_heard.error));
}

/* Takes an image, or goes back to the one that it took before. */
static bool carry(strayed_t *s, bool back, rules_try_t *t)
{
    if (!back) {
        free(s->image.at);
        s->image = rules_take(s->w.h.w, -1);
        s->kept = s->m;
        return (s->image.len > 0);
    }
    applied++;
    s->m = s->kept;
    return (!bridge_apply_image(s->w.h.w, s->image.at, s->image.len)
        || kept_fail(t, "no apply: %s", plan_heard.error));
}

static bool run_frame(strayed_t *s, bool checks, uint32_t run, rules_rng_t *r,
    rules_try_t *t)
{
    const uint32_t step = rules_below(r, 4);
    bool ok = edit(s, r, t);

    if (ok && (run == 1 || step < 2))
        ok = carry(s, run > 1 && step, t);
    for (uint32_t i = 0; i < STRAYED_SYSTEMS; i++)
        play(s, run, i);
    ok = ok && (!bridge_run_phase(s->w.h.w, "update") || kept_fail(t,
        "the phase failed: %s", plan_heard.error)) && end_frame(s, run, t)
        && check_warned(s, checks, run, t)
        && check_values(s, checks ? "with validate" : "with no validate", t);
    plan_forget();
    return (ok);
}

/* With the flag granted, a write with its term must give a warning too. */
bool rules_strayed(rules_try_t *t)
{
    static strayed_t s;
    bool ok = true;

    for (uint32_t i = 0; ok && i < 2; i++) {
        rules_rng_t r = { t->seed ^ 0xd6e8feb86659fd93ull };
        bool checks = !i;

        s = (strayed_t){ .seed = rules_below(&r, 1u << 30) };
        ok = open_one(&s, &checks, t);
        plan_forget();
        for (uint32_t run = 1; ok && run <= FRAMES; run++) {
            ok = run_frame(&s, checks, run, &r, t);
            if (ok && checks && t->flag && !strcmp(t->flag, "granted"))
                ok = !granted || kept_fail(t, "a write with its term gave no "
                    "warning");
        }
        plan_close(&s.w);
        free(s.image.at);
    }
    for (uint32_t i = 0; i < STRAYED_TYPES; i++)
        rules_need(TYPES[i], strays[i]);
    rules_need("a toggle that a system turns with no term", flips);
    rules_need("a write with its term", granted);
    rules_need("an applied image between 2 runs", applied);
    return (ok);
}
