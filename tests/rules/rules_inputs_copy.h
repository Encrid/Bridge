/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef TEST_RULES_INPUTS_COPY_H
    #define TEST_RULES_INPUTS_COPY_H

    #include "bridge.h"

/*
** Bridge copies what it keeps of a config, so the host can free it when the
** call returns: docs/extern/bridge.h.md, *bridge_module_config_t*. So each
** rule hands over a copy of each struct, list and text, and then spoils it.
*/
typedef struct inputs_block inputs_block_t;

[[nodiscard]] const bridge_config_t *inputs_copy_config(inputs_block_t **c,
    const bridge_config_t *cfg);
[[nodiscard]] const bridge_artifact_t *inputs_copy_artifacts(
    inputs_block_t **c, const bridge_artifact_t *a, uint32_t count);
[[nodiscard]] const bridge_order_t *inputs_copy_order(inputs_block_t **c,
    const bridge_order_t *pairs, uint32_t count);
void inputs_spoil(inputs_block_t **c);

#endif
