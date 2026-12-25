/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef TEST_RULES_TEXTS_H
    #define TEST_RULES_TEXTS_H

    #include "bridge.h"

/*
** The texts of Bridge, as docs/extern states them: each quote with a space in
** it. A record of Bridge in any rule is one of them from its start to its end.
** In a quote, a word in angle brackets is a part that changes.
*/
[[nodiscard]] bool texts_open(const char *folder, bool half);
void texts_hear(const bridge_record_t *r);
bool texts_known(const char *part);

#endif
