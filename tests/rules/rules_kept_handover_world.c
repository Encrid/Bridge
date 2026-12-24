/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdlib.h>
#include <string.h>

#include "rules_kept_handover.h"

static const char *const KEYS[HANDOVER_SETTINGS] = { "count", "doomed",
    "fails", "first", "given", "grown", "heard", "undone" };

int handover_load(handover_t *s, bool reload)
{
    bridge_setting_t given[HANDOVER_SETTINGS];
    bridge_artifact_t a;

    for (uint32_t i = 0; i < HANDOVER_SETTINGS; i++)
        given[i] = (bridge_setting_t){ KEYS[i], BRIDGE_INT, {},
            { .i = s->given[i] } };
    if (s->plain) {
        host_state_plain(&a, "handover:handover@0.1.0", nullptr);
        host_name_module(&a, s->missing ? "missing" : "handover");
    } else {
        host_state_guarded(&a, "handover:handover@0.1.0", "handover");
    }
    a.cfg.reloadable = BRIDGE_TRUE;
    a.cfg.hot_reload = BRIDGE_TRUE;
    a.cfg.spawns = HANDOVER_SPAWNS;
    a.cfg.settings = given;
    a.cfg.setting_count = HANDOVER_SETTINGS;
    return (reload ? bridge_reload(s->w.h.w, &a, 1)
        : bridge_load(s->w.h.w, &a));
}

/* Takes the lines of a word: an entity that is made, a copy, or one gone. */
static void learn_word(handover_t *s, const char *word)
{
    const plan_record_t *k;
    uint32_t index;
    uint64_t id;

    for (uint32_t i = 0; i < plan_heard.count && i < PLAN_HEARD; i++) {
        k = &plan_heard.r[i];
        index = (k->arg[0] & 0xffff) % HANDOVER_IDS;
        id = (uint64_t)(k->arg[0] >> 16) << 32 | index;
        if (strcmp(k->text, word) || (*word == 'g' && s->ids[index] != id))
            continue;
        s->ids[index] = id;
        s->value[index] = *word == 'm' ? k->arg[1] : 0;
        s->source[index] = *word == 'c' ? k->arg[1] % HANDOVER_IDS : 0;
    }
}

/*
** The lines of the old instance come before those of the new one, so what is
** gone comes last here. A copy has the value of its source after the call.
*/
void handover_learn(handover_t *s, bool copies)
{
    const uint32_t *value;

    learn_word(s, "made");
    learn_word(s, copies ? "copy" : "made");
    learn_word(s, "gone");
    for (uint32_t i = 1; i < HANDOVER_IDS; i++) {
        value = &s->value[s->source[i]];
        if (s->source[i])
            s->value[i] = *value ? *value : HANDOVER_EMPTY;
        s->source[i] = 0;
    }
    s->type = plan_find_type(s->w.h.w, "handover:Num");
    plan_forget();
}

bool handover_judge(const handover_t *s, uint32_t more, const char *when,
    rules_try_t *t)
{
    uint32_t value;
    uint32_t got;
    int want;
    int gave;

    for (uint32_t i = 1; i < HANDOVER_IDS; i++) {
        if (!s->ids[i])
            continue;
        got = 0;
        want = s->value[i] ? s->value[i] != HANDOVER_EMPTY : BRIDGE_READ_DEAD;
        value = want == 1 ? s->value[i] + more : 0;
        gave = bridge_read_value(s->w.h.w, s->ids[i], s->type,
            (bridge_buffer_t){ &got, sizeof(got) });
        if (gave != want || got != value)
            return (kept_fail(t, "%s: entity %u gives %d and %u, not %d and "
                "%u", when, i, gave, got, want, value));
    }
    return (true);
}

bool handover_retake(handover_t *s, const char *when, rules_try_t *t)
{
    rules_bytes_t was = rules_take(s->w.h.w, -1);
    rules_bytes_t now = {};
    bool ok = was.len > 0 && !bridge_apply_image(s->w.h.w, was.at,
        (uint64_t)was.len);

    if (ok)
        now = rules_take(s->w.h.w, -1);
    ok = ok ? rules_same(was, now, t, when) : kept_fail(t, "%s: the image "
        "is refused: %s", when, plan_heard.error);
    free(was.at);
    free(now.at);
    return (ok);
}
