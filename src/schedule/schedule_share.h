/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef BRIDGE_SRC_SCHEDULE_SHARE_H
    #define BRIDGE_SRC_SCHEDULE_SHARE_H

    #include "inside.h"

static inline void schedule_share_fields(module_t *k, const module_t *m)
{
    k->access_at = m->access_at;
    k->spans_end = m->spans_end;
    k->declared = m->declared;
    k->policy = m->policy;
    k->may_write = m->may_write;
    k->writable = m->writable;
    k->declared_count = m->declared_count;
    k->asked_count = m->asked_count;
    k->found_count = m->found_count;
}

#endif
