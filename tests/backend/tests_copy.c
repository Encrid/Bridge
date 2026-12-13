/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "tests_inside.h"

BACKEND_EXPORT int instance_copy(backend_instance_t *to,
    const backend_instance_t *from, [[maybe_unused]] backend_err_t *err)
{
    memcpy(to->own, from->own, sizeof(to->own));
    return (0);
}
