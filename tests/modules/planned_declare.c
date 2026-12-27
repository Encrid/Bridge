/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "planned.h"

static uint32_t take_part(uint32_t *v, uint32_t most)
{
    const uint32_t part = *v % most;

    *v /= most;
    return (part);
}

/*
** The sum of a plan: a kind, 8 to keep at a destroy, 16 to skip a clone, 32
** times the place of on_unload after the policy, and 128 times the layout
** of PLAYED.
*/
static bridge_declaration_t split(uint32_t v, uint32_t *layout)
{
    bridge_declaration_t d = { .struct_size = sizeof(d) };

    d.kind = (enum bridge_kind)take_part(&v, 8);
    d.on_destroy = take_part(&v, 2) ? BRIDGE_ON_DESTROY_KEEP
        : BRIDGE_ON_DESTROY_REMOVE;
    d.on_clone = take_part(&v, 2) ? BRIDGE_ON_CLONE_SKIP
        : BRIDGE_ON_CLONE_COPY;
    d.on_unload = (enum bridge_on_unload)(planned.policy
        + take_part(&v, 4));
    *layout = v % PLAYED_LAYOUTS;
    return (d);
}

/*
** Declares the next type, and keeps what a system sees of it. A field of
** bridge_ref_keep_t is no reference of the holder: the write of it is free. The
** name of another type has a colon, or a first letter from A to Z.
*/
static void declare(const test_api_t *api, uint32_t k,
    const bridge_declaration_t *d)
{
    static const char REF[] = "bridge_ref_c";
    const char *desc = (const char *)api->private_base + d->desc;
    bool refs = false;
    bool nested = d->desc_len && memchr(desc, ':', d->desc_len);

    for (uint32_t i = 0; i + 1 < d->desc_len; i++) {
        refs |= i + sizeof(REF) <= d->desc_len && !memcmp(desc + i, REF,
            sizeof(REF) - 1);
        nested |= desc[i] == ' ' && desc[i + 1] >= 'A' && desc[i + 1] <= 'Z';
    }
    planned.sizes[k] = d->size;
    planned.aligns[k] = d->align;
    planned.kinds[k] = d->storage;
    planned.refs[k] = refs;
    planned.nested[k] = nested;
    planned.sparse[k] = d->storage == BRIDGE_SPARSE_SET;
    planned.plain[k] = !d->size && d->storage <= BRIDGE_SPARSE_SET;
    planned.types[k] = api->declare(api, test_put(api, d, sizeof(*d)));
    planned.type_count++;
}

/* t <sum> <storage> <size> <align> <name> <descriptor> */
void planned_declare(const test_api_t *api, planned_line_t *l)
{
    const uint32_t k = planned.type_count % PLANNED_MOST;
    bridge_declaration_t d = split(planned_read_number(l),
        &planned.layouts[k]);
    const char *name;

    d.storage = (enum bridge_storage)planned_read_number(l);
    d.size = planned_read_number(l);
    d.align = planned_read_number(l);
    d.name_len = planned_read_word(l, &name);
    d.name = test_put(api, name, d.name_len);
    d.desc_len = (uint32_t)(l->end - l->at);
    d.desc = d.desc_len ? test_put(api, l->at, d.desc_len) : 0;
    declare(api, k, &d);
}

/* A type whose numbers go over as they are: tests/rules/rules_plan.h. */
void planned_declare_raw(const test_api_t *api, planned_line_t *l)
{
    const uint32_t k = planned.type_count % PLANNED_MOST;
    bridge_declaration_t d = { .struct_size = sizeof(d) };
    uint32_t zero;
    char kept[256];
    const char *name;

    d.kind = (enum bridge_kind)planned_read_number(l);
    d.on_unload = (enum bridge_on_unload)planned_read_number(l);
    d.storage = (enum bridge_storage)planned_read_number(l);
    d.on_destroy = (enum bridge_on_destroy)planned_read_number(l);
    d.on_clone = (enum bridge_on_clone)planned_read_number(l);
    d.size = planned_read_number(l);
    d.align = planned_read_number(l);
    zero = planned_read_number(l);
    d.name_len = planned_read_word(l, &name) % 256u;
    memcpy(kept, name, d.name_len);
    if (d.name_len == 1 && kept[0] == '-')
        d.name_len = 0;
    if (zero && zero <= d.name_len)
        kept[zero - 1] = '\0';
    d.name = test_put(api, kept, d.name_len ? d.name_len : 1);
    d.desc_len = l->end > l->at ? (uint32_t)(l->end - l->at) : 0;
    d.desc = d.desc_len ? test_put(api, l->at, d.desc_len) : 0;
    declare(api, k, &d);
}
