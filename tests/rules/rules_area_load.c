/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "rules_area_load.h"
#include "rules_refused.h"

/*
** The rules of the load area: failures, stop and resume, load, unload,
** reload and the persistent arena, and the budgets and the limits. Each rule
** opens its own worlds, and a sink keeps each record that a world says.
*/
static const rules_entry_t RULES_LOAD[] = {
    { "fail", rules_fail }, { "load", rules_load },
    { "alloc", rules_alloc },
    { "refused", rules_refused },
    { "revive", rules_revive }, { "share", rules_share },
    { "churn", rules_churn }, { "unload-policy", rules_unload_policy },
    { "unload-held", rules_unload_held }, { "destroy", rules_destroy }, { "budget", rules_budget },
    { "reach", rules_reach },
    { "ring", rules_ring }, { "columns", rules_columns }
};

uint32_t rules_area_load(const rules_entry_t **rules)
{
    *rules = RULES_LOAD;
    return (sizeof(RULES_LOAD) / sizeof(*RULES_LOAD));
}

constexpr uint32_t RAL_KEPT = 8192;

typedef struct {
    char identity[48];
    char text[208];
    uint32_t arg[2];
    uint8_t level;
} ral_record_t;

static ral_record_t heard[RAL_KEPT];
static uint32_t heard_count;
static char last_error[256];

static void ral_hear(void *ud, const bridge_record_t *r)
{
    ral_record_t *k = &heard[heard_count % RAL_KEPT];

    (void)ud;
    snprintf(k->identity, sizeof(k->identity), "%s",
        r->identity ? r->identity : "");
    snprintf(k->text, sizeof(k->text), "%.*s", (int)r->len, r->text);
    k->arg[0] = r->arg[0];
    k->arg[1] = r->arg[1];
    k->level = r->level;
    if (r->level <= BRIDGE_WARN)
        snprintf(last_error, sizeof(last_error), "%s", k->text);
    if (heard_count < RAL_KEPT)
        heard_count++;
}

void ral_forget(void)
{
    heard_count = 0;
    last_error[0] = '\0';
}

const char *ral_last_error(void)
{
    return (last_error);
}

/* The count of the records of identity (any for nullptr) that hold text. */
uint32_t ral_count(const char *identity, const char *text)
{
    uint32_t n = 0;

    for (uint32_t i = 0; i < heard_count; i++)
        if ((!identity || !strcmp(heard[i].identity, identity))
            && strstr(heard[i].text, text))
            n++;
    return (n);
}

/*
** The count of the log lines of identity whose text is text. It gives the
** arguments of the line of the place at, and of the last line for UINT32_MAX.
*/
uint32_t ral_logs(const char *identity, const char *text, uint32_t at,
    uint32_t arg[2])
{
    uint32_t n = 0;

    for (uint32_t i = 0; i < heard_count; i++) {
        if (strcmp(heard[i].identity, identity) || strcmp(heard[i].text, text))
            continue;
        if (arg && (n == at || at == UINT32_MAX)) {
            arg[0] = heard[i].arg[0];
            arg[1] = heard[i].arg[1];
        }
        n++;
    }
    return (n);
}

/* The rest of the first record of identity after text, or "". */
const char *ral_find(const char *identity, const char *text)
{
    const char *at;

    for (uint32_t i = 0; i < heard_count; i++) {
        at = strcmp(heard[i].identity, identity) ? nullptr
            : strstr(heard[i].text, text);
        if (at)
            return (at + strlen(text));
    }
    return ("");
}

void ral_init(host_t *h)
{
    host_init(h);
    h->sink = ral_hear;
}

bool ral_create(host_t *h, rules_try_t *t)
{
    ral_forget();
    h->w = bridge_create(&h->cfg, h->sink, nullptr);
    if (h->w)
        return (true);
    return (ral_why(t, "no world: %s", last_error));
}

void ral_close(host_t *h)
{
    if (h->w)
        (void)bridge_destroy(h->w);
    h->w = nullptr;
}

void ral_state(bridge_artifact_t *a, const char *identity, const char *file)
{
    host_state_guarded(a, identity, file);
    a->cfg.spawns = BRIDGE_NONE;
}

/* Runs 1 frame, and gives 0 when both phases ran. */
int ral_frame(bridge_world_t *w)
{
    int update = bridge_run_phase(w, "update");
    int present = bridge_run_phase(w, "present");

    return (update || present ? 1 : 0);
}

/* Keeps the first fault of a seed, and gives false. */
bool ral_why(rules_try_t *t, const char *format, ...)
{
    va_list args;

    if (t->why[0])
        return (false);
    va_start(args, format);
    vsnprintf(t->why, sizeof(t->why), format, args);
    va_end(args);
    return (false);
}

/* Claims what bridge_list_modules gives: the modules in load order. */
bool ral_list(bridge_world_t *w, const ral_module_t *want, uint32_t count,
    rules_try_t *t)
{
    bridge_module_info_t got[RAL_MOST] = {};
    int n = bridge_list_modules(w, got, RAL_MOST);

    if (n != (int)count)
        return (ral_why(t, "bridge_list_modules gave %d modules, and %u are "
            "loaded", n, count));
    for (uint32_t i = 0; i < count; i++) {
        if (!got[i].identity || strcmp(got[i].identity, want[i].identity))
            return (ral_why(t, "module %u is '%s', not '%s'", i,
                got[i].identity ? got[i].identity : "", want[i].identity));
        if (got[i].state != want[i].state)
            return (ral_why(t, "'%s' is in state %u, not %u",
                want[i].identity, got[i].state, want[i].state));
    }
    return (true);
}

/* Gives how often the seeds up to now reached a kind, by its name. */
static uint64_t add_reached(const char *name, uint32_t count)
{
    static const char *names[RAL_REACHED];
    static uint64_t counts[RAL_REACHED];
    uint32_t i = 0;

    while (i < RAL_REACHED - 1 && names[i] && names[i] != name)
        i++;
    names[i] = name;
    counts[i] += count;
    return (counts[i]);
}

/* Prints what a seed reached. The seeds of a run reach each kind together. */
void ral_reach(const char *rule, rules_try_t *t, const char *const *names,
    const uint32_t *counts, uint32_t count)
{
    printf("%s: seed %llu: reached", rule, (unsigned long long)t->seed);
    for (uint32_t i = 0; i < count; i++)
        printf("%s %s %u", i ? "," : "", names[i], counts[i]);
    printf("\n");
    for (uint32_t i = 0; i < count; i++)
        rules_need(names[i], add_reached(names[i], counts[i]));
}
