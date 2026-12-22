/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "cases.h"

static const char ME[] = "shown:shown@0.1.0";

static const char *const ARGS[] = { "skip-after", "skip-apart",
    "skip-refused", "skip-toggled", "skip-only", "skip-absent", "skip-once",
    "skip-twice" };

static const char *const SPECS[] = { "X-1 Ap1", "X-1 Ap0", "Ap2 Aw0",
    "Ap2 Tl0", "Dl2", "Dl0", "Ap2 Dp2", "Ap2|Dp2" };

static uint32_t type_of(host_t *h, char c)
{
    if (c == 'w')
        return (999);
    if (c == '-')
        return (0);
    if (c == 'p')
        return (test_find_type(h, "shown:Pos"));
    return (test_find_type(h, "shown:Lit"));
}

static const char *write_spec(host_t *h, const char *spec,
    const uint64_t *ids)
{
    static const bool on = true;
    static const uint32_t kinds[] = { BRIDGE_EDIT_ATTACH, BRIDGE_EDIT_DETACH,
        BRIDGE_EDIT_DESTROY, BRIDGE_EDIT_TOGGLE };
    bridge_edit_t edits[4];
    uint32_t n = 0;

    while (*spec && *spec != '|' && n < 4) {
        edits[n] = (bridge_edit_t){ kinds[strchr("ADXT", *spec) - "ADXT"],
            type_of(h, spec[1]), ids[spec[2] - '0'], nullptr };
        if (*spec == 'T')
            edits[n].value = &on;
        n++;
        spec += spec[3] == ' ' ? 4 : 3;
    }
    printf("list %d\n", bridge_write(h->w, ME, edits, n));
    return (*spec == '|' ? spec + 1 : spec);
}

static void make_ids(host_t *h, uint64_t *ids)
{
    uint32_t pos = test_find_type(h, "shown:Pos");
    bridge_edit_t made[3];

    printf("spawned %d\n", bridge_spawn(h->w, ME, ids, 3));
    for (int i = 0; i < 3; i++)
        made[i] = (bridge_edit_t){ BRIDGE_EDIT_ATTACH, pos, ids[i], nullptr };
    printf("made %d\n", bridge_write(h->w, ME, made, 3));
    made[0] = (bridge_edit_t){ BRIDGE_EDIT_DESTROY, 0, ids[2], nullptr };
    printf("gone %d\n", bridge_write(h->w, ME, made, 1));
}

void test_say_skip_list(host_t *h)
{
    uint32_t pos = test_find_type(h, "shown:Pos");
    uint64_t ids[3] = {};
    uint64_t fresh = 0;
    const char *spec = "";
    bridge_edit_t late = { BRIDGE_EDIT_ATTACH, pos, 0, nullptr };

    for (size_t i = 0; i < sizeof(ARGS) / sizeof(*ARGS); i++)
        if (!strcmp(h->arg, ARGS[i]))
            spec = SPECS[i];
    make_ids(h, ids);
    while (*spec)
        spec = write_spec(h, spec, ids);
    host_run_frames(h, 2);
    test_say_modules(h);
    printf("fresh %d\n", bridge_spawn(h->w, ME, &fresh, 1));
    late.id = fresh;
    printf("after the phase %d\n", bridge_write(h->w, ME, &late, 1));
}

void test_say_skip_heard(host_t *h)
{
    uint32_t pos = test_find_type(h, "shown:Pos");
    uint64_t ids[2] = {};
    bridge_edit_t list[2];

    printf("spawned %d\n", bridge_spawn(h->w, ME, ids, 2));
    list[0] = (bridge_edit_t){ BRIDGE_EDIT_DESTROY, 0, ids[1], nullptr };
    list[1] = list[0];
    printf("gone %d\n", bridge_write(h->w, ME, list, 1));
    list[0] = (bridge_edit_t){ BRIDGE_EDIT_ATTACH, pos, ids[0], nullptr };
    printf("heard list %d\n", bridge_write(h->w, ME, list,
        strcmp(h->arg, "skip-heard-dead") ? 1 : 2));
    if (strstr(h->arg, "left"))
        printf("left list %d\n", bridge_write(h->w, ME, &list[1],
            strcmp(h->arg, "skip-heard-left-dead") ? 0 : 1));
}
