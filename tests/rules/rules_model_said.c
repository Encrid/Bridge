/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "rules_model.h"

/* Each read of the holders gives those that the model has. */
static bool judge_holders(const model_t *m, rules_try_t *t)
{
    const plan_record_t *k;
    uint32_t at = 0;

    for (uint32_t i = 0; i < m->held_count; i++) {
        k = model_find_record(&at, "holders");
        if (!k || memcmp(k->arg, m->held[i].arg, sizeof(k->arg)))
            return (kept_fail(t, "read %u of the holders gives %u, sum %u, "
                "and the model %u, sum %u", i, k ? k->arg[0] : 0,
                k ? k->arg[1] : 0, m->held[i].arg[0], m->held[i].arg[1]));
    }
    return (true);
}

/* Adds the numbers that follow a text in the records of a step. */
static uint32_t add_said(const char *text)
{
    const char *at;
    uint32_t sum = 0;

    for (uint32_t i = 0; i < plan_heard.count && i < PLAN_HEARD; i++) {
        at = strstr(plan_heard.r[i].text, text);
        if (at)
            sum += (uint32_t)strtoul(at + strlen(text), nullptr, 10);
    }
    return (sum);
}

/*
** The records of a barrier count each edit of a dead entity, and each
** destroy of an id that no spawn or clone gave yet.
*/
static bool judge_strays(const model_t *m, rules_try_t *t)
{
    const uint32_t n = add_said("changes nothing with ");
    const uint32_t barred = add_said("Left as they were: ");

    return ((n >= m->strays && n <= m->strays + m->strays_most
        && barred == m->barred) || kept_fail(t, "the records count %u edits "
            "of nothing and %u of ids to come, and the model %u, or %u more, "
            "and %u", n, barred, m->strays, m->strays_most, m->barred));
}

/* Each message that an observer hears, with its place in the list. */
static bool judge_heard(const model_t *m, uint32_t i, rules_try_t *t)
{
    char name[16] = "heard a";
    const plan_record_t *k;
    uint32_t at = 0;
    uint32_t n = 0;

    name[6] = (char)('a' + i);
    for (uint32_t s = 0; s < m->sent_count; s++) {
        if (m->sent[s].arg[0] != m->watchers[i].type[0])
            continue;
        k = model_find_record(&at, name);
        if (!k || k->arg[1] != m->sent[s].arg[1])
            return (kept_fail(t, "'%s' hears %u at place %u, and the model "
                "sent %u", name, k ? k->arg[1] : 0, n, m->sent[s].arg[1]));
        n++;
    }
    return (!model_find_record(&at, name) || kept_fail(t, "'%s' hears more "
        "than the %u messages", name, n));
}

/* Holds what the observers and the holders say against the model. */
bool model_judge_said(model_t *m, rules_try_t *t)
{
    bool ok = judge_holders(m, t) && judge_strays(m, t);

    for (uint32_t i = 0; ok && i < m->watcher_count; i++)
        ok = m->watchers[i].events == BRIDGE_ON_MESSAGE
            ? judge_heard(m, i, t) : model_judge_told(m, i, t);
    return (ok);
}
