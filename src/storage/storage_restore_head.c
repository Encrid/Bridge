/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "storage.h"
#include "storage_image.h"
#include "storage_read.h"

int storage_check_head(image_in_t *in)
{
    uint64_t len = in->end;
    uint64_t magic;
    uint32_t v[4];

    if (!image_check(in, len >= IMAGE_HEAD, "it is shorter than its header"))
        return (1);
    magic = image_u64(in);
    for (uint32_t i = 0; i < 4; i++)
        v[i] = image_u32(in);
    if (!image_check(in, magic == IMAGE_MAGIC, "it is not an image of "
        "Bridge") || !image_check(in, v[0] == IMAGE_VERSION, "it has "
        "another version") || !image_check(in, v[1] == IMAGE_FULL, "it is "
        "not a full image") || !image_check(in, v[3] == IMAGE_SECTIONS, "it "
        "holds another count of sections") || !image_check(in, image_u64(in)
        == len, "its length differs from the length it states"))
        return (1);
    in->pos = IMAGE_HEAD;
    return (0);
}
