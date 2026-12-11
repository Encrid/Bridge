/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "abi_entry.h"

const void *abi_get_stated(module_t *m, uint64_t at, uint32_t len,
    const char *entry)
{
    const void *head = get_scratch(m, at, sizeof(uint32_t));
    uint32_t size;

    if (!head) {
        abi_refuse(m, "%s: what it states lies outside the scratch arena",
            entry);
        return (nullptr);
    }
    memcpy(&size, head, sizeof(size));
    if (size != len) {
        abi_refuse(m, "%s: its statement has %u bytes, and this Bridge "
            "reads %u", entry, size, len);
        return (nullptr);
    }
    if (get_scratch(m, at, len))
        return (head);
    abi_refuse(m, "%s: what it states lies outside the scratch arena", entry);
    return (nullptr);
}
