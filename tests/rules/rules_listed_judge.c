/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "rules_listed.h"

constexpr uint8_t FILL = 0xa5;

/* The rooms of the lists, with more items than any list has. */
static union {
    bridge_module_info_t info[LISTED_MOST];
    bridge_module_usage_row_t usage[LISTED_MOST];
    bridge_system_row_t row[2 * LISTED_MOST];
    bridge_system_term_t term[2 * LISTED_MOST];
    bridge_profile_row_t calls[2 * LISTED_MOST];
    uint32_t place[2 * LISTED_MOST];
    uint8_t bytes[4096];
} room;

/* Fills the room, and gives how many items the next call may write. */
static int offer(listed_t *l, uint32_t count)
{
    memset(room.bytes, FILL, sizeof(room.bytes));
    return ((int)rules_below(&l->r, count + 2));
}

/* The call gave the count, and wrote no byte after its items. */
static bool judge_room(const char *what, int got, uint32_t count, int max,
    size_t size, rules_try_t *t)
{
    const size_t items = (uint32_t)max < count ? (uint32_t)max : count;

    for (size_t i = items * size; i < sizeof(room.bytes); i++)
        if (room.bytes[i] != FILL)
            return (kept_fail(t, "%s with a room of %d of %u items writes "
                "byte %zu", what, max, count, i));
    return (got == (int)count || kept_fail(t, "%s gives %d, and not %u", what,
        got, count));
}

static bool is_listed(const listed_t *l, uint32_t module)
{
    uint32_t i = 0;

    while (i < l->module_count && l->modules[i] != module)
        i++;
    return (i < l->module_count);
}

static uint32_t count_own(const listed_t *l, uint32_t module, bool observer)
{
    uint32_t n = 0;

    for (uint32_t i = 0; i < l->count; i++)
        n += l->s[i].module == module && l->s[i].observer == observer;
    return (n);
}

static bool judge_modules(listed_t *l, rules_try_t *t)
{
    const uint32_t n = l->module_count;
    int max = offer(l, n);
    int got = bridge_list_modules(l->w.h.w, room.info, max);

    if (!judge_room("bridge_list_modules", got, n, max, sizeof(*room.info),
        t))
        return (false);
    for (int i = 0; i < max && i < got; i++)
        if (strcmp(room.info[i].identity, LISTED_NAMES[l->modules[i]])
            || room.info[i].state != BRIDGE_RUNNING
            || room.info[i].split != 1)
            return (kept_fail(t, "module %d is %s, state %u", i,
                room.info[i].identity, room.info[i].state));
    max = offer(l, n);
    got = bridge_module_usage(l->w.h.w, room.usage, max);
    if (!judge_room("bridge_module_usage", got, n, max, sizeof(*room.usage),
        t))
        return (false);
    for (int i = 0; i < max && i < got; i++)
        if (strcmp(room.usage[i].identity, LISTED_NAMES[l->modules[i]])
            || room.usage[i].systems != count_own(l, l->modules[i], false)
            || room.usage[i].observers != count_own(l, l->modules[i], true)
            || room.usage[i].spans_peak > room.usage[i].spans)
            return (kept_fail(t, "the usage of module %d is of %s, with %u "
                "systems", i, room.usage[i].identity,
                room.usage[i].systems));
    return (true);
}

static bool is_row(const listed_system_t *s, const bridge_system_row_t *row)
{
    static const char *const PHASES[2] = { "update", "present" };
    const char name[3] = { s->observer ? 'o' : 's', (char)('a' + s->slot) };

    return (!strcmp(row->identity, LISTED_NAMES[s->module])
        && !strcmp(row->name, name) && row->slices == 1
        && row->terms == s->terms && row->events == s->events && (s->observer ? !row->phase
            : row->phase && !strcmp(row->phase, PHASES[s->phase])));
}

/* The profile names a system by its module with no version. */
static bool is_full(const listed_system_t *s, const char *name)
{
    char want[40];

    (void)snprintf(want, sizeof(want), "%.*s:%c%c",
        (int)strcspn(LISTED_NAMES[s->module], "@"), LISTED_NAMES[s->module],
        s->observer ? 'o' : 's', 'a' + s->slot);
    return (name && !strcmp(name, want));
}

static bool judge_rows(listed_t *l, rules_try_t *t)
{
    int max = offer(l, l->count);
    int got = bridge_list_systems(l->w.h.w, room.row, max);

    if (!judge_room("bridge_list_systems", got, l->count, max,
        sizeof(*room.row), t))
        return (false);
    for (int i = 0; i < max && i < got; i++)
        if (!is_row(&l->s[i], &room.row[i]))
            return (kept_fail(t, "place %d is %s of %s", i,
                room.row[i].name, room.row[i].identity));
    max = offer(l, l->count);
    got = bridge_profile(l->w.h.w, room.calls, max);
    if (!judge_room("bridge_profile", got, l->count, max,
        sizeof(*room.calls), t))
        return (false);
    for (int i = 0; i < max && i < got; i++) {
        if (room.calls[i].calls != l->s[i].calls
            || (l->s[i].calls == 0 && room.calls[i].nanos))
            return (kept_fail(t, "place %d has %llu calls, and not %llu",
                i, (unsigned long long)room.calls[i].calls,
                (unsigned long long)l->s[i].calls));
        if (!is_full(&l->s[i], room.calls[i].name))
            return (kept_fail(t, "the profile has '%.40s' at place %d",
                room.calls[i].name ? room.calls[i].name : "", i));
    }
    return (true);
}

/* The slots before s: those that it states, and all before these. */
static uint32_t reach(const listed_t *l, const listed_system_t *s)
{
    uint32_t all = s->before;

    for (uint32_t k = 0; k < l->count; k++)
        if (l->s[k].module == s->module && l->s[k].observer == s->observer
            && (s->before >> l->s[k].slot & 1))
            all |= reach(l, &l->s[k]);
    return (all);
}

/* The systems that system i runs after, from the lowest place. */
static bool judge_after(listed_t *l, uint32_t i, rules_try_t *t)
{
    const listed_system_t *s = &l->s[i];
    const uint32_t before = reach(l, s);
    uint32_t want[LISTED_OWN];
    uint32_t n = 0;
    int max;
    int got;

    for (uint32_t k = 0; k < l->count; k++)
        if (l->s[k].module == s->module && l->s[k].observer == s->observer
            && (before >> l->s[k].slot & 1))
            want[n++] = k;
    max = offer(l, n);
    got = bridge_system_after(l->w.h.w, i, room.place, max);
    if (!judge_room("bridge_system_after", got, n, max, sizeof(*room.place),
        t))
        return (false);
    return (!memcmp(room.place, want, (size_t)(max < got ? max : got)
        * sizeof(*want)) || kept_fail(t, "system %u runs after %u, and not "
        "%u", i, room.place[0], want[0]));
}

static bool judge_system(listed_t *l, uint32_t i, rules_try_t *t)
{
    const listed_system_t *s = &l->s[i];
    const int max = offer(l, s->terms);
    const int got = bridge_system_terms(l->w.h.w, i, room.term, max);

    if (!judge_room("bridge_system_terms", got, s->terms, max,
        sizeof(*room.term), t))
        return (false);
    for (int k = 0; k < max && k < got; k++) {
        const listed_term_t *m = &s->term[k];
        const char name[6] = { 'p', LISTED_NAMES[s->module][1], ':', 'T',
            (char)('0' + m->type) };
        const bool not = m->oper == BRIDGE_NOT
            || m->oper == BRIDGE_TARGET_NOT;

        if (room.term[k].type != plan_find_type(l->w.h.w, name)
            || room.term[k].access != (not ? BRIDGE_READ : m->access)
            || room.term[k].pad || room.term[k].oper != m->oper)
            return (kept_fail(t, "term %d of system %u is %u.%u.%u, and not "
                "%s.%u.%u", k, i, room.term[k].type,
                (uint32_t)room.term[k].access, (uint32_t)room.term[k].oper,
                name, m->access, m->oper));
    }
    if (bridge_system_on(l->w.h.w, i) != !s->off)
        return (kept_fail(t, "system %u is %s", i, s->off ? "on" : "off"));
    return (judge_after(l, i, t));
}

/* What each list gives now, and -1 for a place past the systems. */
bool listed_judge(listed_t *l, rules_try_t *t)
{
    const uint32_t past = l->count + rules_below(&l->r, 3);
    bridge_world_t *w = l->w.h.w;
    bool ok = judge_modules(l, t) && judge_rows(l, t);

    for (uint32_t i = 0; ok && i < l->count; i++)
        ok = judge_system(l, i, t);
    if (ok && (bridge_system_on(w, past) != -1 || bridge_system_after(w,
        past, nullptr, 0) != -1 || bridge_system_terms(w, past, nullptr, 0)
        != -1 || bridge_list_systems(w, nullptr, 0) != (int)l->count))
        return (kept_fail(t, "a place past the list is no -1"));
    return (ok);
}

/* A place past the list of the types names none, in each call that takes 1. */
static bool names_none(const listed_t *l, uint32_t count, rules_try_t *t)
{
    const bridge_system_term_t term = { .type = count, .oper = BRIDGE_AND,
        .access = BRIDGE_READ };
    const bridge_match_t q = { .terms = &term, .count = 1 };
    const void *items = nullptr;
    char says[80];

    snprintf(says, sizeof(says), "term 0 names type %u, and the world has %u",
        count, count);
    plan_forget();
    return ((bridge_read_value(l->w.h.w, 0, count, (bridge_buffer_t){}) == -1
        && bridge_read_list(l->w.h.w, (bridge_list_ref_t){ 0, count, 0 },
        &items, nullptr) == -1 && bridge_match(l->w.h.w, &q, nullptr, 0) < 0
        && plan_said(says)) || kept_fail(t, "of %u types, a call takes the "
        "type %u: %s", count, count, plan_heard.error));
}

/*
** The types are in the order of the bytes of their names. So the place of one
** tells its module, and which type of it.
*/
static bool is_stated(const listed_t *l, uint32_t place)
{
    const bridge_description_t *d = (const void *)room.bytes;
    const bridge_declared_t *is = &d->declaration;
    const listed_stated_t *c = &LISTED_TYPE[place % LISTED_TYPES];
    uint32_t skip = place / LISTED_TYPES;
    uint32_t module = 0;
    char name[8];

    while (!is_listed(l, module) || skip--)
        module++;
    snprintf(name, sizeof(name), "p%c:T%u", LISTED_NAMES[module][1],
        place % LISTED_TYPES);
    return (is->kind == c->kind && is->storage == c->storage
        && is->size == c->size && is->align == c->align
        && is->on_destroy == (c->keeps ? BRIDGE_ON_DESTROY_KEEP
        : BRIDGE_ON_DESTROY_REMOVE) && d->on_clone == (c->skips
        ? BRIDGE_ON_CLONE_SKIP : BRIDGE_ON_CLONE_COPY)
        && is->name_len == strlen(name) && !memcmp(room.bytes + is->name,
        name, is->name_len) && is->desc_len == strlen(c->desc)
        && !memcmp(room.bytes + is->desc, c->desc, is->desc_len));
}

/* Each type by its place and by its name, with a room and without one. */
bool listed_judge_types(listed_t *l, rules_try_t *t)
{
    const bridge_description_t *d = (const void *)room.bytes;
    bridge_world_t *w = l->w.h.w;
    const int count = bridge_count_types(w);
    char name[16];

    for (uint32_t i = 0; i < l->module_count * LISTED_TYPES; i++) {
        int64_t len = bridge_describe(w, nullptr, i, (bridge_buffer_t){});
        const uint64_t small = rules_below(&l->r, (uint32_t)len);

        (void)offer(l, 0);
        if (bridge_describe(w, nullptr, i, (bridge_buffer_t){ room.bytes,
            small }) != len || room.bytes[0] != FILL)
            return (kept_fail(t, "type %u writes into a small room", i));
        if (len <= 0 || bridge_describe(w, nullptr, i, (bridge_buffer_t){
            room.bytes, (uint64_t)len }) != len || room.bytes[len] != FILL)
            return (kept_fail(t, "type %u has %lld bytes", i,
                (long long)len));
        if (!is_stated(l, i))
            return (kept_fail(t, "type %u of the list is not as its module "
                "stated it", i));
        snprintf(name, sizeof(name), "%.*s", (int)d->declaration.name_len,
            (const char *)room.bytes + d->declaration.name);
        if (bridge_describe(w, name, UINT32_MAX, (bridge_buffer_t){}) != len
            || plan_find_type(w, name) != i)
            return (kept_fail(t, "type %u is not %s by its name", i, name));
    }
    if (bridge_describe(w, "pa:None", 0, (bridge_buffer_t){}) || (count > 0
        && bridge_describe(w, nullptr, (uint32_t)count, (bridge_buffer_t){})))
        return (kept_fail(t, "a type that is not there has a size"));
    return (names_none(l, (uint32_t)count, t));
}
