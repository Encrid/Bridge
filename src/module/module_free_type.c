/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdlib.h>

#include "module.h"

void module_free_type(declared_type_t *c)
{
    if (!c)
        return;
    schema_free(&c->s);
    free(c->runs);
    free(c->lost);
    free(c->deps);
    free(c->name);
    free(c->zero);
    free(c->desc);
    free(c);
}
