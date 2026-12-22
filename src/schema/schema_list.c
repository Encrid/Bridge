/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "schema_reader.h"

constexpr uint32_t HEAD = sizeof(bridge_items_t);
constexpr uint32_t ROOM_MOST = 1u << 24;

static bool is_next(schema_reader_t *r, const char *word)
{
    schema_read_next(r);
    return (schema_is(r, word));
}

static int refuse_form(schema_reader_t *r)
{
    return (schema_refuse(r, "says '%s' where a list goes on: struct { "
        "bridge_items_t head; T items[N]; }"));
}

static int read_items(schema_reader_t *r, schema_laid_t *item)
{
    enum schema_kind kind;

    if (!is_next(r, "{") || !is_next(r, "bridge_items_t")
        || !is_next(r, "head") || !is_next(r, ";"))
        return (refuse_form(r));
    schema_read_next(r);
    if (schema_is(r, "struct") || schema_set_type(r, item))
        return (schema_refuse(r, "says '%s' as the type of the items of a "
            "list, which is none of its types"));
    if (schema_check_type(r, item, "items [ * ] ; }"))
        return (1);
    kind = item->field.kind;
    if (kind == SCHEMA_TEXT || kind >= SCHEMA_REF_KEEP)
        return (schema_refuse(r, "says '%s' as the type of the items of a "
            "list, which holds no string, list or reference"));
    if (!is_next(r, "items") || !is_next(r, "["))
        return (refuse_form(r));
    return (0);
}

static int read_room(schema_reader_t *r, uint32_t *room)
{
    char field[64];
    uint64_t count;
    bool over;

    schema_read_next(r);
    schema_peek_name(r, "] ; }", field, sizeof(field));
    if (!schema_get_count(r, &count, &over) || (!over && count < 1))
        return (schema_refuse_count(r, field, "room"));
    if (over || count > ROOM_MOST)
        return (schema_refuse_field(r, "gives '%%s' as the room of field "
            "'%s', and a list holds at most 16777216 items", field));
    *room = (uint32_t)count;
    if (!is_next(r, "]") || !is_next(r, ";") || !is_next(r, "}"))
        return (refuse_form(r));
    return (0);
}

int schema_set_list(schema_reader_t *r, schema_laid_t *laid)
{
    schema_laid_t item = { .field = { .count = 1 } };
    char field[64];
    uint64_t size;

    if (read_items(r, &item) || read_room(r, &laid->field.room))
        return (1);
    laid->field.kind = SCHEMA_LIST;
    laid->field.item = item.field.kind;
    laid->field.type = item.field.type;
    laid->field.item_size = item.size;
    laid->align = item.align > 4 ? item.align : 4;
    size = HEAD + (uint64_t)laid->field.room * item.size;
    if (size > UINT32_MAX / 2) {
        schema_peek_name(r, "", field, sizeof(field));
        return (schema_refuse_field(r, "is more bytes than can be counted, at "
            "field '%s': a list holds at most 2147483647 bytes", field));
    }
    laid->size = (uint32_t)((size + laid->align - 1) & ~(laid->align - 1ull));
    return (0);
}
