/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "rows.h"
#include "schema_rules.h"
#include "schema_test.h"

static int run(int argc, char **argv)
{
    const char *first = argc > 2 ? "{ float x; double y; }" : nullptr;
    int failed;

    if (argc > 1 && !strcmp(argv[1], "model")) {
        schema_rules(argv + 1, argc - 1);
        return (0);
    }
    if (argc > 2 && schema_is_probe(argv[1])) {
        failed = schema_run_probe(argv[1], argv[2]);
        printf("alive\n");
        return (failed);
    }
    if (argc > 1 && strcmp(argv[1], "all")) {
        failed = strcmp(argv[1], "was") ? schema_run_room() : schema_run_was();
        printf("alive\n");
        return (failed);
    }
    failed = schema_run_structs(first);
    failed += schema_run_constants();
    failed += schema_run_refusals();
    failed += schema_run_was();
    printf("%s\n", failed ? "FAIL" : "every descriptor read as it should, "
        "and every other refused by its word");
    printf("alive\n");
    return (failed != 0);
}

int main(int argc, char **argv)
{
    return (argc > 1 ? run(argc, argv) : rows_run(run));
}
