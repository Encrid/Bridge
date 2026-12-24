/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "rules_word.h"

static void declare(word_plan_t *q, rules_rng_t *r, abi_decl_t d,
    uint32_t types)
{
    word_base(q, r, types);
    snprintf(q->p.name, sizeof(q->p.name), "plan:New%u", rules_below(r, 4));
    d.name = q->p.name;
    (void)abi_declare_plan(&q->p, &d, 0);
    q->blob = q->p.blob_count - 1;
}

void word_make_struct(word_plan_t *q, rules_rng_t *r)
{
    declare(q, r, abi_pos(""), 0);
}

void word_make_tag(word_plan_t *q, rules_rng_t *r)
{
    declare(q, r, abi_tag(""), 0);
}

/* A type that the anchor of the world declares the same way. */
void word_make_again(word_plan_t *q, rules_rng_t *r)
{
    abi_decl_t d;

    word_base(q, r, 0);
    snprintf(q->p.name, sizeof(q->p.name), "plan:Shared%u",
        rules_below(r, 3));
    d = abi_pos(q->p.name);
    (void)abi_declare_plan(&q->p, &d, 0);
}

/* An enum of the anchor, whose text is also the text of a bitmask. */
void word_make_kinds(word_plan_t *q, rules_rng_t *r)
{
    const abi_decl_t d = abi_kinds();

    word_base(q, r, 0);
    snprintf(q->p.name, sizeof(q->p.name), "%s", d.name);
    (void)abi_declare_plan(&q->p, &d, 0);
}

void word_make_message(word_plan_t *q, rules_rng_t *r)
{
    abi_decl_t d = abi_pos("");

    d.storage = BRIDGE_MESSAGE;
    declare(q, r, d, 0);
}

void word_make_single(word_plan_t *q, rules_rng_t *r)
{
    abi_decl_t d = abi_pos("");

    d.storage = BRIDGE_SINGLETON;
    declare(q, r, d, 0);
}

/* A module that declares the 2 types of a storage that the budget holds. */
static void fill(word_plan_t *q, rules_rng_t *r, enum word_type first,
    const char *second)
{
    abi_decl_t d = abi_pos(second);

    word_base(q, r, 1u << first);
    d.storage = first == WORD_SET ? BRIDGE_SPARSE_SET : BRIDGE_DIRECT_INDEXED;
    (void)abi_declare_plan(&q->p, &d, 0);
    snprintf(q->p.name, sizeof(q->p.name), "plan:New%u", rules_below(r, 4));
    d = abi_pos(q->p.name);
    (void)abi_declare_plan(&q->p, &d, 0);
}

void word_make_set(word_plan_t *q, rules_rng_t *r)
{
    fill(q, r, WORD_SET, "plan:SetB");
}

void word_make_direct(word_plan_t *q, rules_rng_t *r)
{
    fill(q, r, WORD_DIRECT, "plan:DirectB");
}

/* A type with a string. */
void word_make_text(word_plan_t *q, rules_rng_t *r)
{
    abi_decl_t d = abi_pos("");

    d.desc = "{ bridge_text_t t; }";
    declare(q, r, d, 0);
}

/* A type with a reference that clears or cascades. */
void word_make_link(word_plan_t *q, rules_rng_t *r)
{
    abi_decl_t d = abi_pos("");

    d.align = 8;
    d.desc = rules_below(r, 2) ? "{ bridge_ref_clear_t a; }"
        : "{ bridge_ref_cascade_t a; }";
    declare(q, r, d, 0);
}
