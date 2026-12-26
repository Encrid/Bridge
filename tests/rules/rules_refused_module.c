/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "refuser/refuser_calls.h"
#include "rules_refused.h"

static const char A_ID[] = "a:a@0.1.0";
static const char T_ID[] = "t:t@0.1.0";
static const char FEW_ID[] = "few:few@0.1.0";

/* An id of the range of few that its spawn did not hand out yet. */
constexpr uint64_t HELD = 1ull << 32 | (REFUSED_FEW + 3);

/* The call in the init of a load, after good work of each kind. */
static bool try_init(refused_t *x)
{
    const refused_given_t bad = { x->k->arg, REFUSER_START, 4, true, 0 };
    bridge_artifact_t a;

    refused_state(&a, T_ID, "refuser", &bad);
    return (bridge_load(x->s.h.w, &a));
}

/* The call in the reload of a module that runs. */
static bool try_reload(refused_t *x)
{
    const refused_given_t bad = { x->k->arg, REFUSER_START, 4, true, 0 };
    bridge_artifact_t a;

    refused_state(&a, A_ID, "refuser-a", &bad);
    a.cfg.persistent = 8192;
    return (bridge_reload(x->s.h.w, &a, 1));
}

/* A live entity that carries nothing of the module of the trial. */
static uint64_t find_live(const refused_t *x)
{
    int32_t at[3];
    uint32_t i = 0;

    while (i < x->s.count && bridge_read_value(x->s.h.w, x->s.ids[i],
        x->s.types[RULES_POS], (bridge_buffer_t){ at, sizeof(at) }) != 1)
        i++;
    return (i < x->s.count ? x->s.ids[i] : 0);
}

/*
** The call in a system, and in the twin the same act with a failure. The
** good barrier of a second frame takes the failure from the count again.
*/
static bool try_act(refused_t *x)
{
    const bool held = x->k->arg == REFUSER_LATER_ATTACH;
    const char *identity = held ? FEW_ID : T_ID;
    const refused_given_t given = { x->k->arg, REFUSER_ACT, 7, x->refuse,
        held ? HELD : find_live(x) };
    bridge_artifact_t a;
    bool ran;

    refused_state(&a, identity, held ? "refuser-few" : "refuser", &given);
    a.cfg.spawns = 3;
    ran = !bridge_load(x->s.h.w, &a);
    if (ran) {
        rules_frame(&x->s);
        rules_frame(&x->s);
        x->side = rules_take(x->s.h.w, -1);
        ran = !bridge_unload(x->s.h.w, identity);
    }
    rules_find_types(&x->s);
    return (ran);
}

#define AT(name, entry, says, call) \
    { "init-" name, entry, says, try_init, call, REFUSED_NOW }, \
    { "again-" name, entry, says, try_reload, call, REFUSED_FRAME }
#define ACT(name, entry, says, call) \
    { "act-" name, entry, says, try_act, call, REFUSED_BOTH }
#define EACH(name, entry, says, call) \
    AT(name, entry, says, call), ACT(name, entry, says, call)

static const refused_trial_t MODULE[] = {
    EACH("declare", "declare", "declare: what it states", REFUSER_DECLARE),
    AT("declare-grant", "declare", "it may not declare",
        REFUSER_DECLARE_GRANT),
    ACT("declare-late", "declare", "declare is called outside init",
        REFUSER_DECLARE_GRANT),
    EACH("add_system", "add_system", "add_system: what it states",
        REFUSER_ADD_SYSTEM),
    AT("add_system-twice", "add_system", "is registered twice",
        REFUSER_ADD_TWICE),
    ACT("add_system-late", "add_system", "add_system is called outside init",
        REFUSER_ADD_TWICE),
    EACH("observe", "observe", "observe: what it states", REFUSER_OBSERVE),
    EACH("spawn", "spawn", "between two barriers are used up",
        REFUSER_SPAWN),
    EACH("destroy", "destroy", "destroy: the id 0", REFUSER_DESTROY),
    EACH("attach-slot", "attach", "attach names slot 999",
        REFUSER_ATTACH_SLOT),
    EACH("attach-value", "attach", "attach: the value lies outside",
        REFUSER_ATTACH_VALUE),
    EACH("attach-items", "attach", "attach: the items of the list",
        REFUSER_ATTACH_ITEMS),
    EACH("detach", "detach", "detach names slot 999", REFUSER_DETACH),
    EACH("alloc", "alloc", "alloc: its persistent of", REFUSER_ALLOC),
    EACH("describe", "describe", "describe: what it states",
        REFUSER_DESCRIBE),
    EACH("find", "find", "find: what it states", REFUSER_FIND),
    EACH("queued", "queued", "queued: its room lies", REFUSER_QUEUED),
    EACH("holders", "holders", "holders: what it states", REFUSER_HOLDERS),
    EACH("clone", "clone", "clone: what it states", REFUSER_CLONE),
    EACH("clone-id", "clone", "clone: source 1 is the id 0",
        REFUSER_CLONE_ID),
    EACH("clone-short", "clone", "are short of 100 new ids",
        REFUSER_CLONE_SHORT),
    EACH("resize", "resize", "resize: what it states", REFUSER_RESIZE),
    EACH("resize-room", "resize", "is more than [budget] heap",
        REFUSER_RESIZE_ROOM),
    EACH("send", "send", "send names slot 999", REFUSER_SEND),
    AT("changes", "attach", "are used up", REFUSER_CHANGES),
    AT("conflict", "add_system", "their module states no order",
        REFUSER_CONFLICT),
    AT("status", "init", "answered 3", REFUSER_STATUS),
    ACT("destroy-foreign", "destroy", "that carry nothing it may write",
        REFUSER_LATER_DESTROY),
    ACT("attach-foreign", "attach", "that spawn never handed it",
        REFUSER_LATER_ATTACH),
    ACT("clone-foreign", "clone", "which it may not write",
        REFUSER_LATER_CLONE)
};

uint32_t refused_module_trials(const refused_trial_t **trials)
{
    *trials = MODULE;
    return (sizeof(MODULE) / sizeof(*MODULE));
}
