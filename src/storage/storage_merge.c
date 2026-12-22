/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "storage_delta.h"

static void merge_body(delta_merge_t *m, uint32_t k)
{
    if (k == 2)
        storage_merge_index(m);
    if (k == 4)
        storage_merge_rows(m);
    if (k == 5)
        storage_merge_cells(m);
    if (k == 6)
        storage_merge_refs(m);
    if (k == 7)
        storage_merge_space(m);
    if (k == 8)
        storage_merge_modules(m);
    if (k < 2 || k == 3 || k > 8)
        delta_copy(m->d, m->o, m->d->end - m->d->pos);
}

static void merge_counted(delta_merge_t *m, uint32_t k)
{
    image_in_t d = *m->d;
    image_in_t b = *m->b;
    image_out_t count = {};
    delta_merge_t look = *m;

    look.d = &d;
    look.b = &b;
    look.o = &count;
    merge_body(&look, k);
    if (d.why || b.why) {
        (void)image_refuse(m->d, d.why ? d.why : b.why);
        return;
    }
    image_put_u32(m->o, k + 1u);
    image_put_u32(m->o, 0);
    image_put_u64(m->o, count.len);
    merge_body(m, k);
    image_put_zero(m->o, (8u - count.len % 8u) % 8u);
}

static bool open_section(image_in_t *in, uint32_t k, uint64_t *end)
{
    uint64_t body = 0;

    *end = in->end;
    in->section = k + 1u;
    if (!image_head(in, &body))
        return (false);
    in->end = in->pos + body;
    return (true);
}

static void close_section(image_in_t *in, uint64_t end)
{
    in->pos = in->end;
    in->end = end;
    if (!in->why)
        image_pad(in, (8u - in->pos % 8u) % 8u);
}

void storage_merge_sections(delta_merge_t *m)
{
    uint64_t ends[2] = {};

    for (uint32_t k = 0; k < IMAGE_SECTIONS && !m->d->why; k++) {
        if (!open_section(m->d, k, &ends[0]))
            break;
        (void)open_section(m->b, k, &ends[1]);
        merge_counted(m, k);
        (void)image_check(m->d, m->d->pos == m->d->end, "a section holds "
            "bytes past its content");
        close_section(m->d, ends[0]);
        close_section(m->b, ends[1]);
    }
    m->d->section = 0;
    (void)image_check(m->d, m->d->pos == m->d->end, "bytes follow its last "
        "section");
}
