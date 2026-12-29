/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "rules_kept.h"

static const char ME[] = "aimer:aimer@0.1.0";
static const char *const TYPES[4] = { "aimer:Link", "aimer:Lit",
    "aimer:Near", "aimer:Pad" };

/* How often a pad left the walk of the system that wrote it. */
static uint32_t moves;

static bool open_one(plan_world_t *w)
{
    bridge_artifact_t a;

    w->wide = true;
    host_state_plain(&a, ME, nullptr);
    host_name_module(&a, "aimer");
    a.cfg.spawns = 64;
    return (!plan_open(w) && !bridge_load(w->h.w, &a));
}

bool written_open(written_t *s, rules_try_t *t)
{
    if (!open_one(&s->peer) || !open_one(&s->w)
        || bridge_spawn(s->w.h.w, ME, s->ids, LINKED))
        return (kept_fail(t, "no world: %s", plan_heard.error));
    for (uint32_t k = 0; k < 4; k++)
        s->types[k] = plan_find_type(s->w.h.w, TYPES[k]);
    return (true);
}

/* A table whose last row went after the write has no column to list. */
static bool is_gone(bridge_world_t *w, uint32_t table)
{
    static bridge_table_row_t rows[64];
    const int n = bridge_list_tables(w, rows, 64);
    int i = 0;

    while (i < n && rows[i].table != table)
        i++;
    return (i == n);
}

/*
** The list names the column of each table where a system flipped a toggle or
** pressed a pad, and the reader after them finds in each count the bits that are on.
*/
bool written_judge(written_t *s, uint32_t since, rules_try_t *t)
{
    const plan_record_t *k = plan_heard.r;
    bridge_changed_t list[64];
    const int n = bridge_read_changes(s->w.h.w, since, list, 64);
    uint32_t type;
    int at;

    for (uint32_t i = 0; i < plan_heard.count && i < PLAN_HEARD; i++) {
        if (!strcmp(k[i].text, "look") && k[i].arg[0] != k[i].arg[1])
            return (kept_fail(t, "the tables count %u toggles on, and %u "
                "are", k[i].arg[0], k[i].arg[1]));
        if (strcmp(k[i].text, "flip") && strcmp(k[i].text, "press"))
            continue;
        type = s->types[k[i].text[0] == 'f' ? 1 : 3];
        at = 0;
        while (at < n && (list[at].table != k[i].arg[1]
            || list[at].type != type))
            at++;
        moves += !strcmp(k[i].system, "move");
        s->flips[k[i].text[0] == 'p' ? 2 : strstr(k[i].system, "near")
            != nullptr]++;
        if (at >= n && !is_gone(s->w.h.w, k[i].arg[1]))
            return (kept_fail(t, "'%s' says %s for table %u, and the changes "
                "do not list it", k[i].system, k[i].text, k[i].arg[1]));
    }
    return (true);
}

/*
** Detaches a type from each entity, and gives what a run of the systems
** changes. The first run moves the tick past the changes of the detach.
*/
static int run_without(written_t *s, uint32_t type, bridge_changed_t list[64],
    rules_try_t *t)
{
    bridge_edit_t e[LINKED];
    uint32_t since;

    for (uint32_t i = 0; i < LINKED; i++)
        e[i] = (bridge_edit_t){ BRIDGE_EDIT_DETACH, type, s->ids[i],
            nullptr };
    if (bridge_write(s->w.h.w, ME, e, LINKED)) {
        (void)kept_fail(t, "no detach: %s", plan_heard.error);
        return (-1);
    }
    if (!bridge_run_phase(s->w.h.w, "update")) {
        since = (uint32_t)bridge_read_tick(s->w.h.w);
        if (!bridge_run_phase(s->w.h.w, "update"))
            return (bridge_read_changes(s->w.h.w, since, list, 64));
    }
    (void)kept_fail(t, "no phase: %s", plan_heard.error);
    return (-1);
}

/*
** A write term marks no column of a sparse set with no row. With no link too,
** the terms of no system match a table, so none of them marks a column.
*/
static bool judge_near(written_t *s, rules_try_t *t)
{
    static uint32_t idle;
    bridge_changed_t list[64];
    int n = run_without(s, s->types[2], list, t);

    for (int i = 0; i < n; i++)
        if (!list[i].table && list[i].type == s->types[2])
            return (kept_fail(t, "the changes list a sparse set with no "
                "row"));
    if (n < 0)
        return (false);
    n = run_without(s, s->types[0], list, t);
    for (int i = 0; i < n; i++)
        if (list[i].type == s->types[1] || list[i].type == s->types[3])
            return (kept_fail(t, "the changes list type %u in table %u, and "
                "no system matched a table", list[i].type, list[i].table));
    idle += bridge_read_changes(s->w.h.w, 0, list, 64) > 0;
    rules_need("a run of systems that match no table", idle);
    return (n >= 0);
}

/*
** Gives new entities in the place of the first ones. The system end leaves
** one with a target that has no toggle, and this destroys it. The
** write skips the dead ones.
*/
static bool renew(written_t *s, uint32_t count)
{
    bridge_edit_t e[LINKED];

    for (uint32_t i = 0; i < count; i++)
        e[i] = (bridge_edit_t){ BRIDGE_EDIT_DESTROY, 0, s->ids[i], nullptr };
    return (bridge_write(s->w.h.w, ME, e, count) != 1
        && !bridge_spawn(s->w.h.w, ME, s->ids, count));
}

/*
** The first 1 to 3 entities alone keep a link, each to one of the others, and
** each of the others has the toggle.
** 2 of the others have a pad: the system move writes 1 of them, and detaches
** its toggle. The system end then writes each target with a toggle, and
** destroys the entities of its walk.
*/
bool written_end(written_t *s, rules_rng_t *r, rules_try_t *t)
{
    const uint32_t count = 1 + rules_below(r, 3);
    bridge_edit_t e[2 * LINKED + 2];
    uint32_t since;
    int64_t base;
    bool ok;

    if (!judge_near(s, t))
        return (false);
    for (uint32_t i = 0; i < LINKED; i++) {
        e[i] = (bridge_edit_t){ i < count ? BRIDGE_EDIT_ATTACH
            : BRIDGE_EDIT_DETACH, s->types[0], s->ids[i],
            &s->ids[count + rules_below(r, LINKED - count)] };
        e[LINKED + i] = (bridge_edit_t){ BRIDGE_EDIT_ATTACH, s->types[1],
            s->ids[count + i % (LINKED - count)], nullptr };
    }
    for (uint32_t i = 0; i < 2; i++)
        e[2 * LINKED + i] = (bridge_edit_t){ BRIDGE_EDIT_ATTACH, s->types[3],
            s->ids[count + i], s->ids };
    if (bridge_write(s->w.h.w, ME, e, 2 * LINKED + 2))
        return (kept_fail(t, "no links: %s", plan_heard.error));
    base = bridge_read_tick(s->w.h.w);
    since = (uint32_t)base;
    if (!kept_carry(&s->w, &s->peer, -1, t))
        return (false);
    plan_forget();
    if (bridge_run_phase(s->w.h.w, "present"))
        return (kept_fail(t, "no end: %s", plan_heard.error));
    ok = written_judge(s, since, t);
    rules_need("a pad that leaves the walk after its write", moves);
    return (ok && kept_carry(&s->w, &s->peer, base, t)
        && (renew(s, count) || kept_fail(t, "no entities: %s",
        plan_heard.error)));
}
