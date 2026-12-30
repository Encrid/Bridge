/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#define INPUTS_OWN
#include "rules_plan.h"
#include "rules_inputs_copy.h"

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
    inputs_block_t *copies = nullptr;
    int got;

    if (a)
        note_artifact(a);
    inputs_drop(w);
    inputs_drop_first(w);
    got = bridge_load(w, inputs_copy_artifacts(&copies, a, 1));
    if (!got)
        inputs_tell_story(w, a, 1, false);
    inputs_spoil(&copies);
    return (got);
}

/*
** After each reload, taken with so many modules or refused with 0. A new world
** takes the image of the world, and a delta: inputs_meet_peer. In the seeds that
** move their worlds, the world then takes its own image. It does so last, as an
** apply marks each row as changed, and the delta would hide a mark that is not
** there.
*/
static void judge_reload(bridge_world_t *w, const bridge_artifact_t *a,
    uint32_t count, uint32_t dropped)
{
    plan_turn_libraries(PLAN_BESIDE, false);
    if (count) {
        inputs_leave_orphans(w, a, count, dropped);
        plan_turn_libraries(PLAN_BESIDE, true);
    }
    inputs_meet_peer(w, count ? INPUTS_NEW : INPUTS_KEPT);
    plan_turn_libraries(PLAN_BESIDE, true);
    if (inputs_moves() && inputs_reads(w))
        inputs_judge_image(w);
}

int inputs_reload(bridge_world_t *w, const bridge_artifact_t *a,
    uint32_t count)
{
    inputs_block_t *copies = nullptr;
    const uint32_t dropped = inputs_find_dropped(w, a, count);
    const bool reads = inputs_reads(w);
    bool calm;
    int got;

    for (uint32_t i = 0; a && i < count && i < MOST; i++)
        note_artifact(&a[i]);
    inputs_drop(w);
    inputs_note_reload(w);
    calm = inputs_keep_since(w, reads);
    got = bridge_reload(w, inputs_copy_artifacts(&copies, a, count), count);
    if (!got)
        inputs_tell_story(w, a, count, true);
    else if (calm)
        calm = inputs_end_calm();
    if (!calm && (!got || inputs_reads(w)))
        judge_reload(w, a, got ? 0 : count, dropped);
    inputs_spoil(&copies);
    return (got);
}
