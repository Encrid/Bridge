/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef BRIDGE_SRC_STORAGE_READ_H
    #define BRIDGE_SRC_STORAGE_READ_H

    #include <string.h>

    #include "storage_inside.h"

typedef struct {
    uint32_t found;
    uint32_t asked;
    const uint8_t *ids;
} found_t;

typedef struct {
    const uint8_t *at;
    uint64_t pos;
    uint64_t end;
    const char *why;
    uint32_t section;
    uint32_t high;
    uint32_t last;
    bool write;
    char line[192];
} image_in_t;

typedef void (*image_read_fn_t)(storage_t *r, image_in_t *in);

static inline bool image_refuse(image_in_t *in, const char *why)
{
    if (!in->why)
        in->why = why;
    in->pos = in->end;
    return (false);
}

static inline const uint8_t *image_take(image_in_t *in, uint64_t n)
{
    const uint8_t *at = in->at + in->pos;

    if (n > in->end - in->pos) {
        (void)image_refuse(in, "it ends inside the section");
        return (nullptr);
    }
    in->pos += n;
    return (at);
}

static inline uint32_t image_u32(image_in_t *in)
{
    const uint8_t *at = image_take(in, 4);
    uint32_t v = 0;

    if (at)
        memcpy(&v, at, 4);
    return (v);
}

static inline uint64_t image_u64(image_in_t *in)
{
    const uint8_t *at = image_take(in, 8);
    uint64_t v = 0;

    if (at)
        memcpy(&v, at, 8);
    return (v);
}

static inline void image_get(image_in_t *in, void *to, uint64_t n)
{
    const uint8_t *at = image_take(in, n);

    if (at && in->write && n)
        memcpy(to, at, (size_t)n);
}

bool image_check(image_in_t *in, bool ok, const char *why);

bool image_check_room(image_in_t *in, bool ok, const char *why);

void image_pad(image_in_t *in, uint64_t n);

void image_bits(image_in_t *in, uint64_t *to, uint32_t n);

bool image_text(image_in_t *in, const char *want);

bool image_head(image_in_t *in, uint64_t *body);

int storage_check_head(image_in_t *in, uint32_t kind);

void storage_restore_manifest(storage_t *r, image_in_t *in);

void storage_read_modules(const bridge_world_t *w, image_in_t *in);

void storage_restore_order(storage_t *r, image_in_t *in);

void storage_restore_found(storage_t *r, image_in_t *in);

declared_type_t *storage_find_declared(const bridge_world_t *w, uint32_t id);

bool storage_is_kind(const declared_type_t *c, image_in_t *in);

void storage_say_moved(const bridge_world_t *w, image_in_t *in);

void storage_restore_world(storage_t *r, image_in_t *in);

void storage_restore_index(storage_t *r, image_in_t *in);

void storage_restore_tables(storage_t *r, image_in_t *in);

void storage_restore_set(storage_t *r, image_in_t *in, uint32_t t,
    const table_t *tab);

void storage_restore_rows(storage_t *r, image_in_t *in);

void storage_restore_cells(storage_t *r, image_in_t *in);

void storage_restore_one(storage_t *r, image_in_t *in, storage_type_t *type);

void storage_restore_lists(storage_t *r, image_in_t *in,
    const storage_type_t *type);

void storage_restore_refs(storage_t *r, image_in_t *in);

void storage_restore_space(storage_t *r, image_in_t *in);

void storage_restore_share(bridge_world_t *w, image_in_t *in, module_t *m);

void storage_restore_modules(storage_t *r, image_in_t *in);

void storage_restore_queue(const storage_t *r, module_t *m, image_in_t *in);

uint32_t storage_restore_change(const storage_t *r, module_t *m,
    image_in_t *in, uint32_t at);

bool storage_check_payload(const storage_t *r, const change_t *ch,
    const uint8_t *value, uint32_t high);

void storage_restore_who(const storage_t *r, image_in_t *in,
    const table_t *tab, uint32_t rows);

bool storage_check_sets(const storage_t *r, image_in_t *in);

bool storage_check_husks(const storage_t *r, image_in_t *in);

bool storage_check_names(const storage_t *r, uint32_t holder,
    uint64_t entries);

bool storage_check_refs(const storage_t *r, image_in_t *in);

bool storage_check_lists(storage_t *r, image_in_t *in);

bool storage_check_queues(storage_t *r, image_in_t *in);

void storage_keep_peaks(storage_t *r, uint32_t *peaks, bool put);

void storage_restore_ids(storage_t *r, image_in_t *in, module_t *m,
    const uint64_t *v);

void storage_restore_systems(storage_t *r, image_in_t *in);

void storage_restore_messages(storage_t *r, image_in_t *in);

void storage_rebuild(storage_t *r);

void storage_rebuild_index(storage_t *r);

void storage_rebuild_terms(storage_t *r);

void storage_rebuild_directory(storage_t *r);

bool storage_check_world(storage_t *r, image_in_t *in);

bool storage_check_index(const storage_t *r, image_in_t *in);

bool storage_check_tables(const storage_t *r, image_in_t *in);

uint64_t storage_check_columns(const storage_t *r, range_t *list);

constexpr uint64_t SPACE_OVERLAPS = UINT64_MAX;

uint64_t storage_check_apart(range_t *list, uint32_t count, uint32_t used);

#endif
