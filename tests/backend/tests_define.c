/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "tests_inside.h"

constexpr enum backend_type I = BACKEND_I32;
constexpr enum backend_type L = BACKEND_I64;

static const tests_shape_t TESTS_SHAPES[TESTS_ENTRIES] = {
    { { I }, 1, I },
    { { I }, 1, I },
    { { I }, 1, I },
    { {}, 0, L },
    { { L }, 1, 0 },
    { { L, I, I }, 3, 0 },
    { { L, I }, 2, 0 },
    { { I }, 1, I },
    { { I }, 1, I },
    { { I }, 1, I },
    { { I, I }, 2, I },
    { { I }, 1, I },
    { { I }, 1, I },
    { { I }, 1, 0 },
    { { I, I }, 2, 0 }
};

typedef struct {
    const char *marker;
    enum tests_entry entry;
    tests_shape_t shape;
} tests_reshape_t;

static const tests_reshape_t TESTS_RESHAPES[3] = {
    { "test_expect_wide", TESTS_DECLARE, { { L }, 1, I } },
    { "test_expect_narrow", TESTS_ATTACH, { { I, I, I }, 3, 0 } },
    { "test_expect_no_answer", TESTS_SPAWN, { {}, 0, 0 } }
};

uint32_t tests_find_reshape(void *lib)
{
    uint32_t k = 0;

    while (k < 3 && !os_lib_get_symbol(lib, TESTS_RESHAPES[k].marker))
        k++;
    return (k < 3 ? k + 1 : 0);
}

static const tests_shape_t *find_shape(const backend_module_t *m, uint32_t k)
{
    if (m->reshaped && TESTS_RESHAPES[m->reshaped - 1].entry == k)
        return (&TESTS_RESHAPES[m->reshaped - 1].shape);
    return (&TESTS_SHAPES[k]);
}

static bool is_shaped(const tests_shape_t *shape, const backend_sig_t *sig)
{
    uint32_t results = shape->result ? 1 : 0;
    uint32_t k = 0;

    if (sig->param_count != shape->count || sig->result_count != results)
        return (false);
    while (k < shape->count && sig->params[k] == shape->params[k])
        k++;
    if (k < shape->count)
        return (false);
    return (!results || sig->results[0] == shape->result);
}

BACKEND_EXPORT int define_func(backend_instance_t *i,
    const backend_entry_t *entry, backend_err_t *err)
{
    uint32_t k = 0;

    if (i->m->undefined) {
        snprintf(err->text, sizeof(err->text), "the tests' backend defines "
            "no entry '%.100s' for this module", entry->field);
        return (-1);
    }
    while (k < TESTS_ENTRIES && strcmp(entry->field, TESTS_ENTRY_NAMES[k]))
        k++;
    if (k == TESTS_ENTRIES || strcmp(entry->ns, BRIDGE_NAMESPACE))
        return (0);
    if (!is_shaped(find_shape(i->m, k), entry->sig)) {
        snprintf(err->text, sizeof(err->text), "the entry '%.100s' is "
            "declared with another signature than bridge_abi.h states",
            entry->field);
        return (-1);
    }
    if (!i->m->unanswered)
        i->fns[k] = entry->fn;
    i->uds[k] = entry->ud;
    return (0);
}
