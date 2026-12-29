/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>

#include "storage.h"
#include "storage_image.h"
#include "storage_read.h"

static const image_read_fn_t READERS[IMAGE_SECTIONS] = {
    storage_restore_manifest, storage_restore_world, storage_restore_index,
    storage_restore_tables, storage_restore_rows, storage_restore_cells,
    storage_restore_refs, storage_restore_space, storage_restore_modules,
    storage_restore_systems, storage_restore_messages
};

static void read_section(storage_t *r, image_in_t *in, uint32_t k)
{
    uint64_t end = in->end;
    uint64_t body;

    in->section = k + 1u;
    if (!image_head(in, &body))
        return;
    in->end = in->pos + body;
    READERS[k](r, in);
    (void)image_check(in, in->pos == in->end, "a section holds bytes past "
        "its content");
    in->pos = in->end;
    in->end = end;
    if (!in->why)
        image_pad(in, (8u - body % 8u) % 8u);
}

static void check_shape(const storage_t *r, image_in_t *in)
{
    bool cut = BRIDGE_CUT(image_shape);
    uint64_t shape;
    bool same;

    memcpy(&shape, in->at + 32, 8);
    same = shape == storage_image_shape(r);
    (void)image_check(in, same | cut, "its budget, its knobs or its phases "
        "differ from this world");
}

static bool read_all(storage_t *r, image_in_t *in, bool write)
{
    in->pos = IMAGE_HEAD;
    in->write = write;
    read_section(r, in, 0);
    if (!in->why)
        check_shape(r, in);
    for (uint32_t k = 1; k < IMAGE_SECTIONS && !in->why; k++)
        read_section(r, in, k);
    in->section = 0;
    (void)image_check(in, in->pos == in->end, "bytes follow its last "
        "section");
    return (!in->why);
}

static void write_all(storage_t *r, image_in_t *in, const uint8_t *was,
    uint64_t len)
{
    image_in_t back = { .at = was, .end = len };
    uint32_t peaks[5] = {};

    storage_keep_peaks(r, peaks, false);
    if (read_all(r, in, true)) {
        storage_rebuild(r);
        (void)storage_check_world(r, in);
    }
    storage_seek_left(r);
    if (!in->why)
        return;
    (void)read_all(r, &back, true);
    storage_rebuild(r);
    storage_keep_peaks(r, peaks, true);
}

int storage_apply_image(storage_t *r, const void *at, uint64_t len,
    char *why)
{
    image_in_t in = { .at = at, .end = len };
    uint64_t own = storage_take_image(r, nullptr, 0);
    uint8_t *was = nullptr;

    if (!storage_check_head(&in, IMAGE_FULL) && read_all(r, &in, false))
        was = malloc((size_t)own);
    if (!in.why && !was)
        (void)image_refuse(&in, "there is no memory for a copy of the "
            "world");
    if (!in.why) {
        (void)storage_take_image(r, was, own);
        write_all(r, &in, was, own);
    }
    free(was);
    if (in.why)
        (void)snprintf(why, 256, "%s", in.why);
    return (in.why != nullptr);
}
