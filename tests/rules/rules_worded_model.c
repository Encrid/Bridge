/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "rules_worded.h"

/* The text of a wrong word of each role: $w is the word, and $f the field. */
static const char *const SAYS[W_ROLES] = {
    [W_OPEN] = "begins with '$w' and not with a brace",
    [W_TYPE] = "says '$w', which is neither a type a field can be nor one "
        "its namespace has declared",
    [W_NAME] = "says '$w' where a field's name belongs",
    [W_LENGTH] = "gives '$w' as the length of field '$f', where a number "
        "from 1 belongs",
    [W_BRACKET] = "says '$w' where the length of field '$f' ends",
    [W_ENDS] = "says '$w' where a field ends",
    [W_LIST_ENDS] = "says '$w' where a field ends",
    [W_FORM] = "says '$w' where a list goes on: struct { bridge_items_t "
        "head; T items[N]; }",
    [W_ITEM] = "says '$w' as the type of the items of a list, which is none "
        "of its types",
    [W_ROOM] = "gives '$w' as the room of field '$f', where a number from 1 "
        "belongs",
    [W_WAS] = "goes on after its closing brace, with '$w'",
    [W_WAS_OPEN] = "says '$w' where its old names begin",
    [W_RENAMED] = "renames '$w', which is no field",
    [W_OLD] = "says '$w' where an old name belongs",
    [W_OLDER] = "says '$w' where a rename ends",
    [W_BASE] = "begins with '$w' and not with the integer it is",
    [W_CONSTS] = "says '$w' where its brace belongs",
    [W_CONSTANT] = "says '$w' where a constant's name belongs",
    [W_EQUALS] = "says '$w' where a constant ends",
    [W_VALUE] = "gives a constant the value '$w', which the integer it is "
        "cannot hold",
    [W_NEXT] = "says '$w' where a constant ends",
    [W_AFTER] = "goes on after its closing brace, with '$w'"
};

constexpr uint32_t WRONGS = 29;
constexpr uint32_t WRONG_HELD = 23;
constexpr uint32_t WRONG_LENGTH = 10;
static const char *const WRONG[WRONGS] = { "", "%", "9x", "-q", "Zq", "7",
    "0", "-1", ",", ";", "[", "]", "{", "}", "=", "(", "was", "Flag",
    "int8_t", "int32_t", "int64_t", "uint64_t", "float", "struct",
    "bridge_text_t", "bridge_ref_keep_t", "bridge_ref_clear_t", "head",
    "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa" };

/* A number of 64 digits: a word has 63 at the most. */
static const char LONG[] =
    "0000000000000000000000000000000000000000000000000000000000000007";

bool worded_is_name(const char *word)
{
    const char c = word[0];

    return (((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_')
        && strlen(word) <= WORDED_NAME_MOST);
}

/* A record gives the first 63 bytes of a word, or tells the end. */
void worded_say(worded_t *w, const char *format, const char *word,
    const char *field)
{
    size_t len = (size_t)snprintf(w->want, sizeof(w->want), "module "
        "'pl:worded@0.1.0' did not load: type 'pl:C': its descriptor ");

    for (; *format && len < sizeof(w->want); format++) {
        if (*format == '$') {
            format++;
            len += (size_t)snprintf(w->want + len, sizeof(w->want) - len,
                "%.63s", *format == 'f' ? field : word[0] ? word
                : "the end of it");
        } else {
            w->want[len++] = *format;
        }
    }
    w->want[len < sizeof(w->want) ? len : sizeof(w->want) - 1] = '\0';
}

static bool is_type(const char *word)
{
    uint32_t i = 0;

    while (i < WORDED_TYPES && strcmp(WORDED_TYPE[i].name, word))
        i++;
    return (i < WORDED_TYPES);
}

static bool is_one_of(const char *word, const char *a, const char *b)
{
    return (!strcmp(word, a) || !strcmp(word, b));
}

/* The words that can stand in the place of a word that ends a part. */
static bool goes_on(const worded_t *w, const worded_token_t *k,
    const char *word)
{
    if (k->role == W_ENDS)
        return (is_one_of(word, ";", "["));
    if (k->role == W_LIST_ENDS)
        return (!strcmp(word, ";"));
    if (k->role == W_EQUALS)
        return (!strcmp(word, "=") || (w->kind == BRIDGE_ENUM
            && is_one_of(word, ",", "}")));
    if (k->role == W_NEXT)
        return (is_one_of(word, ",", "}") || (!strcmp(word, "=")
            && !w->c[k->at].stated));
    if (k->role == W_WAS)
        return (is_one_of(word, "was", ""));
    if (k->role == W_AFTER)
        return (!word[0] || (w->kind == BRIDGE_STRUCT && !w->was
            && !strcmp(word, "was")));
    return (!strcmp(word, k->text));
}

/* Whether a word can stand at k, or has another fault there. */
static bool fits(const worded_t *w, const worded_token_t *k,
    const char *word)
{
    if (k->role == W_TYPE || k->role == W_ITEM)
        return ((k->role == W_ITEM && word[0] == 'b') ? false
            : is_type(word) || (k->role == W_TYPE && is_one_of(word, "}",
            "struct")));
    if (k->role == W_NAME || k->role == W_OLD)
        return (worded_is_name(word));
    if (k->role == W_OLDER)
        return (worded_is_name(word) || !strcmp(word, ";"));
    if (k->role == W_CONSTANT)
        return (worded_is_name(word) || !strcmp(word, "}"));
    if (k->role == W_LENGTH || k->role == W_ROOM)
        return (!strcmp(word, "7"));
    if (k->role == W_VALUE)
        return (is_one_of(word, "7", "0") || (!strcmp(word, "-1")
            && w->base % 2 == 0));
    if (k->role == W_RENAMED)
        return (!strcmp(word, "}"));
    if (k->role == W_BASE)
        return (w->kind == BRIDGE_ENUM ? is_one_of(word, "int8_t",
            "int32_t") : !strcmp(word, "uint64_t"));
    return (goes_on(w, k, word));
}

static const char *get_text(const worded_t *w, const worded_token_t *k,
    const char *word)
{
    if (k->role == W_LIST_ENDS && !strcmp(word, "["))
        return ("says '$w' after a list, which is no array");
    if (k->role == W_ITEM && word[0] == 'b')
        return ("says '$w' as the type of the items of a list, which holds "
            "no string, list or reference");
    if (w->kind == BRIDGE_ENUM && k->role == W_EQUALS && k->at
        && w->c[k->at - 1].last)
        return ("counts up to a constant before '$w' that the integer it is "
            "cannot hold");
    if (w->kind == BRIDGE_BITMASK && k->role == W_EQUALS)
        return ("says '$w' where a bit's value belongs: a bitmask states "
            "every one");
    if (w->kind == BRIDGE_BITMASK && k->role == W_BASE && is_one_of(word,
        "int8_t", "int32_t"))
        return ("begins with '$w', and a bitmask is an unsigned integer");
    return (SAYS[k->role]);
}

/* A wrong room can have a wrong end too, and then its field has no name. */
static bool spoil_end(worded_token_t *k, const char *word, rules_rng_t *r)
{
    if (k->role != W_ROOM || !word[0] || rules_below(r, 2))
        return (false);
    snprintf(k[1].text, sizeof(k[1].text), "%s", "(");
    return (true);
}

static const char *draw_wrong(const worded_t *w, rules_rng_t *r)
{
    const bool own = rules_below(r, 2);

    if (own && w->breaks == W_ITEM)
        return (WRONG[WRONG_HELD + rules_below(r, 4)]);
    if (own && w->breaks == W_LIST_ENDS)
        return (WRONG[WRONG_LENGTH]);
    if (own && w->breaks == W_VALUE)
        return (LONG);
    return (WRONG[rules_below(r, WRONGS)]);
}

/*
** Puts a wrong word in a place of the role of the trial, if it has one. In 1 of
** 2 trials it is a type that no list holds, for the items of a list, and the
** start of a length, for its end. For the value of a constant it is a number that
** is too long.
*/
bool worded_spoil(worded_t *w, rules_rng_t *r)
{
    const char *word = draw_wrong(w, r);
    worded_token_t *k = nullptr;
    uint32_t count = 0;
    char format[200];

    for (uint32_t i = 0; i < w->n; i++)
        count += w->k[i].role == w->breaks;
    for (uint32_t i = 0, at = count ? w->turn % count : 0; !k && i < w->n; i++)
        if (w->k[i].role == w->breaks && !at--)
            k = &w->k[i];
    if (!k || fits(w, k, word))
        return (false);
    snprintf(format, sizeof(format), "%s%s", get_text(w, k, word),
        (k->role == W_LENGTH || k->role == W_ROOM) && worded_is_name(word)
        ? ": a constexpr name is no macro" : "");
    worded_say(w, format, word, (k->role == W_ROOM && !word[0])
        || spoil_end(k, word, r) ? "?" : w->f[k->at].name);
    snprintf(k->text, sizeof(k->text), "%s", word);
    if (!word[0])
        w->n = (uint32_t)(k - w->k) + 1;
    return (true);
}
