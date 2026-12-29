/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "rules_model.h"

/* Gives the next record of a text from *at, or null. */
const plan_record_t *model_find_record(uint32_t *at, const char *text)
{
    while (*at < plan_heard.count && *at < PLAN_HEARD) {
        ++*at;
        if (!strcmp(plan_heard.r[*at - 1].text, text))
            return (&plan_heard.r[*at - 1]);
    }
    return (nullptr);
}

/* Reads what an observer says of a trigger, and of the value that went. */
static model_trigger_t read_trigger(const model_t *m, const plan_record_t *k,
    char letter)
{
    char gone[16] = "removed a";
    model_trigger_t one = { .events = k->arg[0], .e = UINT32_MAX };

    for (uint32_t e = 0; e < m->count; e++)
        if ((uint32_t)m->made[e] == k->arg[1])
            one.e = e;
    gone[8] = letter;
    if (k + 1 >= plan_heard.r + plan_heard.count || strcmp(k[1].text, gone))
        return (one);
    one.held = k[1].arg[0];
    one.value = k[1].arg[1];
    return (one);
}

/* Tells if the trigger said is the one that the model has. A name can fade. */
static bool is_same(const model_trigger_t *has, const model_trigger_t *said)
{
    return (has->e == said->e && has->events == said->events
        && has->held == said->held && (has->value == said->value
        || (has->fades && !said->value)));
}

/* Puts the loose trigger that is one at the place n, if there is one. */
static void put_loose(model_watcher_t *k, uint32_t n,
    const model_trigger_t *one)
{
    model_trigger_t was = k->told[n];

    for (uint32_t i = n; i < k->told_count && k->told[i].loose; i++) {
        if (!is_same(&k->told[i], one))
            continue;
        k->told[n] = k->told[i];
        k->told[i] = was;
        return;
    }
}

/* Whether the world has fewer triggers of an entity from here than the model. */
static bool is_told_less(const model_t *m, const model_watcher_t *k,
    uint32_t n, uint32_t at, const char *text)
{
    const plan_record_t *said = model_find_record(&at, text);
    const uint32_t index = (uint32_t)m->made[k->told[n].e];
    uint32_t told = 0;
    uint32_t want = 0;

    for (uint32_t i = n + 1; i < k->told_count; i++)
        want += k->told[i].e == k->told[n].e;
    while (said) {
        told += said->arg[1] == index;
        said = model_find_record(&at, text);
    }
    return (told < want);
}

/*
** Bridge makes 1 trigger of 2 that follow one another, of 1 entity. The order
** of the loose ones is not known before, so they join here. 2 that are the same
** join only if the world has fewer: a list can span 2 barriers.
*/
static void join_next(const model_t *m, model_watcher_t *k, uint32_t n,
    const model_trigger_t *one, uint32_t at, const char *text)
{
    model_trigger_t *to = &k->told[n];
    uint32_t i = n + 1;
    bool next = true;

    while (i < k->told_count && (k->told[i].e != to->e
        || !(to->loose || k->told[i].loose))) {
        next = next && k->told[i].e != to->e;
        i++;
    }
    if (i >= k->told_count || to->e != one->e || (is_same(to, one)
        && !(next && is_told_less(m, k, n, at, text)))
        || (to->events | k->told[i].events) != one->events)
        return;
    to->events = one->events;
    to->held = k->told[i].held ? k->told[i].held : to->held;
    to->value = k->told[i].held ? k->told[i].value : to->value;
    to->fades = k->told[i].held ? k->told[i].fades : to->fades;
    k->told_count--;
    memmove(&k->told[i], &k->told[i + 1], (k->told_count - i)
        * sizeof(*k->told));
}

/* Holds the triggers of observer i against the model, in their order. */
bool model_judge_told(model_t *m, uint32_t i, rules_try_t *t)
{
    model_watcher_t *k = &m->watchers[i];
    char text[8] = "told a";
    const plan_record_t *said;
    model_trigger_t one;
    uint32_t at = 0;

    text[5] = (char)('a' + i);
    for (uint32_t n = 0; n < k->told_count; n++) {
        said = model_find_record(&at, text);
        if (!said)
            return (kept_fail(t, "'%s' %u times, and the model %u", text, n,
                k->told_count));
        one = read_trigger(m, said, text[5]);
        put_loose(k, n, &one);
        join_next(m, k, n, &one, at, text);
        if (!is_same(&k->told[n], &one))
            return (kept_fail(t, "'%s' at %u: entity %u, events %u, held %u, "
                "value %u, and the model %u, %u, %u, %u", text, n, one.e,
                one.events, one.held, one.value, k->told[n].e,
                k->told[n].events, k->told[n].held, k->told[n].value));
    }
    return (!model_find_record(&at, text) || kept_fail(t, "'%s' more than "
        "%u times", text, k->told_count));
}
