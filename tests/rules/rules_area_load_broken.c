/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "rules_area_load.h"
#include "rules_kept.h"

/*
** The rule of a broken log line. The host gets each line that a module puts
** in its ring, with its numbers as they are. A level above 7 comes as 7. A
** text that is not in the scratch arena comes as a text of Bridge. A line of a
** system or an observer that the module has not comes with no system. After
** the lines of a barrier, 1 record counts those with a fault, if any.
*/

constexpr uint32_t BROKEN_MOST = 16;
constexpr char BROKEN_ME[] = "pa:lines@0.1.0";
constexpr char BROKEN_OUTSIDE[] =
    "(a log line whose text lies outside the scratch arena)";

typedef struct {
    uint32_t observer;
    uint32_t system;
    uint32_t level;
    uint32_t at;
    uint32_t len;
} broken_line_t;

typedef struct {
    broken_line_t l[BROKEN_MOST];
    uint32_t count;
    uint32_t scratch;
    uint32_t heard;
} broken_t;

static void set_scratch(bridge_module_config_t *cfg, void *ud)
{
    const broken_t *b = ud;

    cfg->scratch = b->scratch;
    cfg->log_ring = 64 * (uint32_t)sizeof(bridge_log_record_t);
}

/* A text in the arena, at its end, or past an end by a little or a lot. */
static void draw_text(const broken_t *b, broken_line_t *l, uint32_t kind,
    rules_rng_t *r)
{
    const uint32_t n = 1 + rules_below(r, 60);

    l->len = n;
    l->at = rules_below(r, b->scratch - n + 1);
    if (kind == 1)
        l->at = b->scratch - n;
    else if (kind == 2)
        l->at = b->scratch - n + 1 + rules_below(r, 2) * rules_below(r, n);
    else if (kind == 3)
        l->at = 0u - 1 - rules_below(r, 2) * rules_below(r, n);
    if (kind == 4)
        *l = (broken_line_t){ .len = b->scratch };
    else if (kind == 5)
        *l = (broken_line_t){ .len = b->scratch + 1 + rules_below(r, 9) };
    else if (kind == 6)
        l->len = UINT32_MAX - rules_below(r, 9);
}

static bool is_inside(const broken_t *b, const broken_line_t *l)
{
    return ((uint64_t)l->at + l->len <= b->scratch);
}

/* Each line has a kind of text; every second one of each barrier is loud. */
static void draw(broken_t *b, rules_rng_t *r)
{
    static const uint32_t LEVELS[] = { 8, 9, 200, 255 };
    const uint32_t first = rules_below(r, 7);
    const bool sound = !rules_below(r, 4);

    *b = (broken_t){ .count = BROKEN_MOST, .scratch = 8192
        + 8 * rules_below(r, 64) };
    for (uint32_t i = 0; i < b->count; i++) {
        draw_text(b, &b->l[i], sound ? i / 2 % 2 : (first + i) % 7, r);
        b->l[i].observer = i / 4 % 2 * (1 + rules_below(r, 255));
        b->l[i].system = rules_below(r, 2) ? rules_below(r, 4)
            : rules_next(r) >> 32;
        b->l[i].level = !sound && i / 2 % 2 ? LEVELS[rules_below(r, 4)]
            : rules_below(r, 8);
    }
}

static const char *get_system(const broken_line_t *l)
{
    static const char *const NAMES[2] = { "sa", "sb" };

    if (l->observer)
        return (l->system ? "" : "oa");
    return (l->system < 2 ? NAMES[l->system] : "");
}

static void state_text(const broken_t *b, const broken_line_t *l,
    char out[PLAN_LINE])
{
    uint32_t n = l->len < PLAN_LINE - 1 ? l->len : PLAN_LINE - 1;

    if (!is_inside(b, l)) {
        snprintf(out, PLAN_LINE, "%s", BROKEN_OUTSIDE);
        return;
    }
    for (uint32_t i = 0; i < n; i++)
        out[i] = (char)('!' + (l->at + i) % 89);
    out[n] = '\0';
}

static bool check_line(broken_t *b, uint32_t i, rules_try_t *t)
{
    const broken_line_t *l = &b->l[i];
    const plan_record_t *h = &plan_heard.r[b->heard++];
    char text[PLAN_LINE];

    if (b->heard > plan_heard.count)
        return (kept_fail(t, "the line %u has no record", i));
    state_text(b, l, text);
    if (h->len != (is_inside(b, l) ? l->len : strlen(BROKEN_OUTSIDE))
        || strcmp(h->text, text) || strcmp(h->system, get_system(l))
        || strcmp(h->identity, BROKEN_ME) || h->level != (l->level > 7 ? 7
        : l->level))
        return (kept_fail(t, "the line %u of level %u at %u of %u bytes, of "
            "%u.%u, comes from '%s' at level %u: %.60s", i, l->level, l->at,
            l->len, l->observer, l->system, h->system, h->level, h->text));
    return ((h->barriers == i + 1000 && h->place == i + 2000 && h->arg[0]
        == i + 3000 && h->arg[1] == l->at) || kept_fail(t, "the line %u has "
        "the numbers %u %u %u %u", i, h->barriers, h->place, h->arg[0],
        h->arg[1]));
}

/* The lines of the run, in order, and then the record that counts faults. */
static bool check_run(broken_t *b, uint32_t run, rules_try_t *t)
{
    uint32_t loud = 0;
    uint32_t first = 0;
    uint32_t outside = 0;
    char text[PLAN_LINE];

    b->heard = 0;
    while (b->heard < plan_heard.count && plan_heard.r[b->heard].arg[0]
        != run + 3000)
        b->heard++;
    for (uint32_t i = run; i < b->count; i += 2) {
        if (!check_line(b, i, t))
            return (false);
        first = !loud && b->l[i].level > 7 ? b->l[i].level : first;
        loud += b->l[i].level > 7;
        outside += !is_inside(b, &b->l[i]);
    }
    snprintf(text, sizeof(text), "%u log lines had a level above 7, the "
        "first was %u, and %u had text outside the scratch arena", loud,
        first, outside);
    if (loud + outside && b->heard >= plan_heard.count)
        return (kept_fail(t, "no record says \"%s\"", text));
    if (loud + outside)
        return ((!strcmp(plan_heard.r[b->heard].text, text)
            && plan_heard.r[b->heard].level == BRIDGE_WARN) || kept_fail(t,
            "\"%s\" is not \"%s\"", plan_heard.r[b->heard].text, text));
    return (!plan_said("log lines had") || kept_fail(t, "good lines are "
        "called broken: %s", plan_heard.error));
}

static void state_plan(const broken_t *b, plan_t *p)
{
    char list[4][72];
    const broken_line_t *l;

    plan_add(p, "t 1 %u 4 4 pa:L { uint32_t v; }", BRIDGE_TABLE);
    plan_add(p, "s update 0.1.1 - -");
    plan_add(p, "s present 0.1.1 - -");
    plan_add(p, "o %u 0.1.1 - - -", BRIDGE_ON_ENTER);
    for (uint32_t i = 0; i < b->count; i += 4) {
        for (uint32_t k = 0; k < 4; k++) {
            l = &b->l[i + k];
            snprintf(list[k], sizeof(list[k]), "%u,%u,%u,%u,%u", l->observer,
                l->system, l->level, l->at, l->len);
        }
        plan_add(p, "j %s,%s,%s,%s", list[0], list[1], list[2], list[3]);
    }
}

bool ral_try_broken(rules_rng_t *r, rules_try_t *t)
{
    broken_t b;
    const plan_module_t m = { .identity = BROKEN_ME, .file = "planned",
        .state = set_scratch, .ud = &b };
    plan_world_t w = { .wide = true };
    plan_t p = {};
    bool ok;

    draw(&b, r);
    state_plan(&b, &p);
    ok = (!plan_open(&w) && !plan_load(&w, &p, &m)) || kept_fail(t, "no "
        "world: %s", plan_heard.error);
    for (uint32_t run = 0; ok && run < 3; run++) {
        plan_forget();
        ok = !bridge_run_phase(w.h.w, "update") || kept_fail(t, "the phase "
            "is refused: %s", plan_heard.error);
        ok = ok && check_run(&b, run % 2, t);
    }
    plan_close(&w);
    return (ok);
}
