/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "rules_posed.h"

/* The first bytes of a key are its place, so no 2 keys are equal. */
static void draw_key(posed_t *p, uint32_t i)
{
    const uint32_t len = 1 + rules_below(&p->r, rules_below(&p->r, 2) ? 9
        : POSED_KEY - 2);

    for (uint32_t k = 0; k < len; k++)
        p->key[i][k] = (char)('a' + rules_below(&p->r, 26));
    p->key[i][0] = (char)('A' + i);
    p->key[i][len] = '\0';
}

static const char *draw_text(posed_t *p, uint32_t i, uint32_t k)
{
    const uint32_t len = rules_below(&p->r, POSED_SHORT);

    memset(p->text[i][k], 'x', len);
    p->text[i][k][len] = '\0';
    return (p->text[i][k]);
}

static void draw_list(posed_t *p, uint32_t i)
{
    bridge_setting_list_t *l = &p->l[i];

    *l = (bridge_setting_list_t){ .item = (enum bridge_setting_kind)(1
        + rules_below(&p->r, 4)), .count = rules_below(&p->r, POSED_ITEMS
        + 1), .items = p->items[i] };
    for (uint32_t k = 0; k < l->count; k++) {
        p->items[i][k] = (bridge_value_t){ .i = k };
        if (l->item == BRIDGE_STRING)
            p->items[i][k].s = draw_text(p, i, k);
        if (l->item == BRIDGE_BOOL)
            p->items[i][k] = (bridge_value_t){ .b = k % 2 };
    }
    if (!l->count) {
        l->items = nullptr;
        l->item = 0;
    }
    p->s[i].v.l = l;
}

/* Settings of each kind, with a long text 1 time in 3. */
void posed_draw_settings(posed_t *p)
{
    const uint32_t count = rules_below(&p->r, POSED_SETTINGS + 1);

    for (uint32_t i = 0; i < count; i++) {
        draw_key(p, i);
        p->s[i] = (bridge_setting_t){ .key = p->key[i],
            .kind = (enum bridge_setting_kind)(1 + rules_below(&p->r, 5)) };
        if (p->s[i].kind == BRIDGE_STRING)
            p->s[i].v.s = draw_text(p, i, 0);
        if (p->s[i].kind == BRIDGE_LIST)
            draw_list(p, i);
    }
    if (count && !rules_below(&p->r, 3)) {
        memset(p->big, 'y', POSED_LONG - 1);
        p->big[1 + rules_below(&p->r, POSED_LONG - 2)] = '\0';
        p->s[0].kind = BRIDGE_STRING;
        p->s[0].v = (bridge_value_t){ .s = p->big };
    }
    p->a.cfg.settings = count ? p->s : nullptr;
    p->a.cfg.setting_count = count;
}

/* 24 bytes for each setting, 8 for each item, and the texts: *The settings*. */
static uint32_t size_settings(const posed_t *p)
{
    uint32_t size = 24 * p->a.cfg.setting_count;

    for (uint32_t i = 0; i < p->a.cfg.setting_count; i++) {
        const bridge_setting_t *s = &p->s[i];

        size += (uint32_t)strlen(s->key);
        if (s->kind == BRIDGE_STRING)
            size += (uint32_t)strlen(s->v.s);
        for (uint32_t k = 0; s->kind == BRIDGE_LIST && k < s->v.l->count;
            k++)
            size += 8 + (s->v.l->item == BRIDGE_STRING
                ? (uint32_t)strlen(s->v.l->items[k].s) : 0);
    }
    return ((size + 7) / 8 * 8);
}

/* The settings fill the scratch arena, if they are long. */
void posed_size_scratch(posed_t *p)
{
    const uint32_t size = size_settings(p);

    p->a.cfg.scratch = size > 1024 ? size : 1024;
}

/* 1 more setting, or the last one again, at any place of the list. */
static bridge_setting_t *add(posed_t *p)
{
    const uint32_t count = p->a.cfg.setting_count < POSED_SETTINGS
        ? p->a.cfg.setting_count + 1 : POSED_SETTINGS;
    const uint32_t at = rules_below(&p->r, count);

    for (uint32_t i = p->a.cfg.setting_count; i < count; i++) {
        draw_key(p, i);
        p->s[i] = (bridge_setting_t){ .key = p->key[i],
            .kind = BRIDGE_BOOL };
    }
    p->a.cfg.settings = p->s;
    p->a.cfg.setting_count = count;
    p->s[at].kind = BRIDGE_BOOL;
    p->s[at].v = (bridge_value_t){};
    posed_size_scratch(p);
    p->a.cfg.scratch += 1 << 13;
    return (&p->s[at]);
}

static bridge_setting_list_t *add_list(posed_t *p)
{
    bridge_setting_t *s = add(p);
    bridge_setting_list_t *l = &p->l[s - p->s];

    s->kind = BRIDGE_LIST;
    s->v.l = l;
    *l = (bridge_setting_list_t){ .item = BRIDGE_INT, .count = 1
        + rules_below(&p->r, POSED_ITEMS), .items = p->items[s - p->s] };
    for (uint32_t k = 0; k < POSED_ITEMS; k++)
        p->items[s - p->s][k] = (bridge_value_t){ .s = "" };
    return (l);
}

static void lose_settings(posed_t *p)
{
    p->a.cfg.settings = nullptr;
    p->a.cfg.setting_count = 1 + rules_below(&p->r, 9);
    posed_say(p, "it states %u settings, and settings is unset",
        p->a.cfg.setting_count);
}

static void lose_key(posed_t *p)
{
    bridge_setting_t *s = add(p);

    s->key = nullptr;
    posed_say(p, "its setting %u has no key", (uint32_t)(s - p->s));
}

static void break_kind(posed_t *p)
{
    bridge_setting_t *s = add(p);

    s->kind = (enum bridge_setting_kind)(rules_below(&p->r, 2) ? 0 : 6
        + rules_below(&p->r, 2) * rules_below(&p->r, 250));
    posed_say(p, "its setting '%.80s' has the kind %u, which is no kind of a "
        "setting", s->key, (uint32_t)s->kind);
}

static void lose_text(posed_t *p)
{
    bridge_setting_t *s = add(p);

    s->kind = BRIDGE_STRING;
    posed_say(p, "its setting '%.80s' is text, and its text is null",
        s->key);
}

static void repeat_key(posed_t *p)
{
    const char *key;

    (void)add(p);
    if (p->a.cfg.setting_count < 2)
        (void)add(p);
    key = p->s[rules_below(&p->r, p->a.cfg.setting_count - 1)].key;
    p->s[p->a.cfg.setting_count - 1].key = key;
    posed_say(p, "its setting '%.80s' is handed more than once", key);
}

static void lose_list(posed_t *p)
{
    bridge_setting_t *s = add(p);

    s->kind = BRIDGE_LIST;
    posed_say(p, "its setting '%.80s' is a list, and its list is null",
        s->key);
}

static const char *get_key(const posed_t *p, const bridge_setting_list_t *l)
{
    return (p->s[l - p->l].key);
}

static void break_item(posed_t *p)
{
    bridge_setting_list_t *l = add_list(p);

    l->item = (enum bridge_setting_kind)(rules_below(&p->r, 2) ? 0 : 5
        + rules_below(&p->r, 2) * rules_below(&p->r, 251));
    posed_say(p, "its setting '%.80s' is a list of the kind %u, which is no "
        "kind of an item", get_key(p, l), (uint32_t)l->item);
}

static void lose_items(posed_t *p)
{
    bridge_setting_list_t *l = add_list(p);

    l->items = nullptr;
    posed_say(p, "its setting '%.80s' is a list of %u items, and its items "
        "are null", get_key(p, l), l->count);
}

static void lose_item(posed_t *p)
{
    bridge_setting_list_t *l = add_list(p);
    const uint32_t k = rules_below(&p->r, l->count);

    l->item = BRIDGE_STRING;
    p->items[l - p->l][k].s = nullptr;
    posed_say(p, "its setting '%.80s' is a list of text, and its item %u is "
        "null", get_key(p, l), k);
}

/* The scratch arena is 1 byte or more too short for the settings. */
static void shorten_scratch(posed_t *p)
{
    uint32_t size;

    (void)add(p);
    size = size_settings(p);
    p->a.cfg.scratch = rules_below(&p->r, 2) ? size - 1 : 1
        + rules_below(&p->r, size - 1);
    posed_say(p, "its settings take %u bytes, and its scratch arena has %u",
        size, p->a.cfg.scratch);
}

/* The faults of the settings of a config. */
uint32_t posed_setting_faults(const posed_fault_t **faults)
{
    static const posed_fault_t FAULTS[] = { { lose_settings, POSED_ANY },
        { lose_key, POSED_ANY }, { break_kind, POSED_ANY },
        { lose_text, POSED_ANY }, { repeat_key, POSED_ANY },
        { lose_list, POSED_ANY }, { break_item, POSED_ANY },
        { lose_items, POSED_ANY }, { lose_item, POSED_ANY },
        { shorten_scratch, POSED_ANY } };

    *faults = FAULTS;
    return (sizeof(FAULTS) / sizeof(*FAULTS));
}
