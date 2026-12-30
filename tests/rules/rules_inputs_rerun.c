/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define INPUTS_OWN
#include "rules_plan.h"

constexpr uint32_t PHASE = 32;
constexpr uint32_t RERUNS = 2;
constexpr int MODULES = INPUTS_MODULES;

/*
** The words with the terms, in each line of a plan that states a system or an
** observer with terms: rules_plan.h. No other word gives a reason to refuse an
** image. A term of a typed line names a type by its place in the plan, and the
** digest has the name of the type.
*/
static const struct {
    char letter;
    uint8_t at;
    uint8_t words;
    bool typed;
} TERMS[] = { { 's', 2, 1, true }, { 'o', 2, 1, true }, { 'x', 2, 1, true },
    { 'v', 2, 1, true }, { 'k', 3, 1, true }, { 'q', 4, 2, false },
    { 'b', 4, 1, false } };

/* The word with the name, in each line of a plan that has a type at a place. */
static const struct {
    char letter;
    uint8_t at;
} NAMED[] = { { 't', 5 }, { 'f', 1 }, { 'd', 8 } };
constexpr char REFUSED[] = "the image is refused: ";

/*
** The first image of a world with its modules, a phase of it, and the image and
** the answer after that phase.
*/
typedef struct {
    const void *w;
    uint8_t *at;
    int64_t len;
    uint8_t *end;
    int64_t end_len;
    int result;
    char phase[PHASE];
    inputs_stated_t modules;
    bool ran;
} first_t;

/* The one since the last reload, and the one from before the first reload. */
static first_t first;
static first_t oldest;

static bool runs;
static bool strange;
static bool once;

/* What the modules state at the end of the world. */
static inputs_stated_t last;

/* What the part told of the leads of a world: inputs_tell_leads. */
constexpr uint32_t LEADS = 8;
static struct {
    const void *w;
    uint32_t rows[LEADS];
    uint32_t count;
    uint32_t led;
} leads;

/* Why Bridge refused the last image that this file gave back. */
static char refusal[160];

/*
** A module of the part counts its runs in its own memory, which no image has,
** and acts by that count. So a second run is another one. A module of a plan
** does so too, but it goes back with its world: plan_turn_libraries.
*/
void inputs_run_once(bool is_once)
{
    once = is_once;
    inputs_meet(!once);
}

static void drop(first_t *f, const bridge_world_t *w)
{
    if (f->w != w)
        return;
    free(f->at);
    free(f->end);
    *f = (first_t){};
}

void inputs_tell_leads(const bridge_world_t *w, const uint32_t *rows,
    uint32_t count)
{
    leads.w = count <= LEADS ? w : nullptr;
    leads.count = count;
    if (leads.w)
        memcpy(leads.rows, rows, count * sizeof(*rows));
}

uint32_t inputs_take_led(void)
{
    const uint32_t led = leads.led;

    leads.led = 0;
    return (led);
}

void inputs_drop_first(const bridge_world_t *w)
{
    leads.w = leads.w == w ? nullptr : leads.w;
    drop(&first, w);
    drop(&oldest, w);
}

static uint32_t add_text(uint32_t sum, const char *at)
{
    while (*at)
        sum = sum * 31 + (uint8_t)*at++;
    return (sum * 31);
}

/* The name of a type of a plan, or "" if the line gives a type no place. */
static const char *find_name(const char *line)
{
    const char *at = line;
    uint32_t i = 0;

    while (i < sizeof(NAMED) / sizeof(*NAMED) && NAMED[i].letter != line[0])
        i++;
    if (i == sizeof(NAMED) / sizeof(*NAMED))
        return ("");
    for (uint32_t k = 0; at && k < NAMED[i].at; k++)
        at = strchr(at, ' ') ? strchr(at, ' ') + 1 : nullptr;
    if (!at || (line[0] == 'f' && !strcmp(at + strcspn(at, " "), " 0")))
        return ("");
    return (at);
}

/* Adds the name of the type at a place of the plan. */
static uint32_t add_name(uint32_t sum, const bridge_setting_list_t *l,
    uint32_t place)
{
    const char *at = "";

    for (uint32_t k = 0; k < l->count; k++) {
        at = find_name(l->items[k].s);
        if (*at && !place--)
            break;
        at = "";
    }
    for (; *at && *at != ' '; at++)
        sum = sum * 31 + (uint8_t)*at;
    return (sum);
}

static uint32_t add_line(uint32_t sum, const bridge_setting_list_t *l,
    const char *line)
{
    uint32_t i = 0;
    uint32_t word = 0;

    while (i < sizeof(TERMS) / sizeof(*TERMS) && TERMS[i].letter != line[0])
        i++;
    if (i == sizeof(TERMS) / sizeof(*TERMS))
        return (sum);
    sum = sum * 31 + (uint8_t)line[0];
    for (const char *c = line; *c; c++) {
        word += *c == ' ';
        if (word < TERMS[i].at || word >= TERMS[i].at + TERMS[i].words)
            continue;
        if (TERMS[i].typed && *c >= '0' && *c <= '9' && (c[-1] == ' '
            || c[-1] == ','))
            sum = add_name(sum, l, (uint32_t)strtoul(c, nullptr, 10));
        sum = sum * 31 + (uint8_t)*c;
    }
    return (sum);
}

static uint32_t add_terms(uint32_t sum, const bridge_module_config_t *cfg)
{
    const bridge_setting_list_t *l;

    for (uint32_t i = 0; cfg->settings && i < cfg->setting_count; i++) {
        l = cfg->settings[i].kind == BRIDGE_LIST
            && !strcmp(cfg->settings[i].key, "plan") ? cfg->settings[i].v.l
            : nullptr;
        for (uint32_t k = 0; l && l->item == BRIDGE_STRING && k < l->count;
            k++)
            sum = add_line(sum, l, l->items[k].s);
    }
    return (sum);
}

/* A policy of the host can unload a module in a phase. */
void inputs_read_stated(bridge_world_t *w, inputs_stated_t *s)
{
    static bridge_module_info_t list[MODULES];
    const int n = bridge_list_modules(w, list, MODULES);
    const bridge_artifact_t *a;

    *s = (inputs_stated_t){};
    for (int i = 0; i < n && i < MODULES; i++) {
        s->names = add_text(s->names, list[i].identity);
        a = inputs_find_load(w, list[i].identity, 0);
        s->spawns[i] = a ? a->cfg.spawns : 0;
        s->loads[i] = a;
        s->terms = a ? add_terms(s->terms, &a->cfg) : s->terms;
    }
}

/* The next phase is the first one of the modules after the reload. */
void inputs_note_reload(const bridge_world_t *w)
{
    if (first.w == w && !oldest.at) {
        oldest = first;
        first = (first_t){};
    }
    drop(&first, w);
}

/* Keeps the image of a world before its first phase with these modules. */
void inputs_keep_first(bridge_world_t *w, const char *phase)
{
    if (first.at || !phase || strlen(phase) >= PHASE || !inputs_moves()
        || once || inputs_stopped())
        return;
    plan_turn_libraries(PLAN_FIRST, false);
    first.at = inputs_take(w, &first.len);
    first.w = w;
    inputs_read_stated(w, &first.modules);
    (void)snprintf(first.phase, PHASE, "%s", phase);
}

/* Keeps what the first phase gave, right after it. */
void inputs_keep_end(bridge_world_t *w, int result)
{
    if (first.w != w || first.ran)
        return;
    first.ran = true;
    first.end = inputs_stopped() ? nullptr : inputs_take(w, &first.end_len);
    first.result = result;
}

/*
** Whether a record comes from a run that the part does not know. A module of
** a plan can tell there that it sees a wrong place, and Bridge why it refuses
** an image.
*/
bool inputs_hear_again(const char *text)
{
    if (runs && !strncmp(text, REFUSED, sizeof(REFUSED) - 1))
        (void)snprintf(refusal, sizeof(refusal), "%s", text
            + sizeof(REFUSED) - 1);
    strange |= runs && !strncmp(text, "strange memory", 14);
    return (runs);
}

/*
** Why a world can refuse its image from before a reload: docs/extern/bridge.h.md,
** *bridge_apply_image*. The world has the shape of the image: fits. So it has
** the same modules, types, systems and budget, and these can differ:
** - The image can have more ids for the spawns of a module than the module has
**   room for now: one that states fewer spawns.
** - The image has the tables that each system matches. With other terms, a
**   system matches other ones.
** - The image has the count of the systems of a module that take a new lead or
**   list ids at each barrier. Their terms say so too.
** - The image has a type that a module found in a phase, as it came after the
**   `init` of it. Its `reload` finds or declares that type, and has it already.
** Each other text fails the part, and so does one of these if no module states
** such another thing. The page has 4 more examples: a smaller queue, a grant that
** is gone, a system with no term now, and a type that a husk carries and that no
** module keeps now. The image is of before a first phase, where no queue holds a
** change of a type that a reload takes away and no entity is a husk, and no part
** reloads a module with 1 of the first 3. So each of their texts is a fault here.
*/
void inputs_judge_refusal(bridge_world_t *w, const inputs_stated_t *then,
    const inputs_stated_t *now, const char *refusal)
{
    const bool terms = now->terms != then->terms;
    bool fewer = false;

    for (int i = 0; i < MODULES; i++)
        fewer |= now->spawns[i] < then->spawns[i];
    if ((!strcmp(refusal, "a module found a type that it cannot find here")
        && inputs_finds_late(w, then->loads)) || (terms && !strcmp(refusal, "two tables hold one set, "
        "or a system does not list the tables it matches")) || ((terms || fewer)
        && !strcmp(refusal, "a module breaks a rule of the modules")))
        return;
    printf("with %s terms and %s spawns, an image from before the reloads is "
        "refused: %s\n", terms ? "other" : "the same", fewer ? "fewer"
        : "no fewer", refusal);
    inputs_break("or a new one refuses an image from before its reloads for no "
        "reason of its modules", 1, 0);
}

/*
** With other terms, the image comes back with the leads of the terms of now, as
** the part computes them, and each other byte as it was: docs/extern/bridge.h.md,
** *bridge_apply_image*. A system has its flags, 3 numbers, the count of its
** tables, the flags of its match with the lead in bit 1, and its tables:
** docs/intern/storage/storage_image_systems.c.md.
*/
static bool set_leads(uint8_t *image, int64_t len)
{
    rules_read_t s = rules_open_section((rules_bytes_t){ image, len }, 9);
    uint32_t match[2];
    uint8_t *at;
    bool other = false;

    for (uint32_t i = 0; i < leads.count; i++) {
        (void)rules_read(&s, 16);
        at = rules_read(&s, 8);
        if (!at)
            return (false);
        memcpy(match, at, 8);
        (void)rules_read(&s, 4ull * match[0]);
        if (leads.rows[i] == UINT32_MAX)
            continue;
        other |= match[1] != (uint32_t)(leads.rows[i] > 0) << 1;
        match[1] = (uint32_t)(leads.rows[i] > 0) << 1;
        memcpy(at, match, 8);
    }
    return (other);
}

/* Whether the world holds the image that it went back to. */
static bool holds(const bridge_world_t *w, const first_t *f,
    const uint8_t *is, int64_t len)
{
    const bool other = f == &oldest && leads.w == w
        && f->modules.terms != last.terms;
    uint8_t *due = other ? malloc((size_t)f->len) : nullptr;
    bool same;

    if (len != f->len)
        same = false;
    else if (!due)
        same = !other && !memcmp(is, f->at, (size_t)len);
    else {
        memcpy(due, f->at, (size_t)len);
        leads.led += set_leads(due, len);
        same = !memcmp(is, due, (size_t)len);
    }
    free(due);
    return (same);
}

/*
** The world goes back to a first image, and runs its phase again. For the one
** from before a reload, the modules have the plan that they have at the end of
** the world. They can state other things then, and refuse the image.
*/
static uint8_t *run_again(bridge_world_t *w, const first_t *f, int64_t *len,
    int *result, bool *refused)
{
    uint8_t *is;

    refusal[0] = '\0';
    if (bridge_apply_image(w, f->at, (uint64_t)f->len)) {
        if (f == &first)
            inputs_break("refuses its first image at its end", 1, 0);
        else
            inputs_judge_refusal(w, &f->modules, &last, refusal);
        *refused = true;
        return (nullptr);
    }
    is = inputs_take(w, len);
    if (is && !holds(w, f, is, *len))
        inputs_break("gives another image after it went back to its first",
            (uint64_t)*len, (uint64_t)f->len);
    free(is);
    plan_turn_libraries(f == &first ? PLAN_FIRST : PLAN_LAST, true);
    *result = bridge_run_phase(w, f->phase);
    return (inputs_take(w, len));
}

static void judge_same(const uint8_t *is, int64_t len, const uint8_t *was,
    int64_t was_len)
{
    if (!is != !was || (is && (len != was_len || memcmp(is, was,
        (size_t)len))))
        inputs_break("does not run again as it ran", (uint64_t)len,
            (uint64_t)was_len);
}

static void judge_answer(int is, int was)
{
    if (is != was)
        inputs_break("gives another answer when it runs again", (uint64_t)is,
            (uint64_t)was);
}

/*
** It does the same as in the run of the part, each time, and its modules see no
** wrong place. The run from before a reload was that of other modules. A world
** that stopped in its first phase has no image after it, and then the runs have
** none either.
*/
static void judge_runs(bridge_world_t *w, const first_t *f)
{
    uint8_t *got[RERUNS] = {};
    int64_t len[RERUNS] = {};
    int result[RERUNS] = {};
    bool refused = false;

    strange = false;
    for (uint32_t i = 0; i < RERUNS; i++)
        got[i] = run_again(w, f, &len[i], &result[i], &refused);
    if (strange)
        inputs_break("shows a wrong place after it went back", 1, 0);
    if (f == &first && !first.ran)
        inputs_break("has a first image and no run of its phase", 1, 0);
    if (f == &first) {
        judge_same(got[0], len[0], first.end, first.end_len);
        judge_answer(result[0], first.result);
    }
    judge_same(got[1], len[1], got[0], len[0]);
    judge_answer(result[1], result[0]);
    inputs_count_way(refused ? INPUTS_REFUSED : f == &first ? INPUTS_AGAIN
        : INPUTS_OLDER);
    free(got[0]);
    free(got[1]);
}

/* The world has the modules of the image, with as many types. */
static bool fits(const bridge_world_t *w, const first_t *f,
    const uint8_t *end)
{
    bool same;

    if (f->w != w || !f->at)
        return (false);
    same = (f->modules.names == last.names
        && !memcmp(end + INPUTS_SHAPE, f->at + INPUTS_SHAPE, 8));
    if (!same)
        inputs_count_way(INPUTS_OTHER);
    return (same);
}

/*
** Before its end, a world goes back to its first image and runs from there,
** 2 times: nothing of its later past stays. It does so from its first image
** after the last reload, and from the one before all reloads. Then it goes on
** to its end.
*/
void inputs_rerun(bridge_world_t *w)
{
    const bool due = (first.w == w || oldest.w == w) && inputs_moves()
        && !inputs_stopped();
    int64_t len = 0;
    uint8_t *end = due ? inputs_take_due(w, &len) : nullptr;

    runs = end != nullptr;
    if (end) {
        inputs_read_stated(w, &last);
        plan_turn_libraries(PLAN_LAST, false);
    }
    if (end && fits(w, &first, end))
        judge_runs(w, &first);
    if (end && fits(w, &oldest, end))
        judge_runs(w, &oldest);
    if (end) {
        plan_turn_libraries(PLAN_LAST, true);
        if (bridge_apply_image(w, end, (uint64_t)len))
            inputs_break("refuses its last image", 1, 0);
    }
    runs = false;
    free(end);
    inputs_drop_first(w);
}
