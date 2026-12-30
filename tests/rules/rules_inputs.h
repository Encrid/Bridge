/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef TEST_RULES_INPUTS_H
    #define TEST_RULES_INPUTS_H

    #include "bridge.h"

/* The laws read the lists of a world with at most so many modules. */
constexpr int INPUTS_MODULES = 256;

/* The lines of a plan with types that go, and so the singletons among them. */
constexpr uint32_t INPUTS_LONE = 32;

/* Where an image has the hash of the shape of its world: 8 bytes. */
constexpr uint32_t INPUTS_SHAPE = 32;

/*
** What a world did for the claims that move it: rules_inputs_back.c. The last 4
** are of the end of a world. It ran again and gave what its real run gave, or it
** ran again 2 times from before its reloads. Or it refused that image, or it had
** other modules or types at its end than in its first image.
*/
enum inputs_way {
    INPUTS_BACK, INPUTS_ON, INPUTS_WAITED, INPUTS_AGAIN, INPUTS_OLDER,
    INPUTS_REFUSED, INPUTS_OTHER, INPUTS_WAYS
};

/* A new world meets one after a reload, a way with orphans or a refused one. */
enum inputs_met { INPUTS_NEW, INPUTS_ORPHAN, INPUTS_KEPT, INPUTS_METS };

/* The ways that the parts of a rule must reach together. */
constexpr uint32_t INPUTS_DUE = INPUTS_AGAIN + 1;

/*
** What the modules of a world state: their names, the terms that the systems and
** the observers of their plans have, and the spawns of each one. Then their last
** load.
*/
typedef struct {
    uint32_t names;
    uint32_t terms;
    int64_t spawns[INPUTS_MODULES];
    const void *loads[INPUTS_MODULES];
} inputs_stated_t;

bool inputs_finds_late(bridge_world_t *w, const void *const *then);
void inputs_read_stated(bridge_world_t *w, inputs_stated_t *s);
void inputs_judge_refusal(bridge_world_t *w, const inputs_stated_t *then,
    const inputs_stated_t *now, const char *refusal);

/*
** The digest of the inputs of a seed: docs/contributing/tests.md, *The inputs
** of a rule*. It is a hash of what a rule hands to Bridge: the settings, the
** lists, the edits, the texts and the images. So a rule that takes a seed and
** hands Bridge the same inputs each time gives the same digest each time.
*/
void inputs_open(void);
void inputs_start(void);
uint64_t inputs_mark(void);
void inputs_return(uint64_t mark);
void inputs_end(uint32_t slot);
bool inputs_differ(void);
void inputs_print(void);
void inputs_note(const void *at, uint64_t len);
void inputs_note_text(const char *text);
uint64_t inputs_get_digest(void);

[[nodiscard]] bridge_world_t *inputs_create(const bridge_config_t *cfg,
    bridge_sink_fn_t sink, void *ud);
[[nodiscard]] int inputs_load(bridge_world_t *w, const bridge_artifact_t *a);
[[nodiscard]] int inputs_reload(bridge_world_t *w, const bridge_artifact_t *a,
    uint32_t count);
[[nodiscard]] int inputs_unload(bridge_world_t *w, const char *identity);
[[nodiscard]] int inputs_write(bridge_world_t *w, const char *identity,
    const bridge_edit_t *edits, uint32_t count);
[[nodiscard]] int inputs_spawn(bridge_world_t *w, const char *identity,
    uint64_t *ids, uint32_t count);
[[nodiscard]] int inputs_spawn_at(bridge_world_t *w, const uint64_t *ids,
    uint32_t count);
[[nodiscard]] int inputs_spawn_in(bridge_world_t *w, uint32_t range,
    uint64_t *ids, uint32_t count);
int64_t inputs_relay(bridge_world_t *w, const bridge_relay_t *r);
int inputs_apply(bridge_world_t *w, const void *at, uint64_t len);
int inputs_seed(bridge_world_t *w, const void *at, uint64_t len);
[[nodiscard]] int inputs_destroy(bridge_world_t *w);
void inputs_judge(bridge_world_t *w);
void inputs_judge_tick(bridge_world_t *w);
void inputs_break(const char *law, uint64_t is, uint64_t due);
uint8_t *inputs_take(bridge_world_t *w, int64_t *len);
void inputs_judge_empty(bridge_world_t *w);
void inputs_judge_image(bridge_world_t *w);
bool inputs_tracks(const bridge_world_t *w);
void inputs_drop_since(const bridge_world_t *w);
void inputs_start_calm(bool pairs);
void inputs_be_calm(bool is);
bool inputs_ends_calm(const bridge_world_t *w);
bool inputs_end_calm(void);
uint64_t inputs_count_calms(void);
bool inputs_keep_since(bridge_world_t *w, bool reads);
void inputs_leave_since(bridge_world_t *w, const void *at, uint64_t len);
void inputs_judge_since(bridge_world_t *w, bridge_world_t *peer,
    const uint8_t *at, int64_t len, const char *said);
void inputs_tell_since(const char *name);
void inputs_track(const bridge_world_t *w, bool tracks);
void inputs_note_apply(const bridge_world_t *w);
void inputs_stay(void);
bool inputs_take_stay(void);
void inputs_name_dead(void);
void inputs_settle_doubt(bool dead);
void inputs_doubt(uint32_t holder);
void inputs_go_on(bool back);
void inputs_count_way(enum inputs_way way);
uint64_t inputs_get_ways(enum inputs_way way);

uint64_t inputs_take_ways(enum inputs_way way);
bool inputs_moves(void);
bool inputs_stopped(void);
uint8_t *inputs_take_due(bridge_world_t *w, int64_t *len);
void inputs_hear_stop(const char *text);
bool inputs_hears(void);
bool inputs_reads(const bridge_world_t *w);
void inputs_keep(bridge_world_t *w);
void inputs_keep_first(bridge_world_t *w, const char *phase);
void inputs_keep_end(bridge_world_t *w, int result);
void inputs_drop_first(const bridge_world_t *w);
bool inputs_hear_again(const char *text);
void inputs_rerun(bridge_world_t *w);
void inputs_run_once(bool once);

/*
** What a part knows of the systems of a world that goes back over a reload with
** other terms, in the order of the image: 1 if the smallest set of the terms of
** now had a row in the image, 0 if not, and UINT32_MAX for a system that chooses
** no lead. Without this call, the image must come back as it was. The take gives
** the count of the ways back where such a system held the other answer.
*/
void inputs_tell_leads(const bridge_world_t *w, const uint32_t *rows,
    uint32_t count);
uint32_t inputs_take_led(void);
void inputs_note_reload(const bridge_world_t *w);
void inputs_drop(const bridge_world_t *w);
void inputs_start_story(const bridge_world_t *w, const bridge_config_t *cfg);
void inputs_tell_story(const bridge_world_t *w, const bridge_artifact_t *a,
    uint32_t count, bool again);
void inputs_tell_order(const bridge_world_t *w, const bridge_order_t *pairs,
    uint32_t count);
void inputs_drop_story(const bridge_world_t *w);
void inputs_meet_peer(bridge_world_t *w, enum inputs_met met);
bool inputs_tell_peers(const char *name, uint64_t same[2]);
bool inputs_read_config(const bridge_world_t *w, bridge_config_t *cfg);
const bridge_artifact_t *inputs_find_load(const bridge_world_t *w,
    const char *identity, uint32_t back);
void inputs_open_peers(void);
void inputs_open_orphans(void);
void inputs_start_orphans(void);
bool inputs_tell_orphans(const char *name, uint64_t ended[3]);
uint32_t inputs_find_dropped(bridge_world_t *w, const bridge_artifact_t *a,
    uint32_t count);
void inputs_leave_orphans(bridge_world_t *w, const bridge_artifact_t *a,
    uint32_t count, uint32_t dropped);
[[nodiscard]] bool inputs_give_lone(bridge_world_t *w, const char *by,
    const char *name, uint32_t k);
bool inputs_judge_lone(bridge_world_t *w, const char *name, uint32_t k,
    uint32_t *numbers);
bool inputs_writes_lone(const bridge_setting_list_t *plan, const char *name,
    uint32_t actors);
void inputs_meet(bool meets);
bool inputs_meets(void);
void inputs_go_back(bridge_world_t *w, bool ran);
const char *inputs_take_broken(void);
[[nodiscard]] int inputs_run_phase(bridge_world_t *w, const char *phase);
void inputs_run_frames(bridge_world_t *w, int count);
uint32_t inputs_take_phases(void);
[[nodiscard]] int inputs_order(bridge_world_t *w, const bridge_order_t *pairs,
    uint32_t count);

    #ifndef INPUTS_OWN
        #define bridge_create inputs_create
        #define bridge_destroy inputs_destroy
        #define bridge_load inputs_load
        #define bridge_reload inputs_reload
        #define bridge_unload inputs_unload
        #define bridge_write inputs_write
        #define bridge_spawn inputs_spawn
        #define bridge_spawn_at inputs_spawn_at
        #define bridge_spawn_in inputs_spawn_in
        #define bridge_relay inputs_relay
        #define bridge_apply_image inputs_apply
        #define bridge_seed_image inputs_seed
        #define bridge_run_phase inputs_run_phase
        #define host_run_frames_unsaid inputs_run_frames
        #define bridge_set_order inputs_order
    #endif

#endif
