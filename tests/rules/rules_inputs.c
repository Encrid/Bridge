/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#define INPUTS_OWN
#include "rules_inputs.h"

/* 1 digest for each seed that test --seeds can give. */
constexpr uint32_t MOST = 1u << 17;

static uint64_t digests[MOST];
static uint32_t count;
static uint64_t now;
static uint64_t first;
static uint32_t seen;
static bool differ;

/* Starts a part: its own inputs must differ. */
void inputs_open(void)
{
    seen = 0;
    differ = false;
    inputs_open_peers();
}

void inputs_start(void)
{
    now = 0xcbf29ce484222325ull;
}

/*
** The digest of now, and the way back to it: for worlds whose count depends on
** the time that they take. So each run of a seed has the same inputs.
*/
uint64_t inputs_mark(void)
{
    return (now);
}

void inputs_return(uint64_t mark)
{
    now = mark;
}

/* Takes 8 bytes at a time, as the images are most of the bytes. */
void inputs_note(const void *at, uint64_t len)
{
    const uint8_t *bytes = at;
    uint64_t word;

    for (; bytes && len >= 8; bytes += 8, len -= 8) {
        memcpy(&word, bytes, 8);
        now = (now ^ word) * 0x100000001b3ull;
        now ^= now >> 32;
    }
    for (uint64_t i = 0; bytes && i < len; i++)
        now = (now ^ bytes[i]) * 0x100000001b3ull;
}

void inputs_note_text(const char *text)
{
    if (text)
        inputs_note(text, strlen(text) + 1);
}

/* The digest of the inputs up to now: a law draws from it, and notes nothing. */
uint64_t inputs_get_digest(void)
{
    return (now ^ now >> 29);
}

/* Folds the inputs of 1 seed into the digest number slot. */
void inputs_end(uint32_t slot)
{
    differ = differ || (seen && now != first);
    first = seen ? first : now;
    seen++;
    if (slot >= MOST)
        return;
    digests[slot] = (digests[slot] ^ now) * 0x100000001b3ull;
    count = slot >= count ? slot + 1 : count;
}

/* A part of 1 seed has nothing to compare. */
bool inputs_differ(void)
{
    return (differ || seen < 2);
}

/* Prints the digests, and forgets them. */
void inputs_print(void)
{
    printf("inputs:");
    for (uint32_t i = 0; i < count; i++)
        printf(" %016llx", (unsigned long long)digests[i]);
    printf("\n");
    memset(digests, 0, count * sizeof(*digests));
    count = 0;
}
