/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "cases.h"

static uint8_t *find_head(uint8_t *at, uint32_t k)
{
    uint8_t *head = at + 40;
    uint64_t len;

    for (uint32_t i = 1; i < k; i++) {
        memcpy(&len, head + 8, 8);
        head += 16u + ((len + 7u) & ~7ull);
    }
    return (head);
}

static void cut_body(uint8_t *at, int64_t *len, uint8_t *head, uint64_t body)
{
    uint64_t was;
    uint8_t *end;

    memcpy(&was, head + 8, 8);
    end = head + 16u + ((was + 7u) & ~7ull);
    memmove(head + 16u + body, end, (size_t)(at + *len - end));
    *len -= (int64_t)(end - (head + 16u + body));
    memcpy(head + 8, &body, 8);
    memcpy(at + 24, len, 8);
}

void test_empty_queue(uint8_t *at, int64_t *len)
{
    uint8_t *head = find_head(at, 9);
    uint32_t ids;
    uint64_t body;

    memcpy(&ids, head + 16u + 24u, 4);
    body = 24u + 8u + 8ull * ids;
    memset(head + 16u + body, 0, 8);
    cut_body(at, len, head, body + 8u);
}

void test_empty_messages(uint8_t *at, int64_t *len)
{
    uint8_t *head = find_head(at, 11);

    memset(head + 16u, 0, 4);
    cut_body(at, len, head, 8);
}
