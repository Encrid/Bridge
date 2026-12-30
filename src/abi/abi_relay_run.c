/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "abi_declare.h"
#include "bridge_cut.h"

bool abi_accepts(module_t *m, const declared_type_t *type, const char *name,
    uint32_t rows)
{
    uint32_t i = 0;
    bool cut = BRIDGE_CUT(reload_losses);

    while (i < m->loss_count && strcmp(m->losses[i], name))
        i++;
    if ((i == m->loss_count) | cut)
        return (false);
    m->loss_rows[i].type = type;
    if (rows)
        m->loss_rows[i].rows = rows + 1;
    return (true);
}

void abi_add_run(relaying_t *l, uint32_t from, uint32_t to, uint32_t len)
{
    uint32_t room = l->run_room ? 2 * l->run_room : 8;
    storage_run_t *runs = l->runs;

    if (l->run_count == l->run_room) {
        runs = realloc(l->runs, (size_t)room * sizeof(*runs));
        l->short_of |= !runs;
        if (!runs)
            return;
        l->run_room = room;
        l->runs = runs;
    }
    l->runs[l->run_count] = (storage_run_t){ from, to, len };
    l->run_count++;
}

static bool is_said(const relaying_t *l, const char *name)
{
    size_t len = strlen(name);
    const char *at = l->lost_len ? strstr(l->lost, name) : nullptr;

    while (at && at[len] != '\'')
        at = strstr(at + 1, name);
    return (at && !BRIDGE_CUT(relay_lost_twice));
}

void abi_say_lost(relaying_t *l, const char *name)
{
    size_t left = sizeof(l->lost) - l->lost_len;
    int said;
    bool gone = BRIDGE_CUT(relay_lost_field);

    if ((abi_accepts(l->m, l->type, name, l->rows) || left < 2) | gone)
        return;
    if (is_said(l, name))
        return;
    said = snprintf(l->lost + l->lost_len, left, "%s'%s'",
        l->lost_len ? ", " : "", name);
    l->lost_len += (size_t)said < left ? (size_t)said : left - 1;
}

void abi_forget_runs(declared_type_t *c)
{
    free(c->runs);
    free(c->lost);
    c->runs = nullptr;
    c->lost = nullptr;
}
