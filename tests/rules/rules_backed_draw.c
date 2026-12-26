/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "rules_backed.h"

/* The path of no file: short, about as long as a record, or very long. */
void backed_draw_path(backed_t *b)
{
    static const char LETTERS[12] = "ab/\\. _-~%'";
    static const uint32_t MOST[3] = { 40, 300, BACKED_PATH };
    const uint32_t len = 3 + rules_below(&b->r, MOST[rules_below(&b->r, 3)]
        - 3);
    const bool wide = rules_below(&b->r, 3) == 0;

    memcpy(b->path, "no/", 3);
    for (uint32_t i = 3; i < len; i++)
        b->path[i] = wide ? "\xc3\xa9"[(i - 3) % 2]
            : LETTERS[rules_below(&b->r, 11)];
    b->path[len] = '\0';
}

static void draw_text(backed_t *b, char *at, uint32_t most)
{
    const uint32_t len = rules_below(&b->r, most);

    for (uint32_t i = 0; i < len; i++)
        at[i] = (char)(' ' + rules_below(&b->r, 95));
    at[len] = '\0';
}

static void draw_list(backed_t *b, uint32_t k)
{
    bridge_setting_list_t *l = &b->lists[k];

    l->item = rules_below(&b->r, 3) ? BRIDGE_INT : BRIDGE_FLOAT;
    l->count = rules_below(&b->r, BACKED_ITEMS + 1);
    l->items = b->items[k];
    for (uint32_t i = 0; i < l->count; i++)
        b->items[k][i].i = (int64_t)rules_next(&b->r)
            >> rules_below(&b->r, 64);
    b->settings[k].v.l = l;
}

static void draw_setting(backed_t *b, uint32_t k)
{
    static const double PARTS[6] = { 0.5, -0.0, 1.0 / 3, 1e300, -4e-320, 7 };
    bridge_setting_t *s = &b->settings[k];

    draw_text(b, b->texts[k][0], rules_below(&b->r, 4) ? 9 : 79);
    draw_text(b, b->texts[k][1], rules_below(&b->r, 4) ? 9 : 79);
    s->key = b->texts[k][0];
    s->kind = (enum bridge_setting_kind)(BRIDGE_BOOL + rules_below(&b->r,
        5));
    if (s->kind == BRIDGE_BOOL)
        s->v.b = rules_below(&b->r, 2) != 0;
    if (s->kind == BRIDGE_INT)
        s->v.i = (int64_t)rules_next(&b->r) >> rules_below(&b->r, 64);
    if (s->kind == BRIDGE_FLOAT)
        s->v.f = PARTS[rules_below(&b->r, 6)] * (1 + rules_below(&b->r, 3));
    if (s->kind == BRIDGE_STRING)
        s->v.s = b->texts[k][1];
    if (s->kind == BRIDGE_LIST)
        draw_list(b, k);
}

static void say_list(char *to, size_t room, const bridge_setting_t *s)
{
    const bridge_setting_list_t *l = s->v.l;
    size_t at = (size_t)snprintf(to, room, " %s=[%u of %u", s->key, l->count,
        l->item);

    for (uint32_t i = 0; i < l->count && l->item == BRIDGE_INT; i++) {
        at = at < room ? at : room - 1;
        at += (size_t)snprintf(to + at, room - at, " %lld",
            (long long)l->items[i].i);
    }
}

/* What tests/support/plain_refusing_backend.c says of a setting. */
static void say_setting(char *to, size_t room, const bridge_setting_t *s)
{
    if (s->kind == BRIDGE_BOOL)
        snprintf(to, room, " %s=%s", s->key, s->v.b ? "true" : "false");
    if (s->kind == BRIDGE_INT)
        snprintf(to, room, " %s=%lld", s->key, (long long)s->v.i);
    if (s->kind == BRIDGE_FLOAT)
        snprintf(to, room, " %s=%.17g", s->key, s->v.f);
    if (s->kind == BRIDGE_STRING)
        snprintf(to, room, " %s='%s'", s->key, s->v.s);
    if (s->kind == BRIDGE_LIST)
        say_list(to, room, s);
}

/* Settings that no backend reads, and the text of the backend for them. */
void backed_draw_settings(backed_t *b, char *text, size_t room)
{
    size_t at;

    b->count = rules_below(&b->r, BACKED_SETTINGS + 1);
    snprintf(text, room, "it was handed");
    for (uint32_t i = 0; i < b->count; i++) {
        draw_setting(b, i);
        at = strlen(text);
        if (!b->deaf)
            say_setting(text + at, room - at, &b->settings[i]);
    }
}

/*
** A module that comes as bytes: for the backend of the tests, its bytes are
** the path of its library. It loads with all of them. With fewer, or with
** none, it does not.
*/
bool backed_try_bytes(backed_t *b, plan_world_t *w, const plan_t *p,
    rules_try_t *t)
{
    static plan_stated_t s;
    const plan_module_t m = { .identity = "pa:bytes@0.1.0",
        .file = "planned" };
    const uint32_t kind = rules_below(&b->r, 3);
    int got;

    plan_state(&s, w, p, &m);
    s.a.path = nullptr;
    s.a.cfg.hot_reload = BRIDGE_FALSE;
    if (kind)
        s.a.len -= 5 + rules_below(&b->r, 3);
    if (kind == 2)
        s.a.bytes = nullptr;
    snprintf(b->says, sizeof(b->says), kind == 2 ? "was handed neither that "
        "nor bytes that are it" : "cannot open the library '%.*s'",
        (int)(s.a.len < 180 ? s.a.len : 180), (const char *)s.a.bytes);
    plan_forget();
    got = bridge_load(w->h.w, &s.a);
    if (!got != !kind || (kind && !plan_said(b->says)))
        return (kept_fail(t, "a module of kind %u of bytes says \"%s\", and "
            "not \"%s\"", kind, plan_heard.error, b->says));
    return (got || !bridge_unload(w->h.w, m.identity) || kept_fail(t,
        "no unload: %s", plan_heard.error));
}
