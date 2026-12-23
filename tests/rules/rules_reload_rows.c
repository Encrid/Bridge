/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "rules_reload.h"

static const char A[] = "pl:a@0.1.0";

/* Loads pl:a with the types t, or reloads it once loaded. Gives 0 if so. */
int reload_load(reload_world_t *s, const relay_types_t *t,
    const char *const *losses, uint32_t loss_count)
{
    plan_t p = {};
    plan_module_t m = { .identity = A, .file = "planned", .losses = losses,
        .loss_count = loss_count, .reload = s->loaded };

    relay_plan(t, &p);
    plan_forget();
    if (plan_load(&s->w, &p, &m))
        return (1);
    s->loaded = true;
    return (0);
}

/* The reload is refused with the text want, and the image stays the same. */
bool reload_refused(reload_world_t *s, const relay_types_t *t,
    const char *want, const char *when, rules_try_t *why)
{
    rules_bytes_t was = rules_take(s->w.h.w, -1);
    int refused = reload_load(s, t, nullptr, 0);
    rules_bytes_t now = rules_take(s->w.h.w, -1);

    if (!refused || !plan_said(want))
        snprintf(why->why, sizeof(why->why), "%s: the reload said '%s', and "
            "the rule refuses it with '%s'", when, plan_heard.error, want);
    else
        (void)rules_same(was, now, why, when);
    free(was.at);
    free(now.at);
    return (!why->why[0]);
}

/*
** Each field holds random bytes, but the field of pl:E its first constant. The
** bytes between the fields are 0: a reload may keep them or clear them.
*/
static void fill_row(relay_trial_t *x, uint8_t *row, rules_rng_t *r)
{
    const relay_types_t *t = &x->now;
    relay_laid_t l;
    int64_t v = t->e.values[0];

    for (uint32_t k = 0; k < RELAY_ROOM; k++)
        x->in[k] = (uint8_t)rules_below(r, 256);
    relay_lay(t, &t->c, &l);
    for (uint32_t i = 0; i < t->c.n; i++)
        if (t->c.f[i].what == RELAY_ENUM)
            memcpy(x->in + l.at[i], &v, RELAY_PRIMS[t->e.base].size);
    x->old = x->now;
    relay_expect(x);
    memcpy(row, x->want, RELAY_ROOM);
}

/* Spawns 3 to 6 entities, and attaches a value of pl:C to each. */
bool reload_write_rows(reload_world_t *s, rules_rng_t *r)
{
    bridge_edit_t edits[RELOAD_ROWS];

    s->count = 3 + rules_below(r, RELOAD_ROWS - 2);
    s->type = plan_find_type(s->w.h.w, "pl:C");
    if (bridge_spawn(s->w.h.w, A, s->ids, s->count))
        return (false);
    for (uint32_t i = 0; i < s->count; i++) {
        fill_row(&s->x, s->rows[i], r);
        edits[i] = (bridge_edit_t){ BRIDGE_EDIT_ATTACH, s->type, s->ids[i],
            s->rows[i] };
    }
    return (!bridge_write(s->w.h.w, A, edits, s->count));
}

/* Reads each row of pl:C back: it must hold the value of the rule. */
bool reload_check_rows(reload_world_t *s, rules_try_t *t, const char *when)
{
    uint8_t got[RELAY_ROOM];
    relay_laid_t l;
    uint32_t type = plan_find_type(s->w.h.w, "pl:C");
    int said;

    relay_lay(&s->x.now, &s->x.now.c, &l);
    for (uint32_t i = 0; i < s->count && !t->why[0]; i++) {
        said = bridge_read_value(s->w.h.w, s->ids[i], type,
            (bridge_buffer_t){ got, sizeof(got) });
        if (said != 1 || memcmp(got, s->rows[i], l.size))
            snprintf(t->why, sizeof(t->why), "%s: row %u of pl:C reads %d "
                "and other bytes than the rule keeps", when, i, said);
    }
    return (!t->why[0]);
}
