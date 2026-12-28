/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef TEST_RULES_REFUSED_H
    #define TEST_RULES_REFUSED_H

    #include "rules.h"

/*
** The rule of the refused calls. Each trial is 1 refusal of 1 call:
** - NOW: the image and the checksum are equal right after the refusal.
** - FRAME: as a refused reload, the tables and their rows are equal right
**   after the refusal, and the image is equal after 1 frame.
** - BOTH: the twin does all but the refused call too, as a module whose act
**   fails: it answers a failure in place of the call.
** Each trial gives true when the call was refused.
*/
enum refused_kind : uint32_t {
    REFUSED_NOW,
    REFUSED_FRAME,
    REFUSED_BOTH
};

/*
** A bare world stamps no change, and validates its writes with hashes. A wide
** one has room for one more module with references and lists.
*/
enum refused_world : uint32_t {
    REFUSED_PLAIN,
    REFUSED_BARE,
    REFUSED_WIDE
};

constexpr uint32_t REFUSED_HEARD = 4096;
constexpr uint32_t REFUSED_LAST = 8;
constexpr uint32_t REFUSED_ENTITIES = 8192;
constexpr uint32_t REFUSED_TABLES = 256;
constexpr uint32_t REFUSED_FULL = 512;

/* Where 2 ranges start. An image grows with the highest id, so all lie low. */
constexpr uint32_t REFUSED_FEW = 1400;
constexpr uint32_t REFUSED_HOST = 1450;

/* The modules of a pass. A world holds their libraries open. */
constexpr uint32_t REFUSED_HELD = 3;

/* The range of a wide world that ends at a whole count of 64 ids. */
constexpr uint32_t REFUSED_WHOLE = 1;
constexpr uint32_t REFUSED_END = 576;

/* The first id of the module with slices in a wide world. */
constexpr uint32_t REFUSED_SLICED = 204;

typedef struct refused refused_t;

typedef struct {
    const char *name;
    const char *call;
    const char *says;
    bool (*run)(refused_t *x);
    uint32_t arg;
    enum refused_kind kind;
} refused_trial_t;

struct refused {
    rules_world_t s;
    rules_rng_t r;
    const refused_trial_t *k;
    rules_bytes_t side;
    bool refuse;
    enum refused_world kind;
    bool in_sink;
    uint32_t sink_refused;
    uint64_t own[4];
    uint64_t full[REFUSED_FULL];
    uint32_t full_count;
    uint32_t held;
    uint32_t left;
    char unheld[240];
    char heard[REFUSED_HEARD];
    uint32_t heard_len;
    void *libraries[REFUSED_HELD];
};

extern const char REFUSED_ME[];

uint32_t refused_host_trials(const refused_trial_t **trials);
uint32_t refused_write_trials(const refused_trial_t **trials);
uint32_t refused_load_trials(const refused_trial_t **trials);
uint32_t refused_module_trials(const refused_trial_t **trials);

typedef struct {
    uint32_t call;
    uint32_t when;
    uint32_t good;
    bool refuse;
    uint64_t foreign;
} refused_given_t;

void refused_state(bridge_artifact_t *a, const char *identity,
    const char *file, const refused_given_t *g);
bool refused_open(refused_t *x, uint64_t seed, enum refused_world kind);
void refused_close(refused_t *x);
bool refused_is_full(refused_t *x);
uint32_t refused_count_rows(refused_t *x);
bool refused_fill(refused_t *x);
void refused_before(refused_t *x);
void refused_after(refused_t *x);
void refused_pass(refused_t *x);
void refused_step(refused_t *x, uint32_t step);
uint32_t refused_from_sink(refused_t *x);
void refused_forget(refused_t *x);
bool refused_load(refused_t *x);
bool refused_load_split(refused_t *x);

bool rules_refused(rules_try_t *t);

#endif
