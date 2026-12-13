/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "abi.h"

int abi_clone_now(void *ud, const uint64_t *a, uint64_t *r)
{
    return (abi_apply_now(ud, abi_clone(ud, a, r)));
}

int abi_resize_now(void *ud, const uint64_t *a, uint64_t *r)
{
    return (abi_apply_now(ud, abi_resize(ud, a, r)));
}

int abi_send_now(void *ud, const uint64_t *a, uint64_t *r)
{
    return (abi_apply_now(ud, abi_send(ud, a, r)));
}
