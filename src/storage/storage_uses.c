/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdlib.h>

#include "storage.h"
#include "storage_set.h"

bool storage_make_writable(storage_t *r, module_t *m)
{
    if (!m->writable)
        m->writable = calloc(2 * (size_t)r->words, sizeof(*m->writable));
    return (m->writable != nullptr);
}

void storage_let_use(const storage_t *r, module_t *m,
    const storage_type_t *type, bool write)
{
    set_put(m->writable + r->words, type->id);
    if (write)
        set_put(m->writable, type->id);
}

void storage_end_use(const storage_t *r, module_t *m,
    const storage_type_t *type)
{
    set_take(m->writable + r->words, type->id);
    set_take(m->writable, type->id);
}
