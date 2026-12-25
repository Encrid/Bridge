/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdlib.h>
#include <string.h>

#include "bridge_cut.h"
#include "schema_reader.h"

static int check_order(schema_reader_t *r, schema_name_t *names,
    uint32_t count)
{
    uint32_t i = 1;
    bool cut = BRIDGE_CUT(schema_name_twice);

    schema_sort_names(names, count);
    while (i < count && strcmp(names[i - 1].name, names[i].name))
        i++;
    if ((i >= count) | cut)
        return (0);
    return (schema_refuse_field(r, "names '%s' twice", names[i].name));
}

int schema_check_names(schema_reader_t *r)
{
    const schema_t *out = r->out;
    uint32_t count = out->field_count + out->constant_count;
    schema_name_t *names = malloc(count * sizeof(*names));
    int refused;

    if (!names)
        return (schema_refuse(r, "ran out of memory at '%s'"));
    for (uint32_t i = 0; i < count; i++)
        names[i] = (schema_name_t){ out->fields ? out->fields[i].name
            : out->constants[i].name, i };
    refused = check_order(r, names, count);
    free(names);
    return (refused);
}

int schema_close_struct(schema_reader_t *r)
{
    schema_t *out = r->out;
    uint64_t size;

    if (!out->field_count)
        return (schema_refuse(r, "has no field"));
    size = ((uint64_t)out->size + out->align - 1) & ~((uint64_t)out->align - 1);
    if (size > UINT32_MAX - 8)
        return (schema_refuse(r, "is more bytes than can be counted, with "
            "the padding at its end: a struct holds at most 4294967287 bytes"));
    out->size = (uint32_t)size;
    return (schema_check_names(r));
}
