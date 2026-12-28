/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "rules_posed.h"

constexpr uint32_t POSED_LIMITS = 7;
constexpr uint32_t POSED_AMOUNTS = 4;

static const char *const LIMITS[POSED_LIMITS] = { "max_system_failures",
    "work_limit", "memory_limit", "element_limit", "init_timeout",
    "reload_timeout", "shutdown_timeout" };
static const char *const AMOUNTS[POSED_AMOUNTS] = { "spawns", "persistent",
    "changes", "loss_count" };

/*
** The number of a kind and a field. Each seed takes the next 2 of them, so
** that a row of seeds takes each one.
*/
static uint32_t take_pair(posed_t *p, uint32_t amounts, uint32_t fields)
{
    return ((2 * p->seed + p->turns[amounts]++) % (4 * fields));
}

/* 0, the word that the other kind of number takes, or a lower number. */
static int64_t draw_bad(posed_t *p, uint32_t k, int64_t other)
{

    if (k == 3)
        return (INT64_MIN + rules_below(&p->r, 9));
    return (k == 2 ? -3 - (int64_t)rules_below(&p->r, 7) : k * other);
}

static void break_limit(posed_t *p)
{
    bridge_module_config_t *c = &p->a.cfg;
    int64_t *const at[POSED_LIMITS] = { &c->max_system_failures,
        &c->work_limit, &c->memory_limit, &c->element_limit,
        &c->init_timeout, &c->reload_timeout, &c->shutdown_timeout };
    const uint32_t pair = take_pair(p, 0, POSED_LIMITS);
    const uint32_t k = pair % POSED_LIMITS;

    *at[k] = draw_bad(p, pair / POSED_LIMITS, BRIDGE_NONE);
    if (*at[k])
        posed_say(p, "%s is %lld, which is neither a limit nor "
            "BRIDGE_NO_LIMIT", LIMITS[k], (long long)*at[k]);
    else
        posed_say(p, "%s is unset", LIMITS[k]);
}

static void break_amount(posed_t *p)
{
    bridge_module_config_t *c = &p->a.cfg;
    int64_t *const at[POSED_AMOUNTS] = { &c->spawns, &c->persistent,
        &c->changes, &c->loss_count };
    const uint32_t pair = take_pair(p, 1, POSED_AMOUNTS);
    const uint32_t k = pair % POSED_AMOUNTS;

    *at[k] = draw_bad(p, pair / POSED_AMOUNTS, BRIDGE_NO_LIMIT);
    if (*at[k])
        posed_say(p, "%s is %lld, which is neither an amount nor "
            "BRIDGE_NONE", AMOUNTS[k], (long long)*at[k]);
    else
        posed_say(p, "%s is unset", AMOUNTS[k]);
}

static void unset_size(posed_t *p)
{
    bridge_module_config_t *c = &p->a.cfg;
    uint32_t *const at[3] = { &c->scratch, &c->log_ring, &c->spans };
    static const char *const NAMES[3] = { "scratch", "log_ring", "spans" };
    const uint32_t k = p->seed % 3;

    *at[k] = 0;
    posed_say(p, "%s is unset", NAMES[k]);
}

static void lose_losses(posed_t *p)
{
    p->a.cfg.loss_count = 1 + rules_below(&p->r, 9);
    posed_say(p, "it states %lld losses, and losses is unset",
        (long long)p->a.cfg.loss_count);
}

/* The 32 low bits are often 0 or 1. They are never taken for the count. */
static void pass_losses(posed_t *p)
{
    static const char *const LOSS[1] = { "game:Gone" };

    p->a.cfg.losses = LOSS;
    p->a.cfg.loss_count = (int64_t)(1ull << (32 + rules_below(&p->r, 31))
        | rules_below(&p->r, 2));
    posed_say(p, "it states %lld losses, which is more than a count of 32 "
        "bits holds", (long long)p->a.cfg.loss_count);
}

static void pass_changes(posed_t *p)
{
    p->a.cfg.changes = (1ll << 32) + rules_below(&p->r, 3);
    posed_say(p, "its changes of %lld bytes is more than an offset of 32 "
        "bits can reach", (long long)p->a.cfg.changes);
}

static void break_level(posed_t *p)
{
    const uint8_t v = rules_below(&p->r, 2) ? 0 : (uint8_t)(8
        + rules_below(&p->r, 2) * rules_below(&p->r, 248));

    p->a.cfg.log_level = v;
    if (v)
        posed_say(p, "its log_level of %u is not one it can be, which is 1 "
            "to 7", v);
    else
        posed_say(p, "log_level is unset");
}

static void pass_spawns(posed_t *p)
{
    const uint64_t most = p->h.cfg.budget.entities;

    p->a.cfg.spawns = (int64_t)most + 1 + rules_below(&p->r, 2) * (1ll
        << 32);
    posed_say(p, "its spawns of %lld is more than [budget] entities of %llu",
        (long long)p->a.cfg.spawns, (unsigned long long)most);
}

/* 1 size is long, or the sum of the 3 sizes is. */
static void pass_sizes(posed_t *p)
{
    bridge_module_config_t *c = &p->a.cfg;
    uint32_t *const at[3] = { &c->scratch, &c->log_ring, &c->spans };

    if (rules_below(&p->r, 2))
        *at[rules_below(&p->r, 3)] = UINT32_MAX - rules_below(&p->r, 64);
    else
        for (uint32_t i = 0; i < 3; i++)
            *at[i] = UINT32_MAX / 3 - rules_below(&p->r, 32);
    posed_say(p, "its scratch of %u, log_ring of %u and spans of %u bytes "
        "come to more than an offset of 32 bits can reach", c->scratch,
        c->log_ring, c->spans);
}

/* The scratch arena or the ring ends less than 8 bytes before 2^32. */
static void pass_pad(posed_t *p, bool ring)
{
    bridge_module_config_t *c = &p->a.cfg;
    const uint32_t at = ring ? (BRIDGE_HEADER_SPLIT + c->scratch + 7) & ~7u
        : BRIDGE_HEADER_SPLIT;

    *(ring ? &c->log_ring : &c->scratch) = UINT32_MAX - at
        - rules_below(&p->r, 7);
    posed_say(p, "its scratch of %u, log_ring of %u and spans of %u bytes "
        "come to more than an offset of 32 bits can reach", c->scratch,
        c->log_ring, c->spans);
}

static void pass_scratch(posed_t *p)
{
    pass_pad(p, false);
}

static void pass_ring(posed_t *p)
{
    pass_pad(p, true);
}

/*
** No record fits in the ring. The checks before are at their most in 1 trial of
** 2: the private memory, whose scratch arena begins after the header, ends at
** the last granule that 32 bits can reach, and the changes are UINT32_MAX bytes.
*/
static void shorten_ring(posed_t *p)
{
    bridge_module_config_t *c = &p->a.cfg;
    const uint32_t ring = (BRIDGE_HEADER_SPLIT + c->scratch + 7) & ~7u;

    c->log_ring = 1 + rules_below(&p->r, 31);
    if (rules_below(&p->r, 2)) {
        c->changes = UINT32_MAX;
        c->spans = 0u - (uint32_t)HOST_TESTS_GRANULE
            - ((ring + c->log_ring + 7) & ~7u);
    }
    posed_say(p, "a log_ring of %u bytes holds no record, and one is 32",
        p->a.cfg.log_ring);
}

/* The faults of the numbers of a config. */
uint32_t posed_number_faults(const posed_fault_t **faults)
{
    static const posed_fault_t FAULTS[] = { { break_limit, POSED_ANY },
        { break_limit, POSED_ANY }, { break_amount, POSED_ANY },
        { break_amount, POSED_ANY }, { unset_size, POSED_ANY },
        { lose_losses, POSED_ANY }, { pass_losses, POSED_ANY },
        { pass_changes, POSED_ANY }, { break_level, POSED_ANY },
        { pass_spawns, POSED_ANY }, { pass_sizes, POSED_ANY },
        { pass_scratch, POSED_ANY }, { pass_ring, POSED_ANY },
        { shorten_ring, POSED_ANY } };

    *faults = FAULTS;
    return (sizeof(FAULTS) / sizeof(*FAULTS));
}
