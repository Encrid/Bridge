/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "abi.h"
#include "bridge_cut.h"
#include "storage_publish.h"

bool abi_has_spans(const module_t *m, uint32_t types)
{
    return (count_span_bytes(m->system_count, m->observer_count, types,
        storage_count_tables(m->w->storage)) <= m->spans_len);
}

int abi_check_spans(module_t *m, uint32_t types, uint32_t systems,
    uint32_t observers)
{
    const uint32_t tables = storage_count_tables(m->w->storage);
    const uint32_t held = m->declared_count + m->asked_count + types;
    const uint64_t need = count_span_bytes(m->system_count + systems,
        m->observer_count + observers, held, tables);
    const uint32_t more = 8u * BRIDGE_CUT(spans_need);

    if (need + more <= m->spans_len || (!m->in_init && BRIDGE_CUT(find_room)))
        return (0);
    return (abi_refuse(m, "its spans of %u bytes do not hold a column_base "
        "of %u types by %u tables, which with its queries is %llu bytes at "
        "this call, and a later one can need more: load it once with large "
        "spans, and read spans_peak",
        m->spans_len, held, tables, (unsigned long long)need));
}
