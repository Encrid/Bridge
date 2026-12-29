/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "rules_worded.h"

constexpr uint32_t WORDED_TIMES = 4;

/*
** The types that a field can name, and then the text of the trial. The first
** number of a load is the length of an array or the value of a constant, also
** after a text whose number is past 64 bits.
*/
static bool try_text(plan_world_t *p, const worded_t *w, bool deaf,
    rules_try_t *t)
{
    const plan_module_t m = { .identity = "pl:worded@0.1.0",
        .file = "planned" };
    plan_t plan = {};
    const char *want = deaf ? "" : w->want;
    const char *const bits = "t %u 1 2 2 pl:Bi uint16_t { A = 1 }";
    const bool early = w->text[1] % 2 != 0;
    int got;

    if (early)
        plan_add(&plan, bits, BRIDGE_BITMASK);
    plan_add(&plan, "t %u 1 1 1 pl:En uint8_t { A, B }", BRIDGE_ENUM);
    plan_add(&plan, "t %u 1 8 4 pl:Ne { int32_t a; int8_t b; }",
        BRIDGE_STRUCT);
    plan_add(&plan, "t %u 1 256 8 pl:Big { double a[32]; }", BRIDGE_STRUCT);
    plan_add(&plan, "t %u 1 18046081 1 pl:Odd { uint8_t a[18046081]; }",
        BRIDGE_STRUCT);
    if (!early)
        plan_add(&plan, bits, BRIDGE_BITMASK);
    plan_add(&plan, "t %u 1 0 1 pl:Flag ", BRIDGE_TAG);
    plan_add(&plan, "t %u 1 3 8 pl:C %s", w->kind, w->text);
    plan_forget();
    got = plan_load(p, &plan, &m);
    return ((got == 1 && plan_heard.count == 1 && !strcmp(plan_heard.error,
        want)) || kept_fail(t, "the text \"%s\" gives %d and says \"%s\", "
        "and not \"%s\"", w->text, got, plan_heard.error, want));
}

/* Draws a text until it has a place of the role, and it fits in a line. */
static void make(worded_t *w, rules_rng_t *r, uint32_t turn)
{
    const uint32_t breaks = turn % B_KINDS;
    bool made = false;

    while (!made) {
        worded_draw(w, r, turn);
        worded_write(w, r);
        made = worded_judge(w);
        made = breaks >= W_ROLES || (made && worded_spoil(w, r));
        worded_join(w, r);
        made = made && w->text[0] && strlen(w->text) < PLAN_LINE - 24;
    }
}

/*
** Each seed takes each role of a word and each limit WORDED_TIMES times. The
** place of the role in the text is another one each time. The first text has an
** old name that a field has now, since a reader that goes on after it can end.
*/
bool rules_worded(rules_try_t *t)
{
    static worded_t w;
    static plan_world_t p;
    rules_rng_t r = { t->seed * 0x9e3779b97f4a7c15ull + 71 };
    const bool deaf = t->flag && !strcmp(t->flag, "deaf");
    bool ok;

    p = (plan_world_t){ .wide = true };
    ok = !plan_open(&p) || kept_fail(t, "no world: %s", plan_heard.error);
    for (uint32_t i = 0; ok && i < WORDED_TIMES * B_KINDS; i++) {
        make(&w, &r, ((uint32_t)t->seed * WORDED_TIMES + i / B_KINDS)
            * B_KINDS + (i + B_OLD_NOW) % B_KINDS);
        ok = try_text(&p, &w, deaf, t);
    }
    plan_close(&p);
    printf("worded: seed %llu: %u texts\n", (unsigned long long)t->seed,
        WORDED_TIMES * B_KINDS);
    return (ok);
}
