/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "planned.h"
#include "reach.h"

/* j <lines>: 5 numbers for each line, kept after those of the j before. */
void planned_add_lines([[maybe_unused]] const test_api_t *api,
    planned_line_t *l)
{
    planned.line_count += planned_read_list(l, planned.lines_raw[
        planned.line_count], 5 * (PLANNED_LINES - planned.line_count)) / 5;
}

/*
** Puts line i in the ring, with a place that counts from the scratch arena. A
** line of the level 256 is none: it sets the head of the ring to its place.
*/
static void put_line(const test_api_t *api, uint32_t i)
{
    const uint32_t *w = planned.lines_raw[i];
    bridge_header_t *h = test_get_header(api);
    bridge_log_record_t *r;

    if (w[2] == 256) {
        h->ring_head = w[3];
        return;
    }
    r = (bridge_log_record_t *)(api->private_base + h->ring) + h->ring_head++
        % h->ring_len;
    *r = (bridge_log_record_t){ .barriers = i + 1000, .place = i + 2000,
        .system = w[1], .observer = (uint8_t)w[0], .level = (uint8_t)w[2],
        .text = h->scratch + w[3], .len = w[4], .arg = { i + 3000, w[3] } };
}

/*
** Each run writes every second line as it is, after a scratch arena in which
** byte i is '!' plus i modulo 89.
*/
void planned_put_lines(const test_api_t *api)
{
    const bridge_header_t *h = test_get_header(api);

    if (!planned.line_count)
        return;
    for (uint32_t i = 0; i < h->scratch_len; i++)
        api->private_base[h->scratch + i] = (uint8_t)('!' + i % 89);
    for (uint32_t i = planned.line_run++ % 2; i < planned.line_count; i += 2)
        put_line(api, i);
}
