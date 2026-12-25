/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "rules_word.h"

/* The name, the layout and the storage of each type, by enum word_type. */
typedef struct {
    const char *name;
    const char *desc;
    uint32_t size;
    uint32_t align;
    uint32_t storage;
} word_layout_t;

static const word_layout_t LAYOUTS[WORD_TYPES] = {
    { "plan:Pos", ABI_POS_DESC, 8, 4, BRIDGE_TABLE },
    { "plan:Flag", nullptr, 0, 1, BRIDGE_TABLE },
    { "plan:List", "{ struct { bridge_items_t head; uint16_t items[4]; } l; }",
        16, 4, BRIDGE_TABLE },
    { "plan:Ref", "{ bridge_ref_clear_t a; bridge_ref_keep_t b; }", 16, 8,
        BRIDGE_TABLE },
    { "plan:Note", ABI_POS_DESC, 8, 4, BRIDGE_MESSAGE },
    { "plan:Tick", nullptr, 0, 1, BRIDGE_MESSAGE },
    { "plan:Set", ABI_POS_DESC, 8, 4, BRIDGE_SPARSE_SET },
    { "plan:One", ABI_POS_DESC, 8, 4, BRIDGE_SINGLETON },
    { "plan:Direct", ABI_POS_DESC, 8, 4, BRIDGE_DIRECT_INDEXED },
    { "plan:Mute", ABI_POS_DESC, 8, 4, BRIDGE_TABLE }
};

/*
** Declares Pos, Flag and the types of the bits, then the system act, which
** states each of them but Mute as a change.
*/
void word_base(word_plan_t *q, [[maybe_unused]] rules_rng_t *r,
    uint32_t types)
{
    abi_sub_t act = abi_sub("act", 0, 0);
    abi_decl_t d;

    act.term_count = 0;
    for (uint32_t i = 0; i < WORD_TYPES; i++) {
        if (i > WORD_FLAG && !(types >> i & 1))
            continue;
        d = LAYOUTS[i].size ? abi_pos(LAYOUTS[i].name)
            : abi_tag(LAYOUTS[i].name);
        d.desc = LAYOUTS[i].desc;
        d.size = LAYOUTS[i].size;
        d.align = LAYOUTS[i].align;
        d.storage = LAYOUTS[i].storage;
        q->slot[i] = abi_declare_plan(&q->p, &d, 0);
        if (i != WORD_MUTE)
            act.changes[act.change_count++] = q->slot[i];
    }
    abi_subscribe_plan(&q->p, &act, 0);
}

/* Adds a call by its words: the entry is the first, then when it comes. */
void word_add(word_plan_t *q, uint32_t when, const int64_t *words,
    uint32_t count)
{
    abi_step_t s = { .count = count + 1 };

    s.words[0] = words[0];
    s.words[1] = when;
    memcpy(&s.words[2], &words[1], (count - 1) * sizeof(*words));
    abi_step(&q->p, &s);
}
