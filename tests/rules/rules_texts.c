/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdatomic.h>
#include <stdio.h>
#include <string.h>

#include "rules_texts.h"

constexpr uint32_t DOCS = 4;
constexpr uint32_t DOC_ROOM = 1u << 18;
constexpr uint32_t LINES = 4096;
constexpr size_t REASON = 255;
constexpr uint32_t STRANGE = 400;

static const char *const NAMES[DOCS] = { "bridge.h.md", "bridge_abi.h.md",
    "bridge_schema.h.md", "bridge_backend.h.md" };
static char docs[DOCS][DOC_ROOM];
static const char *lines[LINES];
static uint32_t line_count;
static bool told[2][LINES];
static bool is_new;
static bool is_cut;
static char strange[STRANGE][512];
static uint32_t strange_count;
static thread_local bool calls_world;
static _Atomic uint32_t astray;

/* What the backends of the tests write. */
static const char *const OURS[] = { "trapped: the module asked for it",
    "it was handed <values>", "this backend adopts no block",
    "the module asks it to fail", "no exported function '<export>'",
    "cannot open the library '<path>'",
    "the tests' backend defines no entry '<entry>' for this module",
    ("the tests' backend opens a module's library by its path, and was "
        "handed neither that nor bytes that are it"),
    "it was not handed both memories", "trapped: the timeout passed",
    "trapped: the work limit is used up",
    "nothing answers its import 'elsewhere::number'" };

/* Takes each quote of 1 line that has a space in it. */
static void take_quotes(char *at)
{
    char *end = strpbrk(at, "`\n");
    char *next;

    for (; end; end = strpbrk(at, "`\n")) {
        if (*end == '\n') {
            at = end + 1;
            continue;
        }
        next = strpbrk(end + 1, "`\n");
        if (!next)
            return;
        at = next + 1;
        if (*next == '\n')
            continue;
        *next = '\0';
        if (strchr(end + 1, ' ') && line_count < LINES - 16)
            lines[line_count++] = end + 1;
    }
}

/* The false variant reads the document of the host alone. */
static const char *opened;

const char *texts_folder(void)
{
    return (opened);
}

bool texts_open(const char *folder, bool half)
{
    char path[1024];
    size_t got;
    FILE *f;

    for (uint32_t i = 0; i < (half ? 1 : DOCS); i++) {
        snprintf(path, sizeof(path), "%s/%s", folder, NAMES[i]);
        f = fopen(path, "r");
        got = f ? fread(docs[i], 1, DOC_ROOM - 1, f) : 0;
        docs[i][got] = '\0';
        if (f)
            fclose(f);
        if (!got)
            return (false);
        take_quotes(docs[i]);
    }
    for (size_t i = 0; i < sizeof(OURS) / sizeof(*OURS); i++)
        lines[line_count++] = OURS[i];
    opened = folder;
    return (true);
}

static bool is_text(const char *text, size_t len);

/* The docs quote the end of some records alone, from its first mark on. */
static bool is_end(const char *text, size_t len);

/*
** Tells if the len bytes of text are the line of the docs. A reason is a text
** of the docs too, and each other part that changes is any text.
*/
static bool fits(const char *line, const char *text, size_t len)
{
    const char *end = *line == '<' ? strchr(line, '>') : nullptr;
    bool reason;

    if (!*line)
        return (!len || is_end(text, len));
    if (!len && is_cut)
        return (true);
    if (!end)
        return (len && *line == *text && fits(line + 1, text + 1, len - 1));
    reason = !strncmp(line, "<reason>", 8);
    if (!end[1])
        return (len && (!reason || is_text(text, len)));
    for (size_t n = 0; n < len; n++)
        if (text[n] == end[1] && fits(end + 1, text + n, len - n)
            && (!reason || is_text(text, n)))
            return (true);
    return (is_cut);
}

static bool is_end(const char *text, size_t len)
{
    for (uint32_t i = 0; strchr(".,:", *text) && i < line_count; i++)
        if (*lines[i] == *text && fits(lines[i], text, len))
            return (true);
    return (false);
}

/*
** Each line that the text fits is told: some lines have no word of their own.
** A cut text fits lines that it is not of, so it tells none of the others.
*/
static bool is_text(const char *text, size_t len)
{
    bool found = false;

    for (uint32_t i = 0; i < line_count; i++) {
        if ((is_cut && *lines[i] == '<') || !fits(lines[i], text, len))
            continue;
        is_new = is_new || !told[is_cut][i];
        told[is_cut][i] = true;
        found = true;
    }
    return (found);
}

typedef struct {
    const char *said;
    const char *stated;
} texts_other_t;

/* The docs state 1 text for some calls, and tell the word that differs. */
static const texts_other_t OTHERS[] = { { "an observer", "a system" },
    { "observer", "system" }, { "detach", "attach" }, { "resize", "attach" },
    { "send", "attach" }, { "find: ", "describe: " } };

/* Puts the stated word at any of the places of a word said from from on. */
static bool is_other(const char *text, size_t from)
{
    char other[1024];
    const char *at;

    for (size_t i = 0; i < sizeof(OTHERS) / sizeof(*OTHERS); i++)
        for (at = strstr(text + from, OTHERS[i].said); at;
            at = strstr(at + 1, OTHERS[i].said)) {
            snprintf(other, sizeof(other), "%.*s%s%s", (int)(at - text), text,
                OTHERS[i].stated, at + strlen(OTHERS[i].said));
            if (is_text(other, strlen(other)) || is_other(other, (size_t)(at
                - text) + strlen(OTHERS[i].stated)))
                return (true);
        }
    return (false);
}

/* A line of the log of a module is no text of Bridge. */
static bool is_of_module(const bridge_record_t *r, const char *text)
{
    if (!strchr(text, ' '))
        return (true);
    return (r->system && strncmp(text, "system '", 8)
        && strncmp(text, "observer '", 10));
}

/* A text that the docs state is looked up 1 time while its place is free. */
static bool was_known(const char *text, uint64_t **place)
{
    static uint64_t known[1u << 14];
    uint64_t hash = 0xcbf29ce484222325ull;

    for (; *text; text++)
        hash = (hash ^ (uint8_t)*text) * 0x100000001b3ull;
    *place = &known[hash >> 50];
    if (**place == hash)
        return (true);
    **place = hash;
    return (false);
}

void texts_call_here(void)
{
    calls_world = true;
}

/*
** A run prints the first record of each text of the docs, so its output shows
** which messages of the code came: .toolchain/docs/said.py.md.
*/
static bool is_stated(const char *text)
{
    is_new = false;
    if (!is_text(text, strlen(text)) && !is_other(text, 0))
        return (false);
    if (is_new)
        printf("says: %s\n", text);
    return (true);
}

void texts_hear(const bridge_record_t *r)
{
    uint64_t *place;
    char text[1024];

    astray += !calls_world;
    if (!calls_world)
        return;
    snprintf(text, sizeof(text), "%.*s", (int)r->len, r->text);
    is_cut = r->len >= REASON;
    if (!line_count || is_of_module(r, text) || was_known(text, &place)
        || is_stated(text))
        return;
    *place = 0;
    for (uint32_t i = 0; i < strange_count; i++)
        if (!strncmp(strange[i], text, sizeof(strange[i]) - 1))
            return;
    if (strange_count < STRANGE)
        snprintf(strange[strange_count++], sizeof(strange[0]), "%s", text);
}

/* Prints each text that the docs do not state, and forgets it. */
bool texts_known(const char *part)
{
    const bool good = !strange_count;

    for (uint32_t i = 0; i < strange_count; i++)
        printf("%s: FAIL: the docs state no such text: %s\n", part,
            strange[i]);
    strange_count = 0;
    if (astray)
        printf("%s: FAIL: %u records on a thread that calls no world\n",
            part, (uint32_t)astray);
    return (good && !atomic_exchange(&astray, 0));
}
