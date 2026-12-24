/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#define INPUTS_OWN
#include "rules_inputs.h"

/* The most items of a list that is read: a rule can state a false count. */
constexpr uint32_t MOST = 64;

static void note_value(enum bridge_setting_kind kind, const bridge_value_t *v)
{
    if (kind == BRIDGE_STRING)
        inputs_note_text(v->s);
    else if (kind == BRIDGE_BOOL)
        inputs_note(&v->b, sizeof(v->b));
    else if (kind == BRIDGE_INT || kind == BRIDGE_FLOAT)
        inputs_note(&v->i, sizeof(v->i));
}

static void note_setting(const bridge_setting_t *s)
{
    const bridge_setting_list_t *l = s->kind == BRIDGE_LIST ? s->v.l : nullptr;

    inputs_note_text(s->key);
    inputs_note(&s->kind, sizeof(s->kind));
    note_value(s->kind, &s->v);
    if (l)
        inputs_note(&l->count, sizeof(l->count));
    for (uint32_t i = 0; l && l->items && i < l->count && i < MOST; i++)
        note_value(l->item, &l->items[i]);
}

/* The name, the numbers and the settings of a module. */
static void note_artifact(const bridge_artifact_t *a)
{
    const bridge_module_config_t *c = &a->cfg;

    inputs_note_text(c->identity);
    inputs_note(&c->abi, 8);
    inputs_note(&c->element_limit, 58);
    inputs_note(&c->scratch, 36);
    inputs_note(&c->loss_count, sizeof(c->loss_count));
    inputs_note(&c->setting_count, sizeof(c->setting_count));
    for (uint32_t i = 0; c->settings && i < c->setting_count && i < MOST; i++)
        note_setting(&c->settings[i]);
}

int inputs_load(bridge_world_t *w, const bridge_artifact_t *a)
{
    if (a)
        note_artifact(a);
    return (bridge_load(w, a));
}

int inputs_reload(bridge_world_t *w, const bridge_artifact_t *a,
    uint32_t count)
{
    for (uint32_t i = 0; a && i < count && i < MOST; i++)
        note_artifact(&a[i]);
    return (bridge_reload(w, a, count));
}
