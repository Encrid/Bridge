/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "rules_kept.h"

void changes_show(const changes_t *s, changes_shown_t *n)
{
    n->count = bridge_list_tables(s->w.h.w, n->rows, CHANGES_SEEN);
    for (int i = 0; i < n->count; i++)
        for (uint32_t k = 0; k < n->rows[i].rows && k < CHANGES_ENTITIES; k++)
            n->ids[i][k] = n->rows[i].ids[k];
}

/* Whether table id has the same rows in both, or is in neither. */
static bool is_same(const changes_shown_t *a, const changes_shown_t *b,
    uint32_t id)
{
    int i = 0;
    int k = 0;

    while (i < a->count && a->rows[i].table != id)
        i++;
    while (k < b->count && b->rows[k].table != id)
        k++;
    if (i == a->count || k == b->count)
        return (i == a->count && k == b->count);
    return (a->rows[i].rows == b->rows[k].rows && !memcmp(a->ids[i],
        b->ids[k], 8u * a->rows[i].rows));
}

static bool has_item(const bridge_changed_t *list, int count, uint32_t table,
    uint32_t type)
{
    for (int i = 0; i < count; i++)
        if (list[i].table == table && list[i].type == type)
            return (true);
    return (false);
}

/*
** The list since the tick names each sparse set that changed, and the rows
** of each table that changed, and no other. After more than 1 write, a table
** that is as it was can have changed between them. A column of a table is
** in the list only if an edit was of its type.
*/
bool changes_judge(const changes_t *s, uint32_t since,
    const changes_shown_t *was, rules_try_t *t)
{
    bridge_changed_t list[CHANGES_SEEN];
    changes_shown_t now;
    bool listed;
    bool same;
    const int n = bridge_read_changes(s->w.h.w, since, list, CHANGES_SEEN);

    changes_show(s, &now);
    if (has_item(list, n, 0, s->message))
        return (kept_fail(t, "a message is in the list"));
    for (uint32_t k = 2; k < CHANGES_TYPES; k++)
        if (has_item(list, n, 0, s->types[k]) != s->changed[k])
            return (kept_fail(t, "the sparse set T%u %s, and the list says "
                "the other", k, s->changed[k] ? "changed" : "is the same"));
    for (uint32_t id = 1; id < CHANGES_SEEN; id++) {
        for (uint32_t k = 0; k < 2; k++)
            if (has_item(list, n, id, s->types[k]) && !s->changed[k])
                return (kept_fail(t, "T%u of table %u is the same, and the "
                    "list says it changed", k, id));
        listed = has_item(list, n, id, BRIDGE_CHANGED_ROWS);
        same = is_same(was, &now, id);
        if (listed == same && (!same || s->edits == 1))
            return (kept_fail(t, "the rows of table %u %s, and the list says "
                "the other", id, same ? "are the same" : "changed"));
    }
    return (true);
}
