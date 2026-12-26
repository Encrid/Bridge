/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "rules_filled.h"
#include "rules_kept.h"

constexpr char FILLED_ME[] = "pl:filled@0.1.0";
constexpr uint32_t FILLED_TRIES = 12;

static uint32_t reached[2];

static const char *draw_word(filled_t *x, rules_rng_t *r, uint32_t len)
{
    char *at = x->words[x->word_count++ % FILLED_WORDS];

    for (uint32_t i = 0; i < len; i++)
        at[i] = (char)('a' + rules_below(r, 26));
    at[len] = '\0';
    return (at);
}

/* An integer at a limit of the type, 1 past it, or between them. */
static int64_t draw_integer(rules_rng_t *r, const filled_is_t *is)
{
    const uint32_t which = rules_below(r, 6);
    const uint64_t any = rules_next(r);

    if (which == 0)
        return (is->least);
    if (which == 1)
        return (is->most);
    if (which == 2 && is->least > INT64_MIN)
        return (is->least - 1);
    if (which == 3 && is->most < INT64_MAX)
        return (is->most + 1);
    return ((int64_t)(any % 100 + (uint64_t)(is->least < 0 ? -50 : 0)));
}

static bridge_value_t draw_named(filled_t *x, rules_rng_t *r,
    const filled_names_t *n, enum bridge_setting_kind *kind)
{
    const uint32_t i = rules_below(r, n->count);
    const uint32_t j = rules_below(r, n->count);
    const bool sums = n == &x->b;

    *kind = BRIDGE_INT;
    if (rules_below(r, 6) == 0)
        return ((bridge_value_t){ .i = draw_integer(r,
            &FILLED_IS[n->base]) });
    if (sums || rules_below(r, 2))
        return ((bridge_value_t){ .i = n->values[i] | (sums ? n->values[j]
            : 0) });
    *kind = BRIDGE_STRING;
    if (rules_below(r, 6) == 0)
        return ((bridge_value_t){ .s = draw_word(x, r, 2) });
    return ((bridge_value_t){ .s = n->names[i] });
}

/* A value that suits a kind of field, most of the time. */
static bridge_value_t draw_value(filled_t *x, rules_rng_t *r,
    enum filled_kind k, enum bridge_setting_kind *kind)
{
    const double part = (double)rules_below(r, 100'000) / 7 - 5'000;

    if (k == FILLED_ENUM || k == FILLED_MASK)
        return (draw_named(x, r, k == FILLED_ENUM ? &x->e : &x->b, kind));
    if (k == FILLED_TEXT || k == FILLED_STRUCT) {
        *kind = BRIDGE_STRING;
        return ((bridge_value_t){ .s = draw_word(x, r,
            rules_below(r, FILLED_LONG)) });
    }
    *kind = k == FILLED_BOOL ? BRIDGE_BOOL : BRIDGE_INT;
    if (k == FILLED_BOOL)
        return ((bridge_value_t){ .b = rules_below(r, 2) != 0 });
    if (k < FILLED_F32)
        return ((bridge_value_t){ .i = draw_integer(r, &FILLED_IS[k]) });
    if (rules_below(r, 3))
        *kind = BRIDGE_FLOAT;
    return (*kind == BRIDGE_FLOAT ? (bridge_value_t){ .f = part }
        : (bridge_value_t){ .i = (int64_t)rules_next(r) });
}

/* A list holds items of 1 kind, and 1 more than the array in 1 of 12. */
static void draw_items(filled_t *x, rules_rng_t *r, uint32_t i,
    enum filled_kind k)
{
    bridge_setting_list_t *l = &x->lists[i];
    const uint32_t n = x->f[i].items;
    enum bridge_setting_kind kind;

    l->count = (n < FILLED_ITEMS ? n : FILLED_ITEMS) + (!n
        || !rules_below(r, 12));
    l->items = x->items[i];
    for (uint32_t j = 0; j < l->count; j++) {
        do
            x->items[i][j] = draw_value(x, r, k, &kind);
        while (j && kind != l->item);
        l->item = kind;
    }
}

/*
** The setting of a field. 1 of 24 takes the value of another kind of field,
** and 1 of 24 the shape of an array for no array, or the other way.
*/
static void draw_setting(filled_t *x, rules_rng_t *r, uint32_t i)
{
    const filled_field_t *f = &x->f[i];
    const enum filled_kind k = rules_below(r, 24) ? f->kind
        : rules_below(r, FILLED_KINDS);
    const bool list = (f->items && f->kind != FILLED_CHAR)
        != !rules_below(r, 24);
    bridge_setting_t *s = &x->s[x->setting_count++];

    s->key = f->name;
    if (list) {
        draw_items(x, r, i, k);
        s->kind = BRIDGE_LIST;
        s->v.l = &x->lists[i];
        return;
    }
    s->v = draw_value(x, r, k, &s->kind);
    if (f->items && f->kind == FILLED_CHAR && rules_below(r, 24)) {
        s->kind = BRIDGE_STRING;
        s->v.s = draw_word(x, r, f->items - 1 + !rules_below(r, 6));
    }
}

/* A setting of any kind that names no field. */
static void draw_strange(filled_t *x, rules_rng_t *r)
{
    const enum filled_kind k = rules_below(r, FILLED_KINDS);
    bridge_setting_t *s = &x->s[x->setting_count++];

    x->f[x->count].items = rules_below(r, FILLED_ITEMS);
    s->key = "f";
    s->v = draw_value(x, r, k, &s->kind);
    if (!rules_below(r, 3))
        return;
    draw_items(x, r, x->count, k);
    s->kind = BRIDGE_LIST;
    s->v.l = &x->lists[x->count];
}

/* A setting for most fields, for the plan, and at times for no field. */
void filled_draw_settings(filled_t *x, rules_rng_t *r)
{
    bridge_setting_t kept;
    uint32_t k;

    x->setting_count = 0;
    x->word_count = 0;
    memset(x->lists, 0, sizeof(x->lists));
    for (uint32_t i = 0; i < x->plan.count; i++)
        x->lines[i].s = x->plan.lines[i];
    x->lines_list = (bridge_setting_list_t){ BRIDGE_STRING, {},
        x->plan.count, x->lines };
    for (uint32_t i = 0; i < x->count; i++) {
        if (!strcmp(x->f[i].name, "plan"))
            x->s[x->setting_count++] = (bridge_setting_t){ "plan",
                BRIDGE_LIST, {}, { .l = &x->lines_list } };
        else if (rules_below(r, 5))
            draw_setting(x, r, i);
    }
    if (!rules_below(r, 16))
        draw_strange(x, r);
    for (uint32_t i = x->setting_count - 1; i; i--) {
        k = rules_below(r, i + 1);
        kept = x->s[i];
        x->s[i] = x->s[k];
        x->s[k] = kept;
    }
}

/* The bytes of the component, and each text that a field of it owns. */
static bool judge_row(const plan_world_t *p, const filled_t *x,
    rules_try_t *t, const char *when)
{
    const uint32_t type = plan_find_type(p->h.w, "pl:C");
    alignas(8) uint8_t row[FILLED_ROW] = {};
    const void *is = nullptr;
    int64_t len;

    if (bridge_read_value(p->h.w, 0, type, (bridge_buffer_t){ row,
        sizeof(row) }) != 1)
        return (kept_fail(t, "%s: the component has no value", when));
    for (uint32_t i = 0; i < x->text_count; i++) {
        len = bridge_read_list(p->h.w, (bridge_list_ref_t){ 0, type,
            x->texts[i].at }, &is, nullptr);
        if ((len > 0 ? len : 0) != (int64_t)strlen(x->texts[i].is)
            || (len > 0 && memcmp(is, x->texts[i].is, (size_t)len)))
            return (kept_fail(t, "%s: the text at %u of '%s' has %lld bytes, "
                "and its setting is '%s'", when, x->texts[i].at,
                x->plan.lines[3], (long long)len, x->texts[i].is));
        memset(row + x->texts[i].at, 0, sizeof(bridge_text_t));
    }
    for (uint32_t i = 0; i < x->size; i++)
        if (row[i] != x->row[i])
            return (kept_fail(t, "%s: byte %u of '%s' is %u, and the "
                "settings give %u", when, i, x->plan.lines[3], row[i],
                x->row[i]));
    return (true);
}

/*
** A reload gives the component 1 more field. Its other fields keep their
** values, and it stays the settings of its module: another one cannot have it.
*/
static bool try_wider(plan_world_t *p, const filled_t *x, plan_module_t m,
    rules_rng_t *r, rules_try_t *t)
{
    static filled_t wide;
    char *line = wide.plan.lines[3];
    const char *end;

    wide = *x;
    end = strrchr(x->plan.lines[3], '}');
    wide.size = (x->size + 7u) / 8 * 8 + 8;
    snprintf(line, PLAN_LINE, "t %u %u %u 8%.*suint64_t zz; }",
        BRIDGE_STRUCT, BRIDGE_SINGLETON, wide.size,
        (int)(end - strstr(x->plan.lines[3], " pl:C")),
        strstr(x->plan.lines[3], " pl:C"));
    filled_draw_settings(&wide, r);
    m.settings = wide.s;
    m.setting_count = wide.setting_count;
    m.fails = false;
    if (plan_load(p, &wide.plan, &m))
        return (kept_fail(t, "a reload with another layout was refused: %s",
            plan_heard.error));
    m.identity = "pl:next@0.1.0";
    m.file = "planned-two";
    m.reload = false;
    if (!plan_load(p, &wide.plan, &m) || !plan_said("its config is 'pl:C', "
        "which is already the settings of module 'pl:filled@0.1.0'"))
        return (kept_fail(t, "2 modules have 1 config: %s",
            plan_heard.error));
    return (judge_row(p, &wide, t, "a reload with another layout"));
}

/*
** A refused load stops the world with BRIDGE_FAIL, and only with it. After
** a good load, the component holds the settings, and a reload with other
** settings writes none of them.
*/
static bool try_component(plan_world_t *p, filled_t *x, rules_rng_t *r,
    rules_try_t *t)
{
    static filled_t other;
    plan_module_t m = { .identity = FILLED_ME, .file = "planned",
        .config = "pl:C", .fails = rules_below(r, 2) };
    bool stopped;
    int refused;

    filled_draw_settings(x, r);
    filled_judge(x);
    m.settings = x->s;
    m.setting_count = x->setting_count;
    plan_forget();
    refused = plan_load(p, &x->plan, &m);
    reached[x->why[0] != '\0']++;
    if (x->why[0] && (!refused || !plan_said(x->why)))
        return (kept_fail(t, "a load must be refused by \"%s\", and it %s: "
            "%s", x->why, refused ? "says" : "loaded", plan_heard.error));
    stopped = bridge_run_phase(p->h.w, "update") != 0;
    if (stopped != (refused && m.fails))
        return (kept_fail(t, "the world %s: %s", stopped ? "stopped"
            : "runs", plan_heard.error));
    if (x->why[0])
        return (true);
    if (refused)
        return (kept_fail(t, "a load was refused: %s", plan_heard.error));
    if (!judge_row(p, x, t, "a load"))
        return (false);
    other = *x;
    filled_draw_settings(&other, r);
    m.settings = other.s;
    m.setting_count = other.setting_count;
    m.reload = true;
    if (plan_load(p, &x->plan, &m))
        return (kept_fail(t, "a reload was refused: %s", plan_heard.error));
    return (judge_row(p, x, t, "a reload") && try_wider(p, x, m, r, t));
}

bool rules_filled(rules_try_t *t)
{
    static filled_t x;
    const plan_module_t again = { .identity = FILLED_ME, .file = "planned" };
    plan_world_t p = { .wide = true };
    rules_rng_t r = { t->seed * 0x9e3779b97f4a7c15ull + 7 };
    bridge_budget_t used;
    bool ok = !plan_open(&p) || kept_fail(t, "no world: %s",
        plan_heard.error);

    memset(reached, 0, sizeof(reached));
    for (uint32_t i = 0; ok && i < FILLED_TRIES; i++) {
        filled_draw(&x, &r);
        ok = try_component(&p, &x, &r, t);
        if (x.why[0])
            ok = ok && (!plan_load(&p, &x.plan, &again) || kept_fail(t,
                "no load after a refusal: %s", plan_heard.error));
        (void)bridge_unload(p.h.w, FILLED_ME);
        ok = ok && (!bridge_run_phase(p.h.w, "update") || kept_fail(t,
            "the world stays stopped: %s", plan_heard.error))
            && !bridge_usage(p.h.w, &used, nullptr) && (!used.heap
            || kept_fail(t, "%llu bytes of text stay after the module",
            (unsigned long long)used.heap));
    }
    plan_close(&p);
    printf("filled: seed %llu: %u loads, %u refusals\n",
        (unsigned long long)t->seed, reached[0], reached[1]);
    return (ok);
}
