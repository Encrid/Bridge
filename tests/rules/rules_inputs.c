/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#define INPUTS_OWN
#include "rules_inputs.h"

constexpr uint32_t MOST = 4096;

static uint64_t digests[MOST];
static uint32_t count;
static uint64_t now;

void inputs_start(void)
{
    now = 0xcbf29ce484222325ull;
}

void inputs_note(const void *at, uint64_t len)
{
    const uint8_t *bytes = at;

    for (uint64_t i = 0; bytes && i < len; i++)
        now = (now ^ bytes[i]) * 0x100000001b3ull;
}

void inputs_note_text(const char *text)
{
    if (text)
        inputs_note(text, strlen(text) + 1);
}

void inputs_end(void)
{
    if (count < MOST)
        digests[count++] = now;
}

/* Prints the digests of the first seeds, and forgets them. */
void inputs_print(void)
{
    printf("inputs:");
    for (uint32_t i = 0; i < count; i++)
        printf(" %016llx", (unsigned long long)digests[i]);
    printf("\n");
    count = 0;
}
