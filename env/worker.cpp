// Environment worker: plays episodes of the headless game with the exported
// policy and streams records to the trainer (protocol in protocol.hpp).
//
// Every episode is a child process forked from the worker. The child creates
// a fresh story session at the start stage with the episode's RNG seed (the
// game records that seed, so the episode's replay stays valid), plays until a
// miss, the end of the last stage or the frame limit, and exits. A child that
// runs out of steps in the middle of an episode appends a pending record,
// reports, and blocks on the command pipe until the next collect.
//
// Usage: th08_worker --dat <th08.dat> --fd-in N --fd-out N --shm <file> --capacity N
//          --weights-dir <dir> [--worker N] [--seed N] [--difficulty N] [--shot N]
//          [--stage N] [--stages N] [--decision-frames N] [--max-frames N]
//          [--rewinds N] [--snapshot-every N] [--snapshots N] [--danger-scale PIXELS]
//          [--start-stages S,S,...] [--spell-damage-scale X] [--shield K] [--anti-trap 0|1] [--shield-margin PX]
//
// --spell-damage-scale: boss damage during spell cards is multiplied by X in
// the records. The game divides shot damage by 7 during spell cards
// (EnemyManager::Update), which made card damage worthless as a reward.
//
// --start-stages: each stage-start episode begins at one of these stages,
// chosen from its seed. Stage 0 starts a story run; later stages start the
// game's practice mode for that stage (its own power and lives), which ends
// at the stage clear: such an episode ends there whatever --stages says.
//
// Rewinds (training only): an episode keeps forked snapshots of itself every
// --snapshot-every frames (the last --snapshots of them). After a miss it
// wakes the oldest snapshot, which continues as a new episode with fresh
// action sampling, up to --rewinds times per stage-start episode. Hard
// sections are thus replayed from shortly before the miss. A woken snapshot
// first snapshots itself again, so a miss soon after the resume point
// rewinds to that point instead of ending the chain (Final A's last card
// ended chains this way within ~240 frames of each resume).
#include "obs.hpp"

#include "EnemyManager.hpp"
#include "Spellcard.hpp"
#include "policy.hpp"
#include "protocol.hpp"

#include <cerrno>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <exception>
#include <fcntl.h>
#include <string>
#include <csignal>
#include <deque>
#include <vector>
#include <sys/mman.h>
#include <sys/wait.h>
#include <unistd.h>

using namespace th08rl;

namespace {

struct Args {
    std::string dat, shm, weights_dir;
    int fd_in = -1, fd_out = -1, capacity = 0, worker = 0;
    std::uint64_t seed = 1;
    int difficulty = 0, shot = 2, stage = 0, stages = 1, decision_frames = 2;
    int max_frames = 20000;
    int rewinds = 0, snapshot_every = 240, snapshots = 3;
    float danger_scale = 6.0f;
    std::vector<int> start_stages;  // empty: --stage
    float spell_damage_scale = 1.0f;
    int shield = 0;  // apply_shield (obs.hpp) before sampling; the recorded logp is the shielded one
    bool anti_trap = false;
    float shield_margin = 0;
};
Args g_args;
ShmHeader *g_hdr;
Record *g_recs;
constexpr int kExitQuit = 3;

[[noreturn]] void die(const char *msg) {
    std::fprintf(stderr, "[worker %d] FATAL: %s\n", g_args.worker, msg);
    std::fflush(stderr);
    _exit(70);
}

std::uint64_t splitmix64(std::uint64_t &s) {
    std::uint64_t z = (s += 0x9e3779b97f4a7c15ull);
    z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ull;
    z = (z ^ (z >> 27)) * 0x94d049bb133111ebull;
    return z ^ (z >> 31);
}

void write_all(int fd, const void *p, size_t n) {
    const char *c = static_cast<const char *>(p);
    while (n) {
        ssize_t w = write(fd, c, n);
        if (w < 0 && errno == EINTR) continue;
        if (w <= 0) die("message pipe closed");
        c += w;
        n -= size_t(w);
    }
}

// Blocks for the next command; returns false when the trainer is gone.
bool read_cmd(CmdMsg *cmd) {
    char *c = reinterpret_cast<char *>(cmd);
    size_t got = 0;
    while (got < sizeof *cmd) {
        ssize_t r = read(g_args.fd_in, c + got, sizeof *cmd - got);
        if (r < 0 && errno == EINTR) continue;
        if (r <= 0) return false;
        got += size_t(r);
    }
    if (cmd->magic != PROTO_MAGIC) die("bad command");
    return cmd->type == CMD_COLLECT;
}

void send_msg(std::uint32_t type) {
    WorkerMsg m{PROTO_MAGIC, type, PROTO_VERSION, OBS_DIM, N_ACTIONS, sizeof(Record), g_hdr->n_records,
                g_hdr->episodes};
    write_all(g_args.fd_out, &m, sizeof m);
}

Record &append() {
    if (g_hdr->n_records >= g_hdr->capacity) die("record buffer full");
    Record &r = g_recs[g_hdr->n_records++];
    std::memset(&r, 0, sizeof r);
    return r;
}

struct Interval {
    std::uint16_t frames = 0;
    std::uint8_t miss = 0, cleared = 0;
    float graze = 0, damage = 0;
};

// Life the bosses lost since the previous call. A boss's life is refilled at
// each new phase, so only decreases count.
struct BossDamage {
    const void *boss[8] = {};
    int life[8] = {};
    float take() {
        float dmg = 0;
        for (int i = 0; i < 8; i++) {
            const th08::Enemy *e = th08::g_EnemyManager.bosses[i];
            const int now = e ? e->life : 0;
            if (e && e == boss[i] && now < life[i]) dmg += float(life[i] - now);
            boss[i] = e;
            life[i] = now;
        }
        return dmg;
    }
};

struct Episode {
    std::uint32_t index = 0, decision = 0, frames = 0;
    std::uint16_t seed = 0;
    std::uint8_t rewinds = 0, start_stage = 0;
};

// A forked copy of the episode, blocked until woken with a fresh sampling seed.
struct Snapshot {
    pid_t pid;
    int fd;
    std::uint32_t frames;
};

void drop(Snapshot &sn) {
    kill(sn.pid, SIGKILL);
    close(sn.fd);
    while (waitpid(sn.pid, nullptr, 0) < 0 && errno == EINTR) {
    }
}

// Waits for a woken snapshot (now the active episode) and exits with its status.
[[noreturn]] void follow(pid_t pid) {
    int status = 0;
    while (waitpid(pid, &status, 0) < 0 && errno == EINTR) {
    }
    _exit(WIFEXITED(status) ? WEXITSTATUS(status) : 72);
}

float g_danger;  // danger of the most recent observation

void fill(Record &r, const Episode &ep, const Interval &iv, const th08::headless::State &s, const float *obs) {
    r.episode = ep.index;
    r.decision = ep.decision;
    r.episode_frames = ep.frames;
    r.seed = ep.seed;
    r.frames = iv.frames;
    r.miss = iv.miss;
    r.cleared = iv.cleared;
    r.graze = iv.graze;
    r.damage = iv.damage;
    r.stage = std::int8_t(s.stage);
    r.player_state = std::uint8_t(s.player_state);
    r.bullets = std::uint16_t(s.bullets);
    if (obs) std::memcpy(r.obs, obs, sizeof r.obs);
    r.danger = g_danger;
    r.wall = wall_proximity(s);
    r.rewinds = ep.rewinds;
    r.start_stage = ep.start_stage;
}

// Makes sure the current collect has a step left, reporting the finished one
// and waiting for the next. The pending record carries `obs` and the interval.
void ensure_budget(Policy &policy, const Episode &ep, Interval &iv, const th08::headless::State &s, const float *obs) {
    if (g_hdr->steps_left) return;
    if (g_hdr->collecting) {
        Record &r = append();
        r.action = -1;
        fill(r, ep, iv, s, obs);
        iv = Interval{};
        g_hdr->collecting = 0;
        send_msg(MSG_DONE);
    }
    CmdMsg cmd;
    if (!read_cmd(&cmd)) _exit(kExitQuit);
    g_hdr->n_records = 0;
    g_hdr->steps_left = cmd.steps;
    g_hdr->weights_version = cmd.weights_version;
    g_hdr->greedy = cmd.greedy;
    g_hdr->collecting = 1;
    if (cmd.weights_version && policy.version() != cmd.weights_version) {
        char path[1024];
        std::snprintf(path, sizeof path, "%s/policy-%u.bin", g_args.weights_dir.c_str(), cmd.weights_version);
        std::string err = policy.load(path, OBS_DIM, N_ACTIONS);
        if (!err.empty()) die(err.c_str());
    }
}

void run_episode(std::uint32_t index) {
    std::uint64_t mix = g_args.seed * 0x100000001b3ull ^ (std::uint64_t(g_args.worker) << 40) ^ index;
    Episode ep;
    ep.index = index;
    ep.seed = std::uint16_t(splitmix64(mix));
    std::uint64_t rng = splitmix64(mix);

    th08::headless::Config cfg;
    cfg.dat_path = g_args.dat.c_str();
    cfg.story = true;
    cfg.stage = g_args.stage;
    if (!g_args.start_stages.empty()) {
        cfg.stage = g_args.start_stages[splitmix64(mix) % g_args.start_stages.size()];
        cfg.story = cfg.stage == 0;
    }
    ep.start_stage = std::uint8_t(cfg.stage);
    cfg.difficulty = g_args.difficulty;
    cfg.shot = g_args.shot;
    cfg.seed = ep.seed;
    th08::headless::Session session(cfg);

    Policy policy;
    if (g_hdr->collecting && g_hdr->weights_version) {
        char path[1024];
        std::snprintf(path, sizeof path, "%s/policy-%u.bin", g_args.weights_dir.c_str(), g_hdr->weights_version);
        std::string err = policy.load(path, OBS_DIM, N_ACTIONS);
        if (!err.empty()) die(err.c_str());
    }

    static float obs[OBS_DIM], logits[N_ACTIONS];
    th08::headless::State s = session.state();
    int last_action = -1, stages_cleared = 0;
    const bool practice = !cfg.story;
    bool was_complete = s.stage_complete;
    BossDamage boss_damage;
    boss_damage.take();
    g_danger = build_observation(session, s, last_action, obs);
    Interval iv;
    std::deque<Snapshot> snaps;
    std::uint32_t last_snapshot = 0;
    bool snapshot_now = false;  // just resumed: keep the resume point
    for (;;) {
        if (g_args.rewinds > ep.rewinds &&
            (snapshot_now || ep.frames >= last_snapshot + std::uint32_t(g_args.snapshot_every))) {
            snapshot_now = false;
            last_snapshot = ep.frames;
            int p[2];
            if (pipe(p)) die("pipe failed");
            pid_t pid = fork();
            if (pid < 0) die("fork failed");
            if (pid == 0) {
                close(p[1]);
                for (auto &sn : snaps) close(sn.fd);
                snaps.clear();
                std::uint64_t seed;
                if (read(p[0], &seed, sizeof seed) != sizeof seed) _exit(0);  // never woken
                close(p[0]);
                // Resumed after a miss of the original: a new episode from here.
                rng = seed;
                ep.rewinds++;
                iv = Interval{};
                last_snapshot = ep.frames;
                snapshot_now = true;
                if (g_hdr->weights_version && policy.version() != g_hdr->weights_version) {
                    char path[1024];
                    std::snprintf(path, sizeof path, "%s/policy-%u.bin", g_args.weights_dir.c_str(),
                                  g_hdr->weights_version);
                    std::string err = policy.load(path, OBS_DIM, N_ACTIONS);
                    if (!err.empty()) die(err.c_str());
                }
            } else {
                close(p[0]);
                snaps.push_back({pid, p[1], ep.frames});
                if ((int)snaps.size() > g_args.snapshots) {
                    drop(snaps.front());
                    snaps.pop_front();
                }
            }
        }
        ensure_budget(policy, ep, iv, s, obs);
        int action;
        float logp;
        if (g_hdr->weights_version == 0) {
            action = int(splitmix64(rng) % N_ACTIONS);
            logp = -std::log(float(N_ACTIONS));
        } else {
            policy.logits(obs, logits);
            const double u = double(splitmix64(rng) >> 11) * (1.0 / 9007199254740992.0);
            if (g_args.shield > 0) apply_shield(obs, logits, g_args.shield, g_args.anti_trap, g_args.shield_margin);
            action = choose_action(logits, N_ACTIONS, u, g_hdr->greedy != 0, &logp);
        }
        Record &r = append();
        r.action = action;
        r.logp = logp;
        fill(r, ep, iv, s, obs);
        iv = Interval{};
        g_hdr->steps_left--;
        ep.decision++;

        const int graze0 = s.graze;
        std::uint8_t outcome = OUTCOME_NONE;
        for (int f = 0; f < g_args.decision_frames; f++) {
            const int prev_state = s.player_state;
            const float prev_deaths = s.deaths;
            s = session.step(frame_input(action, s, ep.frames));
            iv.frames++;
            ep.frames++;
            if ((s.player_state == 2 && prev_state != 2) || s.deaths > prev_deaths) {
                iv.miss = 1;
                outcome = OUTCOME_MISS;
                break;
            }
            if (s.stage_complete && !was_complete) {
                iv.cleared = 1;
                if (++stages_cleared >= (practice ? 1 : g_args.stages)) {
                    outcome = OUTCOME_CLEAR;
                    break;
                }
            }
            was_complete = s.stage_complete;
            if ((int)ep.frames >= g_args.max_frames) {
                outcome = OUTCOME_TIMEOUT;
                break;
            }
        }
        iv.graze = float(s.graze - graze0);
        iv.damage = boss_damage.take() * (th08::g_Spellcard.IsActive() ? g_args.spell_damage_scale : 1.0f);
        last_action = action;
        g_danger = build_observation(session, s, last_action, obs);
        if (outcome != OUTCOME_NONE) {
            Record &e = append();
            e.action = -1;
            e.done = 1;
            e.outcome = outcome;
            fill(e, ep, iv, s, obs);
            g_hdr->episodes++;
            if (outcome == OUTCOME_MISS && !snaps.empty()) {
                Snapshot wake = snaps.front();
                snaps.pop_front();
                for (auto &sn : snaps) drop(sn);
                const std::uint64_t seed = splitmix64(rng);
                if (write(wake.fd, &seed, sizeof seed) != sizeof seed) die("cannot wake snapshot");
                close(wake.fd);
                follow(wake.pid);
            }
            for (auto &sn : snaps) drop(sn);
            return;
        }
    }
}

void parse(int argc, char **argv) {
    for (int i = 1; i < argc; i++) {
        std::string k = argv[i];
        if (i + 1 >= argc) die(("missing value for " + k).c_str());
        const char *v = argv[++i];
        if (k == "--dat") g_args.dat = v;
        else if (k == "--shm") g_args.shm = v;
        else if (k == "--weights-dir") g_args.weights_dir = v;
        else if (k == "--fd-in") g_args.fd_in = std::atoi(v);
        else if (k == "--fd-out") g_args.fd_out = std::atoi(v);
        else if (k == "--capacity") g_args.capacity = std::atoi(v);
        else if (k == "--worker") g_args.worker = std::atoi(v);
        else if (k == "--seed") g_args.seed = std::strtoull(v, nullptr, 10);
        else if (k == "--difficulty") g_args.difficulty = std::atoi(v);
        else if (k == "--shot") g_args.shot = std::atoi(v);
        else if (k == "--stage") g_args.stage = std::atoi(v);
        else if (k == "--stages") g_args.stages = std::atoi(v);
        else if (k == "--decision-frames") g_args.decision_frames = std::atoi(v);
        else if (k == "--max-frames") g_args.max_frames = std::atoi(v);
        else if (k == "--rewinds") g_args.rewinds = std::atoi(v);
        else if (k == "--snapshot-every") g_args.snapshot_every = std::atoi(v);
        else if (k == "--snapshots") g_args.snapshots = std::atoi(v);
        else if (k == "--danger-scale") g_args.danger_scale = float(std::atof(v));
        else if (k == "--spell-damage-scale") g_args.spell_damage_scale = float(std::atof(v));
        else if (k == "--shield") g_args.shield = std::atoi(v);
        else if (k == "--anti-trap") g_args.anti_trap = std::atoi(v) != 0;
        else if (k == "--shield-margin") g_args.shield_margin = float(std::atof(v));
        else if (k == "--start-stages") {
            for (const char *c = v; *c;) {
                g_args.start_stages.push_back(std::atoi(c));
                while (*c && *c != ',') c++;
                if (*c == ',') c++;
            }
        }
        else die(("unknown option " + k).c_str());
    }
    if (g_args.dat.empty() || g_args.shm.empty() || g_args.fd_in < 0 || g_args.fd_out < 0 || g_args.capacity <= 0)
        die("--dat, --shm, --fd-in, --fd-out and --capacity are required");
}

}  // namespace

int main(int argc, char **argv) {
    parse(argc, argv);
    set_danger_scale(g_args.danger_scale);
    const size_t bytes = sizeof(ShmHeader) + size_t(g_args.capacity) * sizeof(Record);
    int fd = open(g_args.shm.c_str(), O_RDWR | O_CREAT, 0600);
    if (fd < 0 || ftruncate(fd, off_t(bytes))) die("cannot create shared memory file");
    void *p = mmap(nullptr, bytes, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    if (p == MAP_FAILED) die("cannot map shared memory file");
    close(fd);
    g_hdr = static_cast<ShmHeader *>(p);
    g_recs = reinterpret_cast<Record *>(g_hdr + 1);
    std::memset(g_hdr, 0, sizeof *g_hdr);
    g_hdr->magic = PROTO_MAGIC;
    g_hdr->version = PROTO_VERSION;
    g_hdr->capacity = std::uint32_t(g_args.capacity);
    g_hdr->obs_dim = OBS_DIM;
    send_msg(MSG_HELLO);

    for (std::uint32_t episode = 0;; episode++) {
        pid_t pid = fork();
        if (pid < 0) die("fork failed");
        if (pid == 0) {
            try {
                run_episode(episode);
            } catch (const std::exception &e) {
                std::fprintf(stderr, "[worker %d] episode %u failed: %s\n", g_args.worker, episode, e.what());
                if (!g_hdr->collecting) _exit(71);
                Record &r = append();
                r.action = -1;
                r.done = 1;
                r.outcome = OUTCOME_ERROR;
                r.episode = episode;
                g_hdr->episodes++;
            }
            std::fflush(stderr);
            _exit(0);
        }
        int status = 0;
        while (waitpid(pid, &status, 0) < 0 && errno == EINTR) {
        }
        if (WIFEXITED(status) && WEXITSTATUS(status) == kExitQuit) return 0;
        if (!WIFEXITED(status) || WEXITSTATUS(status) != 0) {
            std::fprintf(stderr, "[worker %d] episode %u process ended with status %#x\n", g_args.worker, episode,
                         status);
            if (!g_hdr->collecting) return 1;
            Record &r = append();
            r.action = -1;
            r.done = 1;
            r.outcome = OUTCOME_ERROR;
            r.episode = episode;
            g_hdr->episodes++;
        }
    }
}
