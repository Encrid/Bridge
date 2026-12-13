/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "tests_inside.h"

BACKEND_EXPORT int instance_copy(backend_instance_t *to,
    const backend_instance_t *from, backend_err_t *err)
{
    to->copied = true;
    if (os_lib_get_symbol(to->m->lib, "test_copy_fails")) {
        snprintf(err->text, sizeof(err->text), "the module asks it to fail");
        return (1);
    }
    if (!os_lib_get_symbol(to->m->lib, "test_copy_nothing"))
        memcpy(to->own, from->own, sizeof(to->own));
    return (0);
}
