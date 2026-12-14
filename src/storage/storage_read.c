/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "storage_image.h"
#include "storage_read.h"

bool image_check(image_in_t *in, bool ok, const char *why)
{
    if (!ok)
        (void)image_refuse(in, why);
    return (ok);
}

void image_pad(image_in_t *in, uint64_t n)
{
    const uint8_t *at = image_take(in, n);

    for (uint64_t i = 0; at && i < n; i++)
        if (!image_check(in, !at[i], "a pad byte is not 0"))
            return;
}

void image_bits(image_in_t *in, uint64_t *to, uint32_t n)
{
    uint32_t words = (n + 63u) / 64u;
    uint64_t word;
    uint64_t past;

    for (uint32_t i = 0; i < words; i++) {
        word = image_u64(in);
        past = i + 1u == words && n % 64u ? ~0ull << (n % 64u) : 0;
        if (!image_check(in, !(word & past) && (to || !word), "a bit is set "
            "past its count"))
            return;
        if (in->write && to)
            to[i] = word;
    }
}

bool image_text(image_in_t *in, const char *want)
{
    uint32_t len = image_u32(in);
    const uint8_t *at = image_take(in, len);
    size_t had = strlen(want);

    image_pad(in, (4u - len % 4u) % 4u);
    return (at && len == had && !memcmp(at, want, had));
}

bool image_head(image_in_t *in, uint64_t *body)
{
    uint32_t number = image_u32(in);

    image_pad(in, 4);
    *body = image_u64(in);
    if (!image_check(in, number == in->section, "a section is out of "
        "its order"))
        return (false);
    return (image_check(in, *body <= in->end - in->pos, "a section "
        "reaches past the end of the image"));
}
