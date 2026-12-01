// Protocol between an environment worker (env/worker.cpp) and the trainer
// (th08rl/protocol.py mirrors these layouts).
//
// The trainer gives each worker a command pipe, a message pipe and a
// shared-memory file: a ShmHeader followed by `capacity` Records. A collect
// starts with one CmdMsg; the worker samples actions with the exported policy
// of that weights version and appends records until it has taken `steps`
// actions, then appends a pending record and writes one DoneMsg.
//
// Records of one worker form a continuous stream across collects:
// - decision record (action >= 0): the observation, the action taken and its
//   log-probability; its interval fields describe what happened since the
//   previous record (the outcome of the previous action);
// - episode-end record (done = 1, action = -1): interval fields carry the
//   outcome of the last action; obs is the final observation (used to
//   bootstrap a truncated episode);
// - pending record (done = 0, action = -1), last of a collect: the current
//   observation for bootstrapping. The next collect starts by deciding on that
//   same observation; its interval fields are then zero.
//
// Episodes are independent processes forked from the worker, so an episode
// may span collects: its process blocks on the command pipe in between.
#pragma once
#include <cstdint>

#define PROTO_MAGIC 0x52383054u  // "T08R"
#define PROTO_VERSION 15 // 2: Record.damage; 3: OBS_EXTRA; 4: Record.danger; 5: Record.rewinds; 6: OBS_ENEMIES; 7: Record.wall; 8: OBS_ITEMS; 9: OBS_CLEARANCE; 10: lasers in OBS_CLEARANCE; 11: turning bullets in it; 12: lives and bombs fixed; 13: input delay in OBS_CLEARANCE; 14: OBS_ESCAPE; 15: rotating and moving lasers in OBS_CLEARANCE

#define N_DIRECTIONS 9
#define N_ACTIONS 18             // 9 directions x {unfocused, focused}; Shoot is always held

// Observation layout (see env/obs.cpp)
#define OBS_SCALARS 16
#define OBS_BULLETS 64
#define OBS_BULLET_FEATURES 7
#define OBS_GRID 8               // OBS_GRID x OBS_GRID bullet density over the playfield
#define OBS_BODIES 8
#define OBS_BODY_FEATURES 4
#define OBS_LASERS 8
#define OBS_LASER_FEATURES 8
// Appended in version 3 (so older networks expand with zero weights): the
// first boss's presence, relative position and life fraction, and the spell
// card's remaining time fraction, as the HUD shows them.
#define OBS_EXTRA 6
// Appended in version 6: the nearest collidable enemies with their motion
// (body rectangles alone carry no velocity, and fast enemies rammed the player).
#define OBS_ENEMIES 8
#define OBS_ENEMY_FEATURES 6
// Appended in version 8: the nearest items (power items decide the shot's
// strength; without them in view Stage 2 began with ~35 of 128 power where a
// human has ~115).
#define OBS_ITEMS 8
#define OBS_ITEM_FEATURES 4
// Appended in version 9: per action, the hitbox clearance if the action were
// held for OBS_HORIZON frames with bullets and enemies moving on linearly
// (version 10: and lasers, with their growth and activation times;
// version 11: bullets keep turning and changing speed as over the last frame;
// version 13: the first frame moves by the previous action, inputs act one
// frame late; version 15: lasers keep rotating and their origins moving as
// over the last two frames) (policies walked into single slow bullets at
// Stage 1's boss with p ~1).
#define OBS_HORIZON 24
#define OBS_CLEARANCE_FEATURES 3
#define OBS_CLEARANCE_OFFSET (OBS_SCALARS + OBS_BULLETS * OBS_BULLET_FEATURES + OBS_GRID * OBS_GRID + \
                              OBS_BODIES * OBS_BODY_FEATURES + OBS_LASERS * OBS_LASER_FEATURES + N_ACTIONS + \
                              OBS_EXTRA + OBS_ENEMIES * OBS_ENEMY_FEATURES + OBS_ITEMS * OBS_ITEM_FEATURES)
// Appended in version 14: per action, its escapes: the fraction of follow-up
// actions that, taken after OBS_ESCAPE_SWITCH frames of this one, stay clear
// for the rest of the horizon (0: this action corners the player). 1 when no
// action meets a hazard within the horizon. Shielded misses on Normal came
// with every action already in contact a few frames ahead.
#define OBS_ESCAPE_SWITCH 4
#define OBS_ESCAPE_OFFSET (OBS_CLEARANCE_OFFSET + N_ACTIONS * OBS_CLEARANCE_FEATURES)
#define OBS_DIM (OBS_ESCAPE_OFFSET + N_ACTIONS)

enum { MSG_HELLO = 1, MSG_DONE = 2 };
enum { CMD_COLLECT = 1, CMD_QUIT = 2 };
enum {
    OUTCOME_NONE = 0,
    OUTCOME_CLEAR = 1,    // the episode's last stage was cleared
    OUTCOME_MISS = 2,     // the player was hit
    OUTCOME_TIMEOUT = 3,  // max_frames reached (truncated)
    OUTCOME_ERROR = 4,    // the episode process failed; obs is zero
};

#pragma pack(push, 1)
struct ShmHeader {
    uint32_t magic, version, capacity, obs_dim;
    uint32_t n_records;       // records written in the current collect
    uint32_t steps_left;      // actions still to take in the current collect
    uint32_t weights_version; // policy of the current collect
    uint32_t greedy;
    uint32_t collecting;      // a collect is in progress
    uint32_t episodes;        // episodes ended by this worker so far
    uint32_t reserved[6];
};

struct Record {
    int32_t action;           // -1 for episode-end and pending records
    float logp;
    uint32_t episode;         // per-worker episode index
    uint32_t decision;        // decision index within the episode
    uint32_t episode_frames;  // game frames since the episode started
    uint16_t seed;            // RNG seed of the episode
    uint8_t done, outcome;
    // Interval since the previous record of this episode:
    uint16_t frames;          // game frames advanced
    uint8_t miss;             // the player was hit
    uint8_t cleared;          // a stage was cleared
    float graze;              // graze gained
    float damage;             // life the bosses lost
    float danger;             // hazard proximity of obs (obs.hpp), for reward shaping
    uint8_t rewinds;          // 0: the episode started at the stage start; n: n-th rewind after a miss
    uint8_t start_stage;      // the stage the episode started at (0: story run, otherwise practice)
    uint8_t reserved8[2];
    float wall;               // side-wall proximity of the player (obs.hpp), for reward shaping
    // State now:
    int8_t stage;
    uint8_t player_state;
    uint16_t bullets;         // active bullets
    float obs[OBS_DIM];
};

struct CmdMsg {
    uint32_t magic, type;
    uint32_t weights_version; // load <weights-dir>/policy-<version>.bin
    uint32_t steps;
    uint32_t greedy;
    uint32_t reserved;
};

struct WorkerMsg {
    uint32_t magic, type;     // MSG_HELLO or MSG_DONE
    uint32_t version, obs_dim, n_actions, record_size;
    uint32_t n_records, episodes;
};
#pragma pack(pop)
