/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "module.h"

static_assert((int)BRIDGE_GIVEN_BOOL == (int)BRIDGE_BOOL);
static_assert((int)BRIDGE_GIVEN_INT == (int)BRIDGE_INT);
static_assert((int)BRIDGE_GIVEN_FLOAT == (int)BRIDGE_FLOAT);
static_assert((int)BRIDGE_GIVEN_TEXT == (int)BRIDGE_STRING);
static_assert((int)BRIDGE_GIVEN_LIST == (int)BRIDGE_LIST);

static uint32_t put_text(module_given_t *c, const char *text, uint32_t *len)
{
    uint32_t at = c->texts;

    *len = (uint32_t)strlen(text);
    memcpy(c->base + at, text, *len);
    c->texts += *len;
    return (at);
}

static bridge_given_value_t give_value(module_given_t *c,
    enum bridge_setting_kind kind, bridge_value_t v)
{
    bridge_given_value_t g = {};

    switch (kind) {
        case BRIDGE_BOOL:
            g.b = v.b ? 1 : 0;
            break;
        case BRIDGE_INT:
            g.i = v.i;
            break;
        case BRIDGE_FLOAT:
            g.f = v.f;
            break;
        default:
            g.text.at = put_text(c, v.s, &g.text.len);
    }
    return (g);
}

static void give_list(module_given_t *c, const bridge_setting_t *s,
    bridge_given_t *g)
{
    const bridge_setting_list_t *l = s->v.l;
    bridge_given_value_t *items = (bridge_given_value_t *)(c->base
        + c->items);

    g->item = (enum bridge_given_kind)l->item;
    g->v.list.at = c->items;
    g->v.list.count = l->count;
    c->items += (uint32_t)sizeof(*items) * l->count;
    for (uint32_t i = 0; i < l->count; i++)
        items[i] = give_value(c, l->item, l->items[i]);
}

static bridge_given_t give_one(module_given_t *c, const bridge_setting_t *s)
{
    bridge_given_t g = { .kind = (enum bridge_given_kind)s->kind };

    g.key = put_text(c, s->key, &g.key_len);
    if (s->kind == BRIDGE_LIST)
        give_list(c, s, &g);
    else
        g.v = give_value(c, s->kind, s->v);
    return (g);
}

void module_give_settings(module_t *m, const bridge_module_config_t *cfg)
{
    bridge_header_t *h = (bridge_header_t *)m->priv;
    bridge_given_t *list = (bridge_given_t *)(m->priv + m->scratch);
    uint32_t count = cfg->setting_count;
    module_given_t c = { m->priv, m->scratch, 0 };

    c.items += (uint32_t)sizeof(*list) * count;
    c.texts = c.items + (uint32_t)(sizeof(bridge_given_value_t)
        * module_count_items(cfg));
    for (uint32_t i = 0; i < count; i++)
        list[i] = give_one(&c, &cfg->settings[i]);
    h->settings = count ? m->scratch : 0;
    h->setting_count = count;
    h->scratch_used = ((c.texts - m->scratch) + 7u) & ~7u;
}
