"""Mirror of env/protocol.hpp: packed layouts of the shared-memory header,
records and pipe messages. Keep the two files in step; the worker's HELLO
message carries its record size, which the pool checks against these."""
import struct

import numpy as np

PROTO_MAGIC = 0x52383054
PROTO_VERSION = 15  # 15: rotating and moving lasers in the clearance; 14: per-action escapes; 12: lives and bombs entries fixed; 13: clearance with the one-frame input delay

N_DIRECTIONS = 9
N_ACTIONS = 18

OBS_SCALARS = 16
OBS_BULLETS, OBS_BULLET_FEATURES = 64, 7
OBS_GRID = 8
OBS_BODIES, OBS_BODY_FEATURES = 8, 4
OBS_LASERS, OBS_LASER_FEATURES = 8, 8
OBS_EXTRA = 6  # version 3: boss presence, position, life fraction; spell time left
OBS_ENEMIES, OBS_ENEMY_FEATURES = 8, 6  # version 6: nearest collidable enemies with motion
OBS_ITEMS, OBS_ITEM_FEATURES = 8, 4  # version 8: nearest items
OBS_HORIZON, OBS_CLEARANCE_FEATURES = 24, 3  # version 9: clearance of each action held for the horizon (10: lasers too; 11: turning bullets)
OBS_CLEARANCE_OFFSET = (OBS_SCALARS + OBS_BULLETS * OBS_BULLET_FEATURES + OBS_GRID * OBS_GRID
                        + OBS_BODIES * OBS_BODY_FEATURES + OBS_LASERS * OBS_LASER_FEATURES + N_ACTIONS + OBS_EXTRA
                        + OBS_ENEMIES * OBS_ENEMY_FEATURES + OBS_ITEMS * OBS_ITEM_FEATURES)
OBS_ESCAPE_SWITCH = 4  # version 14: per action, the fraction of follow-ups that stay clear after it
OBS_ESCAPE_OFFSET = OBS_CLEARANCE_OFFSET + N_ACTIONS * OBS_CLEARANCE_FEATURES
OBS_DIM = OBS_ESCAPE_OFFSET + N_ACTIONS

MSG_HELLO, MSG_DONE = 1, 2
CMD_COLLECT, CMD_QUIT = 1, 2
OUTCOME_NONE, OUTCOME_CLEAR, OUTCOME_MISS, OUTCOME_TIMEOUT, OUTCOME_ERROR = range(5)
OUTCOME_NAMES = {OUTCOME_CLEAR: "clear", OUTCOME_MISS: "miss", OUTCOME_TIMEOUT: "timeout", OUTCOME_ERROR: "error"}

SHM_HEADER = np.dtype([
    ("magic", "<u4"), ("version", "<u4"), ("capacity", "<u4"), ("obs_dim", "<u4"),
    ("n_records", "<u4"), ("steps_left", "<u4"), ("weights_version", "<u4"), ("greedy", "<u4"),
    ("collecting", "<u4"), ("episodes", "<u4"), ("reserved", "<u4", (6,)),
])

RECORD = np.dtype([
    ("action", "<i4"), ("logp", "<f4"), ("episode", "<u4"), ("decision", "<u4"), ("episode_frames", "<u4"),
    ("seed", "<u2"), ("done", "u1"), ("outcome", "u1"),
    ("frames", "<u2"), ("miss", "u1"), ("cleared", "u1"), ("graze", "<f4"), ("damage", "<f4"), ("danger", "<f4"), ("rewinds", "u1"), ("start_stage", "u1"), ("reserved8", "u1", (2,)), ("wall", "<f4"),
    ("stage", "i1"), ("player_state", "u1"), ("bullets", "<u2"),
    ("obs", "<f4", (OBS_DIM,)),
])

CMD = struct.Struct("<6I")         # magic, type, weights_version, steps, greedy, reserved
WORKER_MSG = struct.Struct("<8I")  # magic, type, version, obs_dim, n_actions, record_size, n_records, episodes

assert SHM_HEADER.itemsize == 64
assert RECORD.itemsize == 52 + 4 * OBS_DIM


def pack_collect(weights_version: int, steps: int, greedy: bool) -> bytes:
    return CMD.pack(PROTO_MAGIC, CMD_COLLECT, weights_version, steps, int(greedy), 0)


def pack_quit() -> bytes:
    return CMD.pack(PROTO_MAGIC, CMD_QUIT, 0, 0, 0, 0)
