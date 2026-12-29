/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdlib.h>
#include <string.h>

#include "rules_kept_handover.h"

static const char *const KEYS[HANDOVER_SETTINGS] = { "again", "count",
    "doomed", "fails", "first", "given", "grown", "heard", "sent", "undone" };

static void state(const handover_t *s, bool second, bridge_setting_t *given,
    bridge_artifact_t *a)
{
    for (uint32_t i = 0; i < HANDOVER_SETTINGS; i++)
        given[i] = (bridge_setting_t){ KEYS[i], BRIDGE_INT, {},
            { .i = s->given[i] } };
    if (s->plain) {
        host_state_plain(a, "handover:handover@0.1.0", nullptr);
        host_name_module(a, s->missing ? "missing" : "handover");
    } else {
        host_state_guarded(a, second ? "handover:second@0.1.0"
            : "handover:handover@0.1.0", second ? "handover-second"
            : "handover");
    }
    a->cfg.on_error = s->fatal ? BRIDGE_FAIL : BRIDGE_SKIP;
    a->cfg.reloadable = BRIDGE_TRUE;
    a->cfg.hot_reload = BRIDGE_TRUE;
    a->cfg.spawns = HANDOVER_SPAWNS;
    a->cfg.settings = given;
    a->cfg.setting_count = HANDOVER_SETTINGS;
}

int handover_load(handover_t *s, bool reload)
{
    bridge_setting_t given[2][HANDOVER_SETTINGS];
    bridge_artifact_t a[2];

    state(s, s->second, given[0], &a[0]);
    if (s->paired)
        state(s, true, given[1], &a[1]);
    if (reload)
        return (bridge_reload(s->w.h.w, a, 1 + s->paired));
    return (bridge_load(s->w.h.w, &a[0]) || (s->paired
        && bridge_load(s->w.h.w, &a[1])) || plan_leave(&s->w));
}

/*
** Takes the lines of a word: an entity that is made, a copy, a copy of a copy
** that is void, a copy with less, or one that is gone. The `shutdown` of the
** old instance can kill each entity, but not a copy of the new one.
*/
static void learn_word(handover_t *s, const char *word)
{
    const plan_record_t *k;
    uint32_t index;
    uint64_t id;

    for (uint32_t i = 0; i < plan_heard.count && i < PLAN_HEARD; i++) {
        k = &plan_heard.r[i];
        index = (k->arg[0] & 0xffff) % HANDOVER_IDS;
        id = (uint64_t)(k->arg[0] >> 16) << 32 | index;
        if (strcmp(k->text, word) || (strchr("glk", *word)
            && s->ids[index] != id) || (*word == 'k' && (s->twin[index]
            || s->value[index] == HANDOVER_EMPTY)))
            continue;
        s->less[index] = *word == 'l';
        if (*word == 'l')
            continue;
        s->ids[index] = id;
        s->value[index] = *word == 'm' ? k->arg[1] : *word == 'v'
            ? HANDOVER_EMPTY : 0;
        s->source[index] = *word == 'c' ? k->arg[1] % HANDOVER_IDS : 0;
        s->twin[index] = s->source[index];
    }
}

/*
** The lines of the old instance come before those of the new one, so what is
** gone comes last here. A copy has the value of its source after the call.
*/
void handover_learn(handover_t *s, bool copies)
{
    static const char *const WORDS[6] = { "made", "kill", "copy", "void",
        "less", "gone" };
    const uint32_t *value;

    for (uint32_t i = 0; i < (copies ? 6u : 2u); i++)
        learn_word(s, WORDS[i]);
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

static int64_t read_items(const handover_t *s, uint32_t index,
    const void **items)
{
    const uint32_t type = plan_find_type(s->w.h.w, "handover:Pack");

    return (bridge_read_list(s->w.h.w, (bridge_list_ref_t){ s->ids[index],
        type, 0 }, items, nullptr));
}

/* A copy has the items of its source, or no list if it lost it. */
bool handover_judge_items(const handover_t *s, const char *when,
    rules_try_t *t)
{
    const void *was = nullptr;
    const void *items = nullptr;
    int64_t want;
    int64_t got;

    for (uint32_t i = 1; i < HANDOVER_IDS; i++) {
        if (!s->twin[i] || !s->value[i] || s->value[i] == HANDOVER_EMPTY)
            continue;
        want = s->less[i] ? -1 : read_items(s, s->twin[i], &was);
        got = read_items(s, i, &items);
        if (got != want || (got > 0 && memcmp(items, was,
            (size_t)got * sizeof(uint32_t))))
            return (kept_fail(t, "%s: copy %u of %u has %d items, not the %d "
                "of its source", when, i, s->twin[i], (int)got, (int)want));
    }
    return (true);
}

void handover_note(handover_t *s)
{
    s->last = rules_take(s->w.h.w, -1);
    s->since = bridge_read_tick(s->w.h.w);
}

bool handover_retake(handover_t *s, const char *when, rules_try_t *t)
{
    rules_bytes_t was = rules_take(s->w.h.w, -1);
    const bool noted = s->last.len > 0;
    rules_bytes_t more = noted ? rules_take(s->w.h.w, s->since)
        : (rules_bytes_t){};
    const rules_bytes_t *from = noted ? &s->last : &was;
    rules_bytes_t now = {};
    bool ok = was.len > 0 && !bridge_apply_image(s->w.h.w, from->at,
        (uint64_t)from->len) && (!noted || (more.len > 0
        && !bridge_apply_image(s->w.h.w, more.at, (uint64_t)more.len)));

    if (ok)
        now = rules_take(s->w.h.w, -1);
    ok = ok ? rules_same(was, now, t, when) : kept_fail(t, "%s: an image or "
        "a delta is refused: %s", when, plan_heard.error);
    free(was.at);
    free(more.at);
    free(s->last.at);
    s->last = (rules_bytes_t){};
    free(now.at);
    return (ok);
}
