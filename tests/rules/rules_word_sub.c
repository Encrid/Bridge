/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "rules_word.h"

/*
** Adds a system or an observer of 2 terms. Its changes and what it runs
** after are blobs, so a fault can spoil a word of each.
*/
static void add_sub(word_plan_t *q, const char *name, uint32_t events,
    const bridge_term_t *terms)
{
    const uint32_t len = (uint32_t)strlen(name);
    const uint32_t zero = 0;
    const uint32_t first = q->p.blob_count;
    const int64_t at = abi_blob(&q->p, name, len);
    const int64_t phase = abi_blob(&q->p, "update", 6);
    const int64_t changes = abi_blob(&q->p, &zero, sizeof(zero));
    const int64_t before = events ? 0 : abi_blob(&q->p, &zero, sizeof(zero));

    snprintf(q->sub, sizeof(q->sub), "%s", name);
    q->blob = first;
    q->terms = q->p.blob_count;
    (void)abi_blob(&q->p, terms, 2 * sizeof(*terms));
    if (events)
        word_add(q, 0, (int64_t[11]){ ABI_OBSERVE,
            sizeof(bridge_observer_statement_t), at, len, events,
            ABI_BLOB | q->terms, events == BRIDGE_ON_MESSAGE ? 1 : 2, changes,
            1, 0, 0 }, 11);
    else
        word_add(q, 0, (int64_t[14]){ ABI_ADD_SYSTEM,
            sizeof(bridge_system_statement_t), at, len, phase, 6,
            ABI_BLOB | q->terms, 2, changes, 1, before, 1, BRIDGE_IDLE_RUN,
            BRIDGE_RUN_SHARED }, 14);
    q->p.systems++;
}

static void add_terms(word_plan_t *q, rules_rng_t *r, uint32_t events,
    const uint32_t *what)
{
    const bridge_term_t terms[2] = { { q->slot[what[0]], BRIDGE_READ,
        (enum bridge_oper)what[1], 0 }, { q->slot[what[2]], BRIDGE_READ,
        (enum bridge_oper)what[3], 0 } };

    add_sub(q, abi_free_name(&q->p, r, events), events, terms);
}

void word_make_system(word_plan_t *q, rules_rng_t *r)
{
    word_base(q, r, 1u << WORD_REF | 1u << WORD_NOTE | 1u << WORD_ONE
        | 1u << WORD_DIRECT);
    add_terms(q, r, 0, (uint32_t[4]){ WORD_POS, BRIDGE_AND, WORD_FLAG,
        BRIDGE_AND });
}

/* A system with no term, which walks nothing. */
void word_make_termless(word_plan_t *q, rules_rng_t *r)
{
    word_make_system(q, r);
    q->p.steps[q->p.step_count - 1].words[8] = 0;
}

/* A system with no term, no change and no order: only its phase can fail. */
void word_make_alone(word_plan_t *q, rules_rng_t *r)
{
    int64_t *words;

    word_make_termless(q, r);
    words = q->p.steps[q->p.step_count - 1].words;
    words[10] = 0;
    words[12] = 0;
}

/* A system after the observer hear. */
void word_make_second(word_plan_t *q, rules_rng_t *r)
{
    bridge_term_t terms[2] = { { 0, BRIDGE_READ, BRIDGE_AND, 0 },
        { 0, BRIDGE_READ, BRIDGE_AND, 0 } };

    word_base(q, r, 0);
    terms[0].slot = q->slot[WORD_POS];
    terms[1].slot = q->slot[WORD_FLAG];
    add_sub(q, "hear", BRIDGE_ON_ATTACH, terms);
    add_sub(q, "look", 0, terms);
    q->p.ran = "ran look";
}

/* A system that skips a frame with no row of its 1 selecting term. */
void word_make_skip(word_plan_t *q, rules_rng_t *r)
{
    word_base(q, r, 0);
    add_terms(q, r, 0, (uint32_t[4]){ WORD_POS, BRIDGE_OPTIONAL, WORD_FLAG,
        BRIDGE_AND });
    q->p.steps[q->p.step_count - 1].words[13] = BRIDGE_IDLE_SKIP;
    q->p.ran = nullptr;
}

void word_make_group(word_plan_t *q, rules_rng_t *r)
{
    word_base(q, r, 1u << WORD_SET);
    add_terms(q, r, 0, (uint32_t[4]){ WORD_POS, BRIDGE_OR, WORD_FLAG,
        BRIDGE_OR });
}

void word_make_changed(word_plan_t *q, rules_rng_t *r)
{
    word_base(q, r, 1u << WORD_SET);
    add_terms(q, r, 0, (uint32_t[4]){ WORD_POS, BRIDGE_CHANGED, WORD_SET,
        BRIDGE_AND });
}

void word_make_target(word_plan_t *q, rules_rng_t *r)
{
    word_base(q, r, 1u << WORD_REF);
    add_terms(q, r, 0, (uint32_t[4]){ WORD_REF, BRIDGE_AND, WORD_POS,
        BRIDGE_TARGET_AND });
}

/* The target term, and then 1 more term. */
void word_make_follow(word_plan_t *q, rules_rng_t *r)
{
    bridge_term_t more = { 0, BRIDGE_READ, BRIDGE_AND, 0 };

    word_base(q, r, 1u << WORD_REF | 1u << WORD_MUTE);
    add_terms(q, r, 0, (uint32_t[4]){ WORD_REF, BRIDGE_AND, WORD_POS,
        BRIDGE_TARGET_AND });
    more.slot = q->slot[WORD_MUTE];
    memcpy(q->p.blobs[q->terms] + 2 * sizeof(more), &more, sizeof(more));
    q->p.blob_len[q->terms] = 3 * sizeof(more);
    q->p.steps[q->p.step_count - 1].words[8] = 3;
}

void word_make_observer(word_plan_t *q, rules_rng_t *r)
{
    word_base(q, r, 1u << WORD_REF | 1u << WORD_NOTE);
    add_terms(q, r, 1 + rules_below(r, 7), (uint32_t[4]){ WORD_POS,
        BRIDGE_AND, WORD_FLAG, BRIDGE_AND });
}

/* The hearer of a message. */
void word_make_hearer(word_plan_t *q, rules_rng_t *r)
{
    word_base(q, r, 1u << WORD_NOTE);
    add_terms(q, r, BRIDGE_ON_MESSAGE, (uint32_t[4]){ WORD_NOTE, BRIDGE_AND,
        WORD_POS, BRIDGE_AND });
}
