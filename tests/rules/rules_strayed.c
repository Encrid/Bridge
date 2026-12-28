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
** none. With no validate nothing is told, and the values are the same. The
** next delta never holds a change with no term: an apply refuses it.
*/
constexpr uint32_t FRAMES = 12;

static const char ME[] = "st:strayed@0.1.0";
static const char *const TYPES[STRAYED_TYPES] = { "st:Row", "st:Bit",
    "st:Near", "st:Cell", "st:World" };

typedef struct {
    uint8_t value[STRAYED_TYPES][STRAYED_ENTITIES][STRAYED_BYTES];
    bool off[STRAYED_ENTITIES];
    char text[STRAYED_ENTITIES][STRAYED_TEXT];
} strayed_model_t;

typedef struct {
    plan_world_t w;
    uint64_t ids[STRAYED_ENTITIES];
    uint32_t types[STRAYED_TYPES];
    rules_bytes_t image;
    uint32_t since;
    bool marked;
    uint32_t edited[STRAYED_TYPES];
    uint32_t texts[2];
    uint32_t text_edited;
    strayed_model_t m;
    strayed_model_t kept;
    uint32_t warned[STRAYED_SYSTEMS];
    uint32_t late;
    uint32_t seed;
} strayed_t;

/* How often a seed reached a write of each layout with no term. */
static uint32_t strays[STRAYED_TYPES];
static uint32_t flips;
static uint32_t twice;
static uint32_t granted;
static uint32_t applied;
static uint32_t refused;
static uint32_t joined;
static uint32_t alone;

static void set_checks(host_t *h, void *ud)
{
    const bool *checks = ud;

    h->cfg.validate = *checks ? BRIDGE_TRUE : BRIDGE_FALSE;
    h->cfg.threads = *checks ? 4 : 1;
}

/*
** The host gives an entity a text of st:Text, which the first system changes
** in the heap, or of st:Other.
*/
static bool give_text(strayed_t *s, uint32_t k, uint32_t which, char c)
{
    struct {
        bridge_text_t head;
        char text[STRAYED_TEXT];
    } v = { .head = { 8, STRAYED_TEXT } };
    const bridge_edit_t e = { BRIDGE_EDIT_ATTACH, s->texts[which], s->ids[k],
        &v };

    memset(v.text, c, sizeof(v.text));
    if (bridge_write(s->w.h.w, ME, &e, 1))
        return (false);
    if (!which) {
        memcpy(s->m.text[k], v.text, sizeof(v.text));
        s->text_edited = (uint32_t)bridge_read_tick(s->w.h.w);
    }
    return (true);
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
    s->texts[0] = plan_find_type(s->w.h.w, "st:Text");
    s->texts[1] = plan_find_type(s->w.h.w, "st:Other");
    for (uint32_t i = 0; i < 2 * found; i++)
        if (!give_text(s, i / 2, i % 2, 'a'))
            return (kept_fail(t, "no text: %s", plan_heard.error));
    return (found == STRAYED_ENTITIES || kept_fail(t, "%u entities", found));
}

/* The host gives a value, or turns a toggle, of 1 random entity. */
static bool edit(strayed_t *s, rules_rng_t *r, rules_try_t *t)
{
    const bool turns = rules_below(r, 3) == 0;
    const uint32_t type = turns ? STRAYED_BIT : rules_below(r, STRAYED_TYPES);
    const uint32_t k = type == STRAYED_WORLD ? 0 : 2 * rules_below(r,
        STRAYED_ENTITIES / 2);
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
    if (bridge_write(s->w.h.w, ME, &e, 1))
        return (kept_fail(t, "an edit was refused: %s", plan_heard.error));
    s->edited[type] = (uint32_t)bridge_read_tick(s->w.h.w);
    return (true);
}

/* What 1 run of a system changes, and how many warnings it must give. */
static void play(strayed_t *s, uint32_t run, uint32_t system)
{
    strayed_poke_t p;
    uint32_t k;

    s->warned[system] = 0;
    if (!system) {
        p = strayed_poke_text(s->seed, run);
        s->m.text[p.entity][p.byte] ^= p.made ? p.mask : 0;
    }
    for (uint32_t type = 0; type < STRAYED_TYPES; type++) {
        p = strayed_poke(s->seed, run, system, type);
        if (!p.made || !strayed_has(p.entity, type))
            continue;
        k = type == STRAYED_WORLD ? 0 : p.entity;
        if (p.flips)
            s->m.off[k] = !s->m.off[k];
        else
            strayed_change(s->m.value[type][k], &p);
        if (strayed_access(s->seed, system, type) == STRAYED_WRITES) {
            granted++;
            continue;
        }
        s->warned[system]++;
        strays[type]++;
        flips += p.flips;
        twice += p.twice && !p.flips;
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

static bool check_texts(const strayed_t *s, rules_try_t *t)
{
    const void *is = nullptr;

    for (uint32_t k = 0; k < STRAYED_ENTITIES; k++)
        if (bridge_read_list(s->w.h.w, (bridge_list_ref_t){ s->ids[k],
            s->texts[0], 0 }, &is, nullptr) != STRAYED_TEXT
            || memcmp(is, s->m.text[k], STRAYED_TEXT))
            return (kept_fail(t, "the text of entity %u is not that of the "
                "model", k));
    return (true);
}

static bool check_warned(const strayed_t *s, bool checks, uint32_t run,
    rules_try_t *t)
{
    static const char TEXT[] = "system 's%c' wrote a column that it did not "
        "declare to write";
    char text[96];
    uint32_t want;
    uint32_t total = checks ? s->late : 0;
    uint32_t got = plan_count_said("system 'late' wrote a column that it did "
        "not declare to write", ME);

    if (got != total)
        return (kept_fail(t, "run %u: the system late is named %u times, and "
            "it wrote %u columns with no term", run, got, total));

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

/*
** The barrier after the system late gives 1 entity the number of the run. A
** system that runs alone has this barrier inside its run, and its own write
** before it draws the warning, but not the write of the barrier.
*/
static bool end_frame(strayed_t *s, uint32_t run, rules_try_t *t)
{
    const strayed_poke_t p = strayed_poke_late(s->seed, run);

    s->late = p.made;
    alone += p.made;
    if (p.made)
        strayed_change(s->m.value[STRAYED_NEAR][p.entity], &p);
    memset(s->m.value[STRAYED_ROW][run % STRAYED_ENTITIES], (int)run,
        STRAYED_BYTES);
    return (!bridge_run_phase(s->w.h.w, "present") || kept_fail(t,
        "the phase present failed: %s", plan_heard.error));
}

/*
** A type has a change since the image, and no term, edit or barrier made it. An
** apply drops the marks, and with no marks a delta holds each value. A delta
** holds each singleton too. An edit counts by its tick, also one that an apply
** of an older image took away.
*/
static bool has_stray(const strayed_t *s)
{
    bool found = false;
    bool stamped;

    if (!s->marked)
        return (false);
    found = s->text_edited < s->since && memcmp(s->m.text, s->kept.text,
        sizeof(s->m.text));
    for (uint32_t type = STRAYED_BIT; type < STRAYED_WORLD; type++) {
        stamped = s->edited[type] >= s->since;
        for (uint32_t i = 0; i < STRAYED_SYSTEMS; i++)
            stamped = stamped || strayed_access(s->seed, i, type)
                == STRAYED_WRITES;
        found = found || (!stamped && (memcmp(s->m.value[type],
            s->kept.value[type], sizeof(s->m.value[type]))
            || (type == STRAYED_BIT && memcmp(s->m.off, s->kept.off,
            sizeof(s->m.off)))));
    }
    return (found);
}

/*
** The image and its delta give the state of now, or the apply of the delta is
** refused: docs/extern/bridge.h.md, *bridge_take_delta*.
*/
static bool judge_delta(strayed_t *s, rules_try_t *t)
{
    const rules_bytes_t d = rules_take(s->w.h.w, s->since);
    const rules_bytes_t now = rules_take(s->w.h.w, -1);
    const bool stray = has_stray(s);
    rules_bytes_t is;
    bool ok;
    int got;

    if (bridge_apply_image(s->w.h.w, s->image.at, (uint64_t)s->image.len))
        return (kept_fail(t, "no apply: %s", plan_heard.error));
    got = d.len > 0 ? bridge_apply_image(s->w.h.w, d.at, (uint64_t)d.len)
        : -2;
    is = rules_take(s->w.h.w, -1);
    ok = got == 0 ? !stray && rules_same(now, is, t, "after the delta")
        : got > 0 && plan_said("the join differs from the state");
    refused += got > 0 && stray;
    joined += !got;
    if (!ok && !t->why[0])
        (void)kept_fail(t, "the delta %s a change with no term, and its "
            "apply gives %d: %s", stray ? "has" : "has not", got,
            plan_heard.error);
    ok = ok && !bridge_apply_image(s->w.h.w, now.at, (uint64_t)now.len);
    plan_forget();
    free(d.at);
    free(now.at);
    free(is.at);
    return (ok);
}

/* Takes an image, or goes back to the one that it took before. */
static bool carry(strayed_t *s, bool back, rules_try_t *t)
{
    s->marked = !back;
    if (!back) {
        free(s->image.at);
        s->image = rules_take(s->w.h.w, -1);
        s->since = (uint32_t)bridge_read_tick(s->w.h.w);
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
    const bool last = rules_below(r, 2) != 0;
    bool ok = (last || edit(s, r, t)) && (give_text(s, rules_below(r,
        STRAYED_ENTITIES), rules_below(r, 8) != 0, (char)('a' + rules_below(r,
        26))) || kept_fail(t, "no text: %s", plan_heard.error))
        && (!last || edit(s, r, t));

    if (ok && (run == 1 || step < 2))
        ok = (run == 1 || judge_delta(s, t)) && carry(s, run > 1 && step, t);
    for (uint32_t i = 0; i < STRAYED_SYSTEMS; i++)
        play(s, run, i);
    ok = ok && (!bridge_run_phase(s->w.h.w, "update") || kept_fail(t,
        "the phase failed: %s", plan_heard.error)) && end_frame(s, run, t)
        && check_warned(s, checks, run, t)
        && check_values(s, checks ? "with validate" : "with no validate", t)
        && check_texts(s, t);
    plan_forget();
    return (ok);
}

/* With the flag granted, a write with its term must give a warning too. */
bool rules_strayed(rules_try_t *t)
{
    static strayed_t s;
    const uint32_t before = granted;
    bool ok = true;

    /* It judges the marks of the rows, which an apply drops. */
    inputs_stay();
    for (uint32_t i = 0; ok && i < 2; i++) {
        rules_rng_t r = { t->seed ^ 0xd6e8feb86659fd93ull };
        bool checks = !i;

        s = (strayed_t){ .seed = rules_below(&r, 1u << 30) };
        ok = open_one(&s, &checks, t);
        plan_forget();
        for (uint32_t run = 1; ok && run <= FRAMES; run++) {
            ok = run_frame(&s, checks, run, &r, t);
            if (ok && checks && t->flag && !strcmp(t->flag, "granted"))
                ok = granted == before || kept_fail(t, "a write with its term gave no "
                    "warning");
        }
        plan_close(&s.w);
        free(s.image.at);
    }
    for (uint32_t i = 0; i < STRAYED_TYPES; i++)
        rules_need(TYPES[i], strays[i]);
    rules_need("a toggle that a system turns with no term", flips);
    rules_need("a write of 2 words with no term", twice);
    rules_need("a write with no term before a barrier of its run", alone);
    rules_need("a write with its term", granted);
    rules_need("a delta that is refused for a write with no term", refused);
    rules_need("a delta that is applied", joined);
    rules_need("an applied image between 2 runs", applied);
    return (ok);
}
