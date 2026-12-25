/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef BRIDGE_SRC_SCHEMA_READER_H
    #define BRIDGE_SRC_SCHEMA_READER_H

    #include "schema.h"

typedef struct {
    const char *name;
    enum schema_kind kind;
    uint32_t size;
} schema_given_t;

constexpr uint32_t SCHEMA_GIVEN_COUNT = 15;
extern const schema_given_t SCHEMA_GIVEN[SCHEMA_GIVEN_COUNT];

typedef struct {
    const char *at;
    char word[64];
    bool cut;
    const schema_source_t *source;
    schema_t *out;
    int64_t value;
    bool below;
} schema_reader_t;

typedef struct {
    schema_field_t field;
    uint32_t size;
    uint32_t align;
} schema_laid_t;

void schema_read_next(schema_reader_t *r);

int schema_refuse(schema_reader_t *r, const char *what);

int schema_refuse_field(schema_reader_t *r, const char *what,
    const char *field);

uint64_t schema_get_place(const schema_t *out, uint32_t align);

int schema_read_length(schema_reader_t *r, schema_laid_t *laid);

bool schema_get_count(const schema_reader_t *r, uint64_t *value, bool *over);

int schema_refuse_count(schema_reader_t *r, const char *field,
    const char *what);

void schema_peek_name(const schema_reader_t *r, const char *form, char *name,
    size_t size);

int schema_check_type(schema_reader_t *r, const schema_laid_t *laid,
    const char *form);

bool schema_is(const schema_reader_t *r, const char *word);

bool schema_is_name(const schema_reader_t *r);

bool schema_get_integer(const schema_reader_t *r, int64_t *value, bool *below);

int schema_find_given(const schema_reader_t *r);

char *schema_copy_text(const char *text);

void *schema_take_room(const schema_reader_t *r, char mark, size_t size);

bool schema_fits(enum schema_kind base, int64_t value, bool below);

int schema_set_value(schema_reader_t *r, bool bits);

int schema_set_type(schema_reader_t *r, schema_laid_t *laid);

int schema_set_list(schema_reader_t *r, schema_laid_t *laid);

int schema_check_names(schema_reader_t *r);

int schema_close_struct(schema_reader_t *r);

int schema_parse_struct(schema_reader_t *r);

int schema_parse_constants(schema_reader_t *r, bool bits);

int schema_parse_was(schema_reader_t *r);

#endif
