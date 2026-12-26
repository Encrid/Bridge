/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "rules_posed.h"

static void lose_backend(posed_t *p)
{
    static const char *const BAD[4] = { nullptr, "", "guard", "guarded2" };
    const char *name = BAD[rules_below(&p->r, 4)];

    p->a.backend = name;
    posed_say(p, "no backend named '%s'", name ? name : "");
}

static void break_abi(posed_t *p)
{
    p->a.cfg.abi = rules_below(&p->r, 2) ? 0 : BRIDGE_ABI + 1;
    posed_say(p, "it wants ABI %u and this is ABI %u", p->a.cfg.abi,
        (uint32_t)BRIDGE_ABI);
}

static void break_flag(posed_t *p)
{
    bridge_module_config_t *c = &p->a.cfg;
    enum bridge_flag *const at[3] = { &c->reloadable, &c->hot_reload,
        &c->pinned };
    static const char *const NAMES[3] = { "reloadable", "hot_reload",
        "pinned" };
    const uint32_t k = rules_below(&p->r, 3);
    const uint8_t v = rules_below(&p->r, 2) ? 0 : (uint8_t)(3
        + rules_below(&p->r, 253));

    *at[k] = (enum bridge_flag)v;
    if (v)
        posed_say(p, "%s is %u, which is neither BRIDGE_TRUE nor "
            "BRIDGE_FALSE", NAMES[k], v);
    else
        posed_say(p, "%s is unset", NAMES[k]);
}

static void break_answer(posed_t *p)
{
    p->a.cfg.on_error = (enum bridge_on_error)(rules_below(&p->r, 2) ? 0
        : 3 + rules_below(&p->r, 253));
    posed_say(p, "on_error is unset");
}

static void unset_config(posed_t *p)
{
    p->a.cfg.config = rules_below(&p->r, 2) ? "" : nullptr;
    posed_say(p, "config is unset");
}

static void fix_module(posed_t *p)
{
    p->a.cfg.reloadable = BRIDGE_FALSE;
    posed_say(p, "hot_reload is stated, and its author states it is not "
        "reloadable");
}

static void say_nameless(posed_t *p, const char *identity)
{
    p->a.cfg.identity = identity;
    snprintf(p->says, sizeof(p->says), "a module with no identity is "
        "refused");
}

static void empty_identity(posed_t *p)
{
    say_nameless(p, "");
}

static void lose_identity(posed_t *p)
{
    say_nameless(p, nullptr);
}

static void pass_identity(posed_t *p)
{
    const size_t len = strlen(p->id);
    const size_t want = BRIDGE_IDENTITY_MOST + 1 + rules_below(&p->r, 2)
        * rules_below(&p->r, 60);

    memset(p->id + len, '7', want - len);
    p->id[want] = '\0';
    snprintf(p->says, sizeof(p->says), "a module with an identity of %zu "
        "bytes is refused: an identity has at most 127 bytes", want);
}

/* 10 seeds in a row take each bad form. */
static void break_identity(posed_t *p)
{
    static const char *const BAD[10] = { "game", "game:fp", "game@1", ":fp@1",
        "game:@1", "game:fp@", "game:fp:x@1", "game:fp@1@2", "@game:fp",
        "game:fp@1:2" };

    p->a.cfg.identity = BAD[p->seed % 10];
    snprintf(p->says, sizeof(p->says), "a module with the identity '%s' is "
        "refused: an identity has the form namespace:name@version",
        p->a.cfg.identity);
}

static void load_twice(posed_t *p)
{
    posed_say(p, "'%s' is loaded already", p->has);
}

static void pass_modules(posed_t *p)
{
    p->a.cfg.identity = "game:other@1";
    posed_say(p, "[budget] modules of 1 is reached");
}

static void pass_persistent(posed_t *p)
{
    const uint64_t room = p->h.cfg.budget.persistent;

    p->a.cfg.persistent = (int64_t)room + 1 + rules_below(&p->r, 2)
        * (int64_t)(rules_next(&p->r) >> 8);
    posed_say(p, "its persistent of %lld bytes does not fit in the %llu left "
        "of [budget] persistent", (long long)p->a.cfg.persistent,
        (unsigned long long)room);
}

/* The faults of the names and of the words of a config. */
uint32_t posed_config_faults(const posed_fault_t **faults)
{
    static const posed_fault_t FAULTS[] = { { lose_backend, POSED_ANY },
        { break_abi, POSED_ANY }, { break_flag, POSED_ANY },
        { break_answer, POSED_ANY }, { unset_config, POSED_ANY },
        { fix_module, POSED_ANY }, { empty_identity, POSED_ANY },
        { lose_identity, POSED_ANY }, { pass_identity, POSED_ANY },
        { break_identity, POSED_ANY },
        { load_twice, POSED_BESIDE }, { pass_modules, POSED_BESIDE },
        { pass_persistent, POSED_ALONE } };

    *faults = FAULTS;
    return (sizeof(FAULTS) / sizeof(*FAULTS));
}
