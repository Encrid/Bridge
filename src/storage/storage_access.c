/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "bridge_claim.h"
#include "storage.h"
#include "storage_publish.h"

static uint32_t find_slot(const module_t *m, const declared_type_t *c)
{
    uint32_t slot = 0;

    while (m->declared[slot] != c) {
        slot++;
        BRIDGE_CLAIM(slot < m->declared_count);
    }
    return (slot);
}

static void write_row(const module_t *m, const bridge_system_t *s,
    uint8_t *row)
{
    uint32_t slot;
    uint8_t access;

    memset(row, 0, m->declared_count);
    for (uint32_t i = 0; i < s->terms; i++) {
        if (!s->term[i].touches)
            continue;
        slot = find_slot(m, s->term[i].touches);
        access = s->term[i].writes ? BRIDGE_WRITE : BRIDGE_READ;
        if (row[slot] < access)
            row[slot] = access;
    }
}

void storage_publish_access(publish_t *p)
{
    const module_t *m = p->m;
    uint8_t *row = p->access;

    if (!p->all)
        return;
    for (uint32_t i = 0; i < m->system_count; i++) {
        write_row(m, m->systems[i], row);
        row += m->declared_count;
    }
    for (uint32_t i = 0; i < m->observer_count; i++) {
        write_row(m, m->observers[i], row);
        row += m->declared_count;
    }
}
