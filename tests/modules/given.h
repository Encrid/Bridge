/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef TEST_GIVEN_H
    #define TEST_GIVEN_H

    #include "test_module.h"

void given_say(const test_api_t *api, const char *text);

void given_tell(const test_api_t *api, const char *when);

#endif
