/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef TEST_RULES_VERSIONS_H
    #define TEST_RULES_VERSIONS_H

    #include "rules_kept.h"

/*
** The rule of the versions: 2 modules go through versions. Each one declares
** some of the types of its module, gives one a field more or another storage
** layout, and can leave out one that a field of another type needs: an orphan.
**
** A version of each module can find an orphan and give it to entities. The next
** one can leave it, so its rows stay with no module that holds it. A later
** version declares it again, as it was or in another way, also without the field
** of the type below it. That can end an orphan below it, which has rows too.
**
** A type can have a field of a type below it. One that has none, and that no
** other type has, can be a tag. In half of the worlds the first field of each
** type is a reference. An empty table stays for 1 to 4 barriers. In 1 of 3 worlds
** no type is in a table.
**
** After each reload the world has the types of the model and no other one, and
** each entity has each unit of its values. The world takes its own image, and a
** new world takes the image: inputs_meet_peer. So nothing of an older version
** stays. A reload that is refused tells its fault, and changes no byte of
** the image. At the end no type is left, and nothing that a type used.
*/
constexpr uint32_t VERSIONS_TYPES = 4;
constexpr uint32_t VERSIONS_MODULES = 2;
constexpr uint32_t VERSIONS_WORLDS = 4;
constexpr uint32_t VERSIONS_STEPS = 12;
constexpr uint32_t VERSIONS_IDS = 3;
constexpr uint32_t VERSIONS_WORDS = 64;

extern const char *const VERSIONS_ID[VERSIONS_MODULES];
extern const char *const VERSIONS_NAMES[VERSIONS_TYPES];

typedef struct {
    enum bridge_storage storage;
    uint32_t more;
    uint32_t words;
    uint32_t finders;
    bool stated;
    bool bare;
} version_t;

enum versions_way { VERSIONS_TAKEN, VERSIONS_AGAIN, VERSIONS_GIVEN,
    VERSIONS_MOVED, VERSIONS_EMPTIED, VERSIONS_ENDED, VERSIONS_THROUGH, VERSIONS_WAYS };

/*
** The type below each one that it has a field of, or its own number. Each entity
** has a row of each type that has is true for. A type that no module declares
** keeps its layout in now. Bit i of full is 1 if the unit i of the rows of a type
** has the value of its entity, and 0 if a version added it, with zeros. The world
** has each type that knew is true for, before the reload. In a deep world,
** versions leave out each type that a field needs, so orphans lie below orphans.
*/
typedef struct {
    plan_world_t w;
    uint32_t below[VERSIONS_TYPES];
    version_t now[VERSIONS_TYPES];
    version_t next[VERSIONS_TYPES];
    uint64_t ids[VERSIONS_IDS];
    uint64_t full[VERSIONS_TYPES];
    bool has[VERSIONS_TYPES];
    bool knew[VERSIONS_TYPES];
    bool refers;
    bool apart;
    bool deep;
    bool low;
    uint32_t keeps;
    uint32_t seen[VERSIONS_WAYS];
} versions_t;

uint32_t versions_get_owner(const versions_t *s, uint32_t k);

/*
** Whether the world of now, or that of the next version, has k: a module
** declares it or found it, or a type that the world has has a field of it:
** docs/extern/bridge_abi.h.md, *A reload*.
*/
bool versions_is_known(const versions_t *s, uint32_t k, bool now);

/* Whether k has a field of the type below it, in the world or in the version. */
bool versions_has_field(const versions_t *s, uint32_t k, bool now);

/* The next version of a module, whose fields are all of types that it can see. */
void versions_draw(versions_t *s, uint32_t module, rules_rng_t *r);

/*
** A version of the first module that finds its last type and declares the one
** below it with no field, and changes the first one. The type between them is
** in the old layouts only. False if the world has no such 4 types.
*/
bool versions_draw_through(versions_t *s);

/*
** Whether the last reload gave what docs/extern/bridge_abi.h.md states for the
** version: no refusal, or the text of its first fault.
*/
bool versions_judge(versions_t *s, uint32_t module, bool refused,
    rules_try_t *t);

#endif
