/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "rules.h"

rules_bytes_t rules_take(bridge_world_t *w, int64_t since)
{
    rules_bytes_t b = {};
    bridge_buffer_t out = {};

    b.len = since < 0 ? bridge_take_image(w, out) : bridge_take_delta(w,
        (uint32_t)since, out);
    b.at = b.len > 0 ? malloc((size_t)b.len) : nullptr;
    out = (bridge_buffer_t){ b.at, (uint64_t)b.len };
    if (b.at && (since < 0 ? bridge_take_image(w, out) : bridge_take_delta(w,
        (uint32_t)since, out)) != b.len)
        b.len = -1;
    return (b);
}

/* A world takes the image that it just gave. */
bool rules_takes_own(bridge_world_t *w)
{
    const rules_bytes_t all = rules_take(w, -1);
    const bool ok = all.at && !bridge_apply_image(w, all.at,
        (uint64_t)all.len);

    free(all.at);
    return (ok);
}

uint64_t rules_section(rules_bytes_t b, uint32_t id, uint64_t *at)
{
    uint64_t pos = b.len >= 16 && b.at && b.at[12] == 2 ? 56 : 40;
    uint32_t got;
    uint64_t len;

    *at = 0;
    while (b.at && b.len > 0 && pos + 16 <= (uint64_t)b.len) {
        memcpy(&got, b.at + pos, 4);
        memcpy(&len, b.at + pos + 8, 8);
        if (len > (uint64_t)b.len - pos - 16)
            return (0);
        if (got == id + 1u) {
            *at = pos;
            return (len);
        }
        pos += 16 + len + (8u - len % 8u) % 8u;
    }
    return (0);
}

rules_read_t rules_open_section(rules_bytes_t b, uint32_t id)
{
    uint64_t at;
    const uint64_t len = rules_section(b, id, &at);

    return ((rules_read_t){ .at = b.at + at + 16, .left = len });
}

/* Zeros fill the last 8 bytes, but the length leaves them out at the end. */
void *rules_read(rules_read_t *r, uint64_t n)
{
    uint8_t *at = r->at;
    uint64_t len = (n + 7u) & ~7ull;

    r->past |= n > r->left;
    if (r->past)
        return (nullptr);
    len = len < r->left ? len : r->left;
    r->at += len;
    r->left -= len;
    return (at);
}

bool rules_read_words(rules_read_t *r, uint32_t v[2])
{
    const uint8_t *at = rules_read(r, 8);

    memset(v, 0xff, 8);
    if (at)
        memcpy(v, at, 8);
    return (at != nullptr);
}

bool rules_same_section(rules_bytes_t a, rules_bytes_t b, uint32_t id)
{
    uint64_t at[2];
    const uint64_t len = rules_section(a, id, &at[0]);

    return (len == rules_section(b, id, &at[1]) && at[0] && at[1]
        && !memcmp(a.at + at[0], b.at + at[1], (size_t)len + 16u));
}

/* Gives the section of the byte at, and its place in the section. */
uint32_t rules_find_section(rules_bytes_t b, uint64_t *at)
{
    uint64_t pos;
    uint64_t len;
    uint32_t id = 0;

    while (id < 11) {
        len = rules_section(b, id, &pos);
        if (*at >= pos && *at < pos + 16 + len + 8) {
            *at -= pos;
            return (id + 1);
        }
        id++;
    }
    return (0);
}

bool rules_same(rules_bytes_t a, rules_bytes_t b, rules_try_t *t,
    const char *what)
{
    int64_t i = 0;
    uint64_t in;
    uint32_t id;

    if (a.len > 0 && a.len == b.len && !memcmp(a.at, b.at, (size_t)a.len))
        return (true);
    while (i < a.len && i < b.len && a.at[i] == b.at[i])
        i++;
    in = (uint64_t)i;
    id = rules_find_section(a, &in);
    snprintf(t->why, sizeof(t->why), "%s: the images differ at byte %lld, "
        "of %lld and %lld bytes, in section %u at %llu", what, (long long)i,
        (long long)a.len, (long long)b.len, id, (unsigned long long)in);
    return (false);
}

/*
** Tells whether the world still has the image. The room has the length of the
** image, so 1 call takes the image of the world: rules_take needs 2.
*/
bool rules_has(bridge_world_t *w, rules_bytes_t image, uint8_t *room,
    rules_try_t *t, const char *what)
{
    const rules_bytes_t now = { room, bridge_take_image(w,
        (bridge_buffer_t){ room, (uint64_t)image.len }) };

    return (rules_same(image, now, t, what));
}

uint32_t rules_count_sections(rules_bytes_t b)
{
    uint32_t found = 0;
    uint64_t at;

    for (uint32_t id = 0; id < RULES_SECTIONS; id++) {
        (void)rules_section(b, id, &at);
        found += at != 0;
    }
    return (found);
}

uint64_t rules_hash(rules_bytes_t b)
{
    uint64_t hash = 14'695'981'039'346'656'037ull;

    for (int64_t i = 0; b.at && i < b.len; i++)
        hash = (hash ^ b.at[i]) * 1'099'511'628'211ull;
    return (hash);
}
