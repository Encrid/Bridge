/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "rules_kept.h"

/*
** A module makes a random row of entry calls in its init, and each of them
** can have a range outside the scratch arena, a statement of another size,
** a slot, an id or a list that the entry refuses. The model lists the faults
** of each call, by *The changes* and *Messages* of
** docs/extern/bridge_abi.h.md. A row with no fault loads, and each call
** gives what the model says. Else the load is refused by a reason of the
** first call that has a fault, whatever the later calls do. A row that loads
** runs again in a phase, where each call gives the same. In some rows the
** phase then finds a type that came after the init, and has its slot only
** after the barrier: a call that names the slot before that is refused.
*/
constexpr uint32_t CALLED_TRIES = 24;
constexpr uint32_t CALLED_MOST = 8;
constexpr uint32_t CALLED_LATER = 100;
constexpr uint32_t CALLED_FAULTS = 8;
constexpr uint32_t CALLED_TYPES = 7;
constexpr uint32_t CALLED_NO_SLOT = 6;
constexpr uint32_t CALLED_HEAP = 1 << 16;
constexpr char CALLED_ME[] = "pa:one@0.1.0";
constexpr char CALLED_LATE[] = "pc:three@0.1.0";

/* The lists of tests/modules/planned_call_raw.c. */
enum called_place : uint32_t { AT_GOOD, AT_ODD, AT_BELOW, AT_ACROSS, AT_FAR,
    AT_END, AT_ZEROED };
enum called_entry : uint32_t { C_DESCRIBE, C_FIND, C_QUEUED, C_HOLDERS,
    C_CLONE, C_RESIZE, C_SEND, C_ATTACH, C_DETACH, C_DESTROY, C_ENTRIES };

static const char *const ENTRIES[C_ENTRIES] = { "describe", "find", "queued",
    "holders", "clone", "resize", "send", "attach", "detach", "destroy" };

/* The types in the byte order of their names, and the slot of each one. */
typedef struct {
    const char *name;
    const char *desc;
    uint32_t slot;
    uint32_t size;
    enum bridge_storage storage;
} called_type_t;

static const called_type_t TYPES[CALLED_TYPES] = {
    { "pa:List", "{ struct { bridge_items_t head; uint32_t items[2]; } a; }",
        0, 16, BRIDGE_TABLE },
    { "pa:Msg", "{ uint32_t v; }", 1, 4, BRIDGE_MESSAGE },
    { "pa:One", "{ uint32_t v; }", 2, 4, BRIDGE_SINGLETON },
    { "pa:Pos", "{ uint32_t v; }", 3, 4, BRIDGE_TABLE },
    { "pa:Tag", "", 4, 0, BRIDGE_TABLE },
    { "pb:Seen", "{ uint32_t v; }", 5, 4, BRIDGE_TABLE },
    { "pb:Shut", "{ uint32_t v; }", CALLED_NO_SLOT, 4, BRIDGE_TABLE }
};

typedef struct {
    uint32_t entry;
    uint32_t delta;
    uint32_t stated;
    uint32_t slot;
    uint32_t id;
    uint32_t at[2];
    uint32_t len[2];
    uint32_t extra;
    char name[160];
    char says[CALLED_FAULTS][200];
    uint32_t count;
    uint32_t gives;
    uint32_t wrote;
    uint32_t bytes;
} called_t;

typedef struct {
    plan_world_t w;
    called_t c[CALLED_MOST + 2];
    uint32_t count;
    bool late;
    bool references;
    uint32_t changes;
    uint32_t sizes[CALLED_TYPES];
} called_world_t;

static void lay_budget(host_t *h, void *ud)
{
    const called_world_t *s = ud;

    h->cfg.budget.references = s->references ? 64 : BRIDGE_NONE;
    h->cfg.budget.messages = 1 << 16;
}

static void say(called_t *c, const char *format, ...)
{
    va_list args;

    if (c->count == CALLED_FAULTS)
        return;
    va_start(args, format);
    vsnprintf(c->says[c->count++], sizeof(c->says[0]), format, args);
    va_end(args);
}

static uint32_t draw_place(rules_rng_t *r, bool *end)
{
    uint32_t place = rules_below(r, 24);

    if (place > AT_END)
        return (AT_GOOD);
    if (place == AT_END && *end)
        return (AT_GOOD);
    *end = *end || place == AT_END;
    return (place);
}

/* A name with a ~ has a zero byte there, and so is the name of no type. */
static void draw_name(called_t *c, rules_rng_t *r)
{
    const uint32_t which = rules_below(r, 12);
    const uint32_t len = which == 8 ? 127 : 128 + rules_below(r, 20);

    snprintf(c->name, sizeof(c->name), "-");
    if (which < CALLED_TYPES)
        snprintf(c->name, sizeof(c->name), "%s", TYPES[which].name);
    else if (which == 7)
        snprintf(c->name, sizeof(c->name), "pa:Po");
    else if (which == 10)
        snprintf(c->name, sizeof(c->name), "%s~x",
            TYPES[rules_below(r, CALLED_TYPES)].name);
    else if (which < 10) {
        memset(c->name, 'n', len);
        c->name[len] = '\0';
    }
}

static uint32_t get_name_len(const called_t *c)
{
    return (strcmp(c->name, "-") ? (uint32_t)strlen(c->name) : 0);
}

/* The lengths that the entry reads at each of its places. */
static void draw_lengths(called_t *c, rules_rng_t *r)
{
    const uint32_t size = c->slot < CALLED_NO_SLOT ? TYPES[c->slot].size : 4;

    if (c->entry == C_DESCRIBE)
        c->len[1] = rules_below(r, 3) ? 8 * rules_below(r, 40) : 1024;
    if (c->entry == C_QUEUED)
        c->len[0] = rules_below(r, 3) ? 1024 : 8 * rules_below(r, 6);
    if (c->entry == C_HOLDERS)
        c->len[1] = 8 * rules_below(r, 4);
    if (c->entry == C_CLONE) {
        c->extra = rules_below(r, 10) ? 1 + rules_below(r, 4) : 0;
        c->len[0] = c->len[1] = 8 * c->extra;
    }
    if (c->entry == C_RESIZE) {
        c->len[0] = rules_below(r, 6) ? 0 : 4 * rules_below(r, 5);
        c->extra = rules_below(r, 6) ? rules_below(r, 5) : CALLED_HEAP / 4
            + rules_below(r, 2);
    }
    if (c->entry != C_SEND && c->entry != C_ATTACH)
        return;
    c->len[0] = size;
    if (rules_below(r, 4) == 0 || (!size && rules_below(r, 8)))
        c->at[0] = AT_ZEROED;
    if (c->entry == C_SEND || c->slot || c->at[0] == AT_ZEROED)
        return;
    c->extra = rules_below(r, 5);
    c->len[1] = 4 * c->extra;
    if (rules_below(r, 3) == 0 && c->len[1])
        c->at[1] = AT_ZEROED;
}

static void draw(called_t *c, rules_rng_t *r)
{
    bool end = false;

    *c = (called_t){ .entry = rules_below(r, C_ENTRIES) };
    c->delta = rules_below(r, 20) ? 0 : rules_below(r, 2) ? 4
        : UINT32_MAX - 3;
    c->stated = draw_place(r, &end);
    c->at[0] = draw_place(r, &end);
    c->at[1] = draw_place(r, &end);
    c->slot = rules_below(r, 24) ? rules_below(r, CALLED_NO_SLOT)
        : CALLED_NO_SLOT + rules_below(r, 90);
    if (c->entry == C_SEND && rules_below(r, 8))
        c->slot = 1;
    if (c->entry == C_RESIZE && rules_below(r, 8))
        c->slot = 0;
    c->id = rules_below(r, 10) ? 1 + rules_below(r, 2) : 0;
    if (c->slot == 2 && rules_below(r, 6))
        c->id = 0;
    c->extra = rules_below(r, CALLED_TYPES + 2);
    draw_name(c, r);
    draw_lengths(c, r);
}

/* A range of 0 bytes at the end of the arena lies in it. */
static bool is_outside(uint32_t place)
{
    return (place == AT_BELOW || place == AT_ACROSS || place == AT_FAR);
}

static void judge_stated(called_t *c, uint32_t size)
{
    if (is_outside(c->stated))
        say(c, "%s: what it states lies outside the scratch arena",
            ENTRIES[c->entry]);
    if (c->delta)
        say(c, "%s: its statement has %u bytes, and this Bridge reads %u",
            ENTRIES[c->entry], size + c->delta, size);
}

/* The faults of the slot, the grant and the id, as each change has them. */
static void judge_slot(called_t *c)
{
    const char *entry = ENTRIES[c->entry];
    const called_type_t *t = &TYPES[c->slot < CALLED_NO_SLOT ? c->slot : 0];

    if (c->slot >= CALLED_NO_SLOT) {
        say(c, "%s names slot %u, which it never declared", entry, c->slot);
        return;
    }
    if (c->slot == 5)
        say(c, "it may not %s '%s': no grant says so", entry, t->name);
    if (c->entry == C_SEND)
        return;
    if (t->storage == BRIDGE_MESSAGE)
        say(c, "%s: '%s' is a message, which no entity carries", entry,
            t->name);
    if (t->storage == BRIDGE_SINGLETON && c->id)
        say(c, "%s: '%s' is a singleton, and its id is 0", entry, t->name);
    if (t->storage != BRIDGE_SINGLETON && !c->id)
        say(c, "%s: the id 0 is no entity, and '%s' is not a singleton",
            entry, t->name);
}

static void judge_value(called_t *c)
{
    const char *entry = ENTRIES[c->entry];
    const called_type_t *t = &TYPES[c->slot < CALLED_NO_SLOT ? c->slot : 0];

    judge_slot(c);
    if (c->slot >= CALLED_NO_SLOT)
        return;
    if (c->entry == C_SEND && t->storage != BRIDGE_MESSAGE)
        say(c, "send: '%s' is no message", t->name);
    if (!t->size && c->at[0] != AT_ZEROED)
        say(c, "%s: '%s' is a tag, and is handed a value", entry, t->name);
    if (is_outside(c->at[0]))
        say(c, "%s: the value lies outside the scratch arena", entry);
    c->bytes = (t->size + 7u) & ~7u;
    if (!c->len[1])
        return;
    if (c->at[1] == AT_ZEROED && c->extra > 2)
        say(c, "attach: the list at byte 0 of '%s' counts %u items, and its "
            "room in the row holds 2", t->name, c->extra);
    if (is_outside(c->at[1]))
        say(c, "attach: the items of the list at byte 0 of '%s' lie outside "
            "the scratch arena", t->name);
    if (c->at[1] != AT_ZEROED)
        c->bytes += (c->len[1] + 7u) & ~7u;
}

/* The type that a call names: by its name, or by its index with no name. */
static uint32_t find_named(const called_t *c)
{
    uint32_t i = 0;

    if (!get_name_len(c))
        return (c->extra);
    while (i < CALLED_TYPES && strcmp(TYPES[i].name, c->name))
        i++;
    return (i);
}

static void judge_look(called_t *c, const called_world_t *s)
{
    const uint32_t len = get_name_len(c);
    const char *entry = ENTRIES[c->entry];
    const uint32_t i = find_named(c);

    judge_stated(c, sizeof(bridge_lookup_t));
    if (len > 127)
        say(c, "%s: its name has %u bytes, and a name has 1 to 127", entry,
            len);
    if (len && is_outside(c->at[0]))
        say(c, "%s: its name lies outside the scratch arena", entry);
    if (c->entry == C_DESCRIBE && is_outside(c->at[1]))
        say(c, "describe: its room lies outside the scratch arena");
    if (c->entry == C_DESCRIBE && c->at[1] == AT_ODD)
        say(c, "describe: its room is not at a multiple of 8");
    c->gives = c->entry == C_FIND ? BRIDGE_NO_SLOT : 0;
    if (i >= CALLED_TYPES)
        return;
    if (c->entry == C_FIND && TYPES[i].slot < CALLED_NO_SLOT)
        c->gives = TYPES[i].slot;
    if (c->entry == C_DESCRIBE)
        c->gives = s->sizes[i];
    c->wrote = c->entry == C_DESCRIBE && c->gives <= c->len[1];
}

static void judge_room(called_t *c, uint32_t k, const char *text,
    const char *lies)
{
    if (is_outside(c->at[k]))
        say(c, "%s: its %s %s outside the scratch arena", ENTRIES[c->entry],
            text, lies);
    if (c->at[k] == AT_ODD)
        say(c, "%s: its %s %s not at a multiple of 8", ENTRIES[c->entry],
            text, strcmp(lies, "lies") ? "are" : "is");
}

static void judge_resize(called_t *c)
{
    const char *name;

    judge_stated(c, sizeof(bridge_resize_t));
    judge_slot(c);
    c->bytes = 8;
    if (c->slot >= CALLED_NO_SLOT)
        return;
    name = TYPES[c->slot].name;
    if (c->slot || c->len[0])
        say(c, "resize: '%s' has no list at byte %u", name, c->len[0]);
    else if (c->extra > CALLED_HEAP / 4)
        say(c, "resize: a room of %u items, for the list at byte 0 of '%s', "
            "is more than [budget] heap of %u bytes", c->extra, name,
            CALLED_HEAP);
}

/* Lists the faults of a call, and what it gives if it has none. */
static void judge(called_t *c, const called_world_t *s, uint32_t queued)
{
    if (c->entry <= C_FIND)
        judge_look(c, s);
    else if (c->entry == C_QUEUED) {
        judge_room(c, 0, "room", "lies");
        c->gives = queued;
        c->wrote = queued && queued <= c->len[0];
    } else if (c->entry == C_HOLDERS) {
        judge_stated(c, sizeof(bridge_holders_t));
        judge_room(c, 1, "room", "lies");
        if (!s->references)
            say(c, "holders: [budget] references is none");
        if (c->slot >= CALLED_NO_SLOT)
            say(c, "holders: it names slot %u, which it never declared",
                c->slot);
    } else if (c->entry == C_CLONE) {
        judge_stated(c, sizeof(bridge_clone_t));
        judge_room(c, 0, "sources", "lie");
        judge_room(c, 1, "new ids", "lie");
        if (!c->extra)
            say(c, "clone: its count is 0, and it clones one entity at "
                "least");
        else if (!c->id)
            say(c, "clone: source 0 is the id 0, which is no entity");
        c->gives = c->extra;
        c->bytes = 16 * c->extra;
    } else if (c->entry == C_RESIZE)
        judge_resize(c);
    else if (c->entry == C_DESTROY && !c->id)
        say(c, "destroy: the id 0 is no entity");
    else if (c->entry == C_DETACH)
        judge_slot(c);
    else if (c->entry != C_DESTROY)
        judge_value(c);
}

/* A change of the call c, as the module says it after a call of queued. */
static void get_shown(const called_t *c, uint32_t *what, uint32_t *size)
{
    static const uint32_t KINDS[C_ENTRIES] = { [C_CLONE]
        = BRIDGE_CHANGE_CLONE, [C_RESIZE] = BRIDGE_CHANGE_RESIZE,
        [C_SEND] = BRIDGE_CHANGE_SEND, [C_ATTACH] = BRIDGE_CHANGE_ATTACH,
        [C_DETACH] = BRIDGE_CHANGE_DETACH, [C_DESTROY]
        = BRIDGE_CHANGE_DESTROY };
    const bool named = c->entry != C_CLONE && c->entry != C_DESTROY;
    const bool whose = c->entry != C_CLONE && c->entry != C_SEND;
    const bool plain = c->entry == C_SEND || (c->entry == C_ATTACH
        && c->slot);

    *what = KINDS[c->entry] + 10 * (whose ? c->id : 0) + 100 * (named
        ? c->slot + 1 : 0) + 10000 * (plain && TYPES[c->slot].size == 4
        && c->at[0] != AT_ZEROED);
    *size = plain ? TYPES[c->slot].size : c->bytes;
}

/* After call n, a row of changes that fits is the row of the calls before. */
static bool judge_shown(const called_world_t *s, uint32_t n, uint32_t at,
    rules_try_t *t)
{
    const plan_record_t *r = &plan_heard.r[at];
    uint32_t what;
    uint32_t size;

    if (s->c[n].entry != C_QUEUED || !s->c[n].wrote)
        return (true);
    for (uint32_t i = 0; i < n; i++) {
        if (s->c[i].entry < C_CLONE)
            continue;
        r++;
        get_shown(&s->c[i], &what, &size);
        if (strcmp(r->text, "shown") || r->arg[0] != what || r->arg[1] != size)
            return (kept_fail(t, "call %u, queued, shows \"%s\" %u of %u "
                "bytes for the %s of call %u, not %u of %u", n + 1, r->text,
                r->arg[0], r->arg[1], ENTRIES[s->c[i].entry], i + 1, what,
                size));
    }
    return (true);
}

/*
** Each of the first calls gave what the model says. The call after them has a
** fault, so it did nothing, and no later one did either.
*/
static bool judge_gave(const called_world_t *s, uint32_t first, rules_try_t *t)
{
    static const called_t none;
    uint32_t n = 0;

    for (uint32_t i = 0; i < plan_heard.count && i < PLAN_HEARD; i++) {
        const plan_record_t *r = &plan_heard.r[i];
        const called_t *c = n < first ? &s->c[n] : &none;

        if (strcmp(r->text, "gave"))
            continue;
        if (n++ == s->count)
            break;
        if (r->arg[0] != c->gives || r->arg[1] != c->wrote)
            return (kept_fail(t, "call %u, %s, gives %u and writes %u, not "
                "%u and %u", n, ENTRIES[s->c[n - 1].entry], r->arg[0],
                r->arg[1], c->gives, c->wrote));
        if (n <= first && !judge_shown(s, n - 1, i, t))
            return (false);
    }
    return (n == s->count || kept_fail(t, "%u calls gave a result, not %u",
        n, s->count));
}

/*
** In 1 of 3 rows the module states as many bytes of changes as the row queues,
** and in 1 of 6 it states 8 less, so the last change has no room.
*/
static void draw_changes(called_world_t *s, rules_rng_t *r, uint32_t queued)
{
    const uint32_t way = rules_below(r, 6);
    uint32_t last = s->count;

    s->changes = queued && way < 3 ? queued - 8 * (way == 2) : 0;
    while (last && s->c[last - 1].entry < C_CLONE)
        last--;
    if (s->changes && way == 2)
        say(&s->c[last - 1], "its changes of %u bytes are used up",
            s->changes);
}

static void state_changes(bridge_module_config_t *cfg, void *ud)
{
    const called_world_t *s = ud;

    if (s->changes)
        cfg->changes = s->changes;
}

static void add_call(plan_t *p, const called_t *c, uint32_t later)
{
    plan_add(p, "e %u %u %u %u %u %u %u %u %u %u %s", c->entry + later,
        c->delta, c->stated, c->slot, c->id, c->at[0], c->len[0], c->at[1],
        c->len[1], c->extra, c->name);
}

static uint32_t lates;

/*
** The 2 calls that only the phase makes: a find of pc:Late, and a detach that
** names the slot after the last one. A row that names types by their number has
** no such calls, since pc:Late has the first number of no type.
*/
static void add_late(plan_t *p, called_world_t *s)
{
    called_t *c = &s->c[s->count];

    s->late = s->count % 2;
    for (uint32_t i = 0; i < s->count; i++)
        s->late = s->late && !(s->c[i].entry <= C_FIND
            && find_named(&s->c[i]) >= CALLED_TYPES);
    if (!s->late)
        return;
    lates++;
    c[0] = (called_t){ .entry = C_FIND, .name = "pc:Late",
        .gives = BRIDGE_NO_SLOT };
    c[1] = (called_t){ .entry = C_DETACH, .slot = CALLED_NO_SLOT, .id = 1,
        .name = "-" };
    judge_slot(&c[1]);
    add_call(p, &c[0], CALLED_LATER);
    add_call(p, &c[1], CALLED_LATER);
}

static void add_calls(plan_t *p, called_world_t *s, rules_rng_t *r)
{
    uint32_t queued = 0;
    called_t *c;

    for (uint32_t i = 0; i < 5; i++)
        plan_add(p, "t %u %u %u %u %s %s", TYPES[i].size ? BRIDGE_STRUCT
            : BRIDGE_TAG, TYPES[i].storage, TYPES[i].size, TYPES[i].size
            ? 4 : 1, TYPES[i].name, TYPES[i].desc);
    plan_add(p, "f pb:Seen");
    s->count = 1 + rules_below(r, CALLED_MOST);
    for (uint32_t i = 0; i < s->count; i++) {
        c = &s->c[i];
        draw(c, r);
        if (c->entry == C_QUEUED && queued && rules_below(r, 3) == 0)
            c->len[0] = queued - 8 * rules_below(r, 2);
        if (c->entry == C_DESCRIBE && find_named(c) < CALLED_TYPES
            && rules_below(r, 3) == 0)
            c->len[1] = s->sizes[find_named(c)] - 8 * rules_below(r, 2);
        judge(c, s, queued);
        if (c->entry >= C_CLONE)
            queued += BRIDGE_CHANGE_BYTES(c->bytes);
        add_call(p, c, 0);
    }
    add_late(p, s);
    draw_changes(s, r, queued);
    plan_add(p, "a 1 0,1,2,3,4");
}

/* The calls gave what the model says in the init. Now a system makes them. */
static bool repeat(called_world_t *s, rules_try_t *t)
{
    const plan_module_t other = { .identity = CALLED_LATE,
        .file = "planned-two" };
    plan_t p = {};

    if (!judge_gave(s, s->count, t))
        return (false);
    plan_add(&p, "t 1 1 4 4 pc:Late { uint32_t v; }");
    if (s->late && plan_load(&s->w, &p, &other))
        return (kept_fail(t, "no late type: %s", plan_heard.error));
    plan_forget();
    if (bridge_run_phase(s->w.h.w, "update"))
        return (kept_fail(t, "no phase: %s", plan_heard.error));
    if (!s->late)
        return (judge_gave(s, s->count, t));
    s->count += 2;
    return (judge_gave(s, s->count - 1, t) && (plan_said(s->c[s->count
        - 1].says[0]) || kept_fail(t, "a slot before its barrier: \"%s\", and "
        "the model says: %s", plan_heard.error, s->c[s->count - 1].says[0])));
}

static bool try_row(called_world_t *s, rules_rng_t *r, rules_try_t *t)
{
    static const char *const READS[2] = { "pb:Seen", "pc:Late" };
    const plan_module_t m = { .identity = CALLED_ME, .file = "planned",
        .reads = READS, .read_count = 2, .state = state_changes, .ud = s };
    const called_t *c = s->c;
    plan_t p = {};
    uint32_t bad = 0;
    bool said = false;
    int refused;

    add_calls(&p, s, r);
    while (bad < s->count && !c[bad].count)
        bad++;
    plan_forget();
    refused = plan_load(&s->w, &p, &m);
    if (bad == s->count) {
        if (refused)
            return (kept_fail(t, "%u calls with no fault: %s", s->count,
                plan_heard.error));
        said = repeat(s, t) && !bridge_unload(s->w.h.w, CALLED_ME);
        return (said && (!s->late || !bridge_unload(s->w.h.w, CALLED_LATE)));
    }
    for (uint32_t i = 0; i < c[bad].count; i++)
        said = said || plan_said(c[bad].says[i]);
    return ((refused && said && judge_gave(s, bad, t))
        || kept_fail(t, "\"%s\" %s: %s; the model says: %s",
        p.lines[6 + bad], refused ? "is refused" : "loads",
        plan_heard.error, c[bad].says[0]));
}

/* The size of the description of each type, which the host gives too. */
static bool measure(called_world_t *s, rules_try_t *t)
{
    const plan_module_t other = { .identity = "pb:two@0.1.0",
        .file = "planned" };
    const plan_module_t me = { .identity = CALLED_ME, .file = "planned" };
    plan_t p[2] = {};
    bool ok;

    for (uint32_t i = 0; i < CALLED_TYPES; i++)
        plan_add(&p[i < 5], "t %u %u %u %u %s %s", TYPES[i].size
            ? BRIDGE_STRUCT : BRIDGE_TAG, TYPES[i].storage, TYPES[i].size,
            TYPES[i].size ? 4 : 1, TYPES[i].name, TYPES[i].desc);
    ok = !plan_load(&s->w, &p[0], &other) && !plan_load(&s->w, &p[1], &me);
    for (uint32_t i = 0; ok && i < CALLED_TYPES; i++)
        s->sizes[i] = (uint32_t)bridge_describe(s->w.h.w, TYPES[i].name, 0,
            (bridge_buffer_t){ nullptr, 0 });
    return ((ok && !bridge_unload(s->w.h.w, CALLED_ME))
        || kept_fail(t, "no types: %s", plan_heard.error));
}

bool rules_called(rules_try_t *t)
{
    static called_world_t s;
    rules_rng_t r = { t->seed * 0x9e3779b97f4a7c15ull + 67 };
    bool ok;

    plan_room.leaves = true;
    s = (called_world_t){ .w = { .wide = true, .set = lay_budget,
        .ud = &s }, .references = rules_below(&r, 4) != 0 };
    ok = (!plan_open(&s.w) || kept_fail(t, "no world: %s",
        plan_heard.error)) && measure(&s, t);
    for (uint32_t i = 0; ok && i < CALLED_TRIES; i++)
        ok = try_row(&s, &r, t);
    plan_close(&s.w);
    printf("called: seed %llu: %u rows\n", (unsigned long long)t->seed,
        CALLED_TRIES);
    rules_need("a row with a type that comes after its init", lates);
    return (ok);
}
