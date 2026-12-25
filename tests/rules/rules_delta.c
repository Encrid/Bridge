/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "rules.h"

bool rules_join(rules_world_t *s, rules_bytes_t image, rules_try_t *t)
{
    int got;

    rules_forget();
    got = image.at ? bridge_apply_image(s->h.w, image.at,
        (uint64_t)image.len) : -2;
    if (!got)
        return (true);
    snprintf(t->why, sizeof(t->why), "the apply gave %d: %s", got,
        rules_last_say());
    return (false);
}

void rules_advance(rules_world_t *s, rules_rng_t *r, int frames)
{
    uint32_t edits = 1 + rules_below(r, 3);
    int64_t was = bridge_read_tick(s->h.w);

    for (uint32_t i = 0; i < edits; i++)
        rules_step(s, r, false);
    if (frames >= 0 && ((frames && rules_below(r, 2))
        || bridge_read_tick(s->h.w) == was))
        rules_frame(s);
}

static bool follow(rules_world_t *server, rules_world_t *client,
    rules_try_t *t, uint32_t step)
{
    uint32_t since = (uint32_t)bridge_read_tick(server->h.w);
    rules_rng_t r = { t->seed * 0x9e3779b97f4a7c15ull + step };
    rules_bytes_t d;
    rules_bytes_t now[2];
    bool ok;

    rules_advance(server, &r, 1);
    d = rules_take(server->h.w, since);
    ok = (t->flag && !strcmp(t->flag, "skip") && step == RULES_STEPS / 2)
        || rules_join(client, d, t);
    now[0] = rules_take(server->h.w, -1);
    now[1] = rules_take(client->h.w, -1);
    ok = ok && rules_same(now[0], now[1], t, "after the delta");
    free(d.at);
    free(now[0].at);
    free(now[1].at);
    return (ok);
}

static bool join_empty(rules_world_t *s, rules_bytes_t image, rules_try_t *t)
{
    bool none = t->flag && !strcmp(t->flag, "nojoin");
    bool ok = (none || rules_join(&s[1], image, t))
        && rules_join(&s[2], image, t);
    rules_bytes_t now = rules_take(s[1].h.w, -1);

    ok = ok && rules_same(image, now, t, "after the join of an empty world");
    free(now.at);
    return (ok);
}

static bool chain(rules_world_t *s, rules_try_t *t)
{
    rules_bytes_t image = rules_take(s[0].h.w, -1);
    rules_bytes_t d;
    rules_bytes_t now[2];
    bool ok = join_empty(s, image, t);

    for (uint32_t i = 0; ok && i < RULES_STEPS; i++)
        if (!follow(&s[0], &s[1], t, i)) {
            snprintf(t->why + strlen(t->why), sizeof(t->why)
                - strlen(t->why), ", at step %u", i);
            ok = false;
        }
    d = rules_take(s[0].h.w, s[0].since);
    ok = ok && rules_join(&s[2], d, t);
    now[0] = rules_take(s[0].h.w, -1);
    now[1] = rules_take(s[2].h.w, -1);
    ok = ok && rules_same(now[0], now[1], t, "after 1 delta of each step");
    free(image.at);
    free(d.at);
    free(now[0].at);
    free(now[1].at);
    return (ok);
}

bool rules_delta(rules_try_t *t)
{
    static rules_world_t s[3];
    bool order = t->flag && !strcmp(t->flag, "order");
    bool ok = (!order || !rules_open(&s[0], t->seed, RULES_SMALL))
        && !rules_open(&s[1], t->seed, 0) && !rules_open(&s[2], t->seed, 0)
        && (order || !rules_open(&s[0], t->seed, RULES_SMALL));

    if (!ok)
        snprintf(t->why, sizeof(t->why), "no world: %s", rules_last_say());
    s[0].old_list = t->flag && !strcmp(t->flag, "oldlist");
    s[0].list_cut = t->flag && !strcmp(t->flag, "nolist");
    ok = ok && chain(s, t);
    for (uint32_t i = 0; i < 3; i++)
        if (s[i].h.w)
            rules_close(&s[i], t);
    rules_need("a list that an attach gives", t->lists);
    return (rules_took_all(t, ok, true));
}
