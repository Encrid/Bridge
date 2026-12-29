/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "rules_plan.h"
#include "rules_refused.h"

static const char QUEUED[] = "queued:queued@0.1.0";
static const char GONE[] = "gone:gone@0.1.0";

enum { SEEN = RULES_TYPES, UNKNOWN };

/* The bad edit of each trial: its kind, its type, its id and its value. */
typedef struct {
    uint32_t kind;
    uint32_t type;
    uint32_t id;
    uint32_t text[2];
    bool value;
} refused_edit_t;

enum { EDIT_LIST, EDIT_MODULE, EDIT_MANY, EDIT_BAD };

static const refused_edit_t EDITS[] = {
    [EDIT_BAD] = { BRIDGE_EDIT_ATTACH, UNKNOWN, 1, {}, false },
    { 9, RULES_POS, 1, {}, false },
    { BRIDGE_EDIT_ATTACH, RULES_LABEL, 1, { 8, 1 << 20 }, true },
    { BRIDGE_EDIT_ATTACH, RULES_LABEL, 1, { 0, 5 }, true },
    { BRIDGE_EDIT_ATTACH, RULES_POS, 0, {}, false },
    { BRIDGE_EDIT_ATTACH, RULES_WORLD, 1, {}, false },
    { BRIDGE_EDIT_ATTACH, RULES_MARK, 1, {}, true },
    { BRIDGE_EDIT_ATTACH, SEEN, 1, {}, false },
    { BRIDGE_EDIT_DETACH, RULES_POS, 0, {}, false },
    { BRIDGE_EDIT_DETACH, SEEN, 1, {}, false },
    { BRIDGE_EDIT_DESTROY, RULES_POS, 0, {}, false },
    { BRIDGE_EDIT_TOGGLE, RULES_POS, 1, {}, false },
    { BRIDGE_EDIT_TOGGLE, RULES_LIT, 0, {}, false },
    { BRIDGE_EDIT_SEND, RULES_POS, 1, {}, false },
    { BRIDGE_EDIT_SEND, RULES_POS, 0, {}, false }
};

static uint32_t find_type(refused_t *x, uint32_t type)
{
    if (type == SEEN)
        return (plan_find_type(x->s.h.w, "seen:Seen"));
    return (type == UNKNOWN ? 100'000 : x->s.types[type]);
}

/*
** 3 good edits, which change, make and clear a row, and then the bad one. The
** good ones before a string that does not fit give empty strings: the scratch
** then holds a value that Bridge would take for the bad one.
*/
static bool try_write(refused_t *x)
{
    static const int32_t v[3] = { 5, 6, 7 };
    static const bridge_text_t none = {};
    static bridge_edit_t e[1024];
    const refused_edit_t *bad = &EDITS[x->k->arg > EDIT_BAD ? x->k->arg
        : EDIT_BAD];
    bool seen = bad->type == SEEN;
    bool text = bad->value && bad->type == RULES_LABEL;
    uint32_t n = seen ? 1 : 4;

    for (uint32_t i = 0; i < 1024; i++)
        e[i] = (bridge_edit_t){ BRIDGE_EDIT_ATTACH, x->s.types[text
            ? RULES_LABEL : RULES_POS], x->s.ids[i % x->s.count], text
            ? (const void *)&none : v };
    e[1] = (bridge_edit_t){ BRIDGE_EDIT_DESTROY, 0, x->s.ids[0], nullptr };
    e[n - 1] = (bridge_edit_t){ bad->kind, find_type(x, bad->type), bad->id
        ? x->s.ids[1] : 0, bad->value ? (const void *)bad->text : nullptr };
    if (x->k->arg == EDIT_MANY)
        e[n - 1] = e[0];
    return (bridge_write(x->s.h.w, x->k->arg == EDIT_MODULE ? GONE : seen
        ? QUEUED : REFUSED_ME, x->k->arg == EDIT_LIST ? nullptr : e,
        x->k->arg == EDIT_MANY ? 1024 : n) == 1);
}

#define WRITE(name, says, at) \
    { "write-" name, "bridge_write", says, try_write, at, 0 }

static const refused_trial_t WRITES[] = {
    WRITE("list", "it gives no list", EDIT_LIST),
    WRITE("module", "no running module", EDIT_MODULE),
    WRITE("many", "its changes of", EDIT_MANY),
    WRITE("type", "which it did not declare", EDIT_BAD),
    WRITE("kind", "is no kind", EDIT_BAD + 1),
    WRITE("room", "does not fit in its scratch", EDIT_BAD + 2),
    WRITE("items", "and its room in the row holds", EDIT_BAD + 3),
    WRITE("attach-zero", "attach: the id 0 is no entity", EDIT_BAD + 4),
    WRITE("attach-singleton", "is a singleton, and its id", EDIT_BAD + 5),
    WRITE("attach-tag", "is a tag, and is handed", EDIT_BAD + 6),
    WRITE("attach-grant", "it may not attach", EDIT_BAD + 7),
    WRITE("detach-zero", "detach: the id 0 is no entity", EDIT_BAD + 8),
    WRITE("detach-grant", "it may not detach", EDIT_BAD + 9),
    WRITE("destroy-zero", "destroy: the id 0", EDIT_BAD + 10),
    WRITE("toggle-kept", "is kept as no toggle", EDIT_BAD + 11),
    WRITE("toggle-zero", "toggle: the id 0", EDIT_BAD + 12),
    WRITE("send-id", "send: a message is on no entity", EDIT_BAD + 13),
    WRITE("send-type", "is no message", EDIT_BAD + 14)
};

uint32_t refused_write_trials(const refused_trial_t **trials)
{
    *trials = WRITES;
    return (sizeof(WRITES) / sizeof(*WRITES));
}
