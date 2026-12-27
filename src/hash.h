/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef BRIDGE_SRC_HASH_H
    #define BRIDGE_SRC_HASH_H

    #include <stddef.h>
    #include <stdint.h>
    #include <string.h>

static inline uint64_t hash_fnv1a(const void *bytes, size_t len)
{
    const uint8_t *at = bytes;
    uint64_t h = 14'695'981'039'346'656'037ull;
    size_t i = 0;

    while (i < len) {
        h = (h ^ at[i]) * 1'099'511'628'211ull;
        i++;
    }
    return (h);
}

static inline uint64_t hash_words(const void *bytes, size_t len)
{
    const uint8_t *at = bytes;
    uint64_t h = 14'695'981'039'346'656'037ull;
    uint64_t word;
    size_t n;

    for (size_t i = 0; i < len; i += n) {
        n = len - i < sizeof(word) ? len - i : sizeof(word);
        word = 0;
        memcpy(&word, at + i, n);
        h = (h ^ word) * 11'400'714'819'323'198'485ull;
        h ^= h >> 32;
    }
    return (h);
}

#endif
