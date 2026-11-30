// Plays one episode with an exported policy and logs what happens: the
// diagnostic counterpart of the worker (same session setup, observation,
// action set and episode end).
// Usage: th08_play <th08.dat> <policy.bin> [--seed N] [--difficulty N] [--shot N] [--stage N]
//          [--stages N] [--decision-frames N] [--max-frames N] [--every N] [--sample]
//          [--replay-out FILE]   save the game's replay of a cleared episode
//          [--practice]          start --stage in practice mode (as the worker's --start-stages)
//          [--member STAGE=FILE] play STAGE with another policy (a per-stage bundle); repeatable
//          [--probe-damage N]    at the first boss frame, measure the boss life fixed inputs take in N frames
//          [--temperature T]     with --sample: sample from softmax(logits / T)
//          [--trace FRAME]       from FRAME on, print every decision: action probabilities and nearest bullets
#include "obs.hpp"
#include "policy.hpp"
#include "protocol.hpp"

#include "EnemyManager.hpp"
#include "GameManager.hpp"
#include "ItemManager.hpp"
#include "ReplayManager.hpp"
#include "Spellcard.hpp"

#include <sys/wait.h>
#include <unistd.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <utility>
#include <vector>

using namespace th08rl;

int main(int argc, char **argv) {
    if (argc < 3) {
        std::fprintf(stderr, "usage: %s <th08.dat> <policy.bin> [options]\n", argv[0]);
        return 2;
    }
    th08::headless::Config cfg;
    cfg.dat_path = argv[1];
    cfg.story = true;
    cfg.shot = 2;
    int stages = 1, decision_frames = 2, max_frames = 30000, every = 300;
    bool sample = false;
    std::string replay_out;
    std::vector<std::pair<int, std::string>> member_files;
    int probe_damage = 0, trace_from = -1;
    double temperature = 1.0;
    for (int i = 3; i < argc; i++) {
        std::string k = argv[i];
        if (k == "--sample") { sample = true; continue; }
        if (k == "--practice") { cfg.story = false; continue; }
        if (k == "--probe-damage" && i + 1 < argc) { probe_damage = std::atoi(argv[++i]); continue; }
        if (k == "--temperature" && i + 1 < argc) { temperature = std::atof(argv[++i]); continue; }
        if (k == "--member" && i + 1 < argc) {
            std::string m = argv[++i];
            size_t eq = m.find('=');
            if (eq == std::string::npos) return 2;
            member_files.push_back({std::atoi(m.substr(0, eq).c_str()), m.substr(eq + 1)});
            continue;
        }
        if (k == "--replay-out" && i + 1 < argc) { replay_out = argv[++i]; continue; }
        if (i + 1 >= argc) return 2;
        int v = std::atoi(argv[++i]);
        if (k == "--seed") cfg.seed = std::uint16_t(v);
        else if (k == "--difficulty") cfg.difficulty = v;
        else if (k == "--shot") cfg.shot = v;
        else if (k == "--stage") cfg.stage = v;
        else if (k == "--stages") stages = v;
        else if (k == "--decision-frames") decision_frames = v;
        else if (k == "--max-frames") max_frames = v;
        else if (k == "--every") every = v;
        else if (k == "--trace") trace_from = v;
        else return 2;
    }
    Policy policy;
    std::string err = policy.load(argv[2], OBS_DIM, N_ACTIONS);
    if (!err.empty()) {
        std::fprintf(stderr, "%s\n", err.c_str());
        return 1;
    }
    Policy members[9];
    bool has_member[9] = {};
    for (const auto &m : member_files) {
        if (m.first < 0 || m.first > 8) return 2;
        err = members[m.first].load(m.second, OBS_DIM, N_ACTIONS);
        if (!err.empty()) {
            std::fprintf(stderr, "%s\n", err.c_str());
            return 1;
        }
        has_member[m.first] = true;
    }
    th08::headless::Session session(cfg);
    static float obs[OBS_DIM], logits[N_ACTIONS];
    auto s = session.state();
    int last = -1, cleared = 0, frames = 0;
    long decisions = 0, focused = 0, still = 0;
    bool was_complete = s.stage_complete;
    std::uint64_t rng = 0x1234567ull + cfg.seed;
    build_observation(session, s, last, obs);
    float danger = 0;
    auto log = [&](const char *what) {
        const th08::Enemy *b = th08::g_EnemyManager.bosses[0];
        // Nearest hazards by hitbox gap: bullets and enemy bodies.
        float bullet_gap = 1e9f, body_gap = 1e9f;
        for (const auto &bl : session.bullets())
            bullet_gap = std::min(bullet_gap, std::max(std::fabs(bl.x - s.x) - bl.full_width / 2 - s.hurt_half_x,
                                                       std::fabs(bl.y - s.y) - bl.full_height / 2 - s.hurt_half_y));
        for (const auto &r : session.lethal_regions()) {
            const auto &q = r.bounds;
            body_gap = std::min(body_gap, std::max(std::fabs((q.left + q.right) / 2 - s.x) - (q.right - q.left) / 2 -
                                                       s.hurt_half_x,
                                                   std::fabs((q.top + q.bottom) / 2 - s.y) - (q.bottom - q.top) / 2 -
                                                       s.hurt_half_y));
        }
        std::printf("%6d %-8s danger %.2f bullet_gap %.0f body_gap %.0f bodies %zu ", frames, what, danger, bullet_gap,
                    body_gap, session.lethal_regions().size());
        std::printf("power %.0f stage %d pos (%5.1f, %5.1f) state %d bullets %4d spell %d (%s) boss %s life %d/%d"
                    " dialogue %d score %u\n",
                    th08::g_GameManager.globals ? th08::g_GameManager.globals->playerPower : 0.0f, s.stage, s.x, s.y, s.player_state, s.bullets, s.spell, s.spell_active ? "on" : "off",
                    b ? "yes" : "no", b ? b->life : 0, b ? b->maxLife : 0, s.dialogue_present, s.score);
    };
    for (;;) {
        const th08::Enemy *probe_boss = th08::g_EnemyManager.bosses[0];
        if (probe_damage && probe_boss && (probe_boss->flags1 & 1) && !s.dialogue_present && s.player_state == 0) {
            // Diagnostic: fixed inputs from this state, each in a forked copy.
            static const char *names[4] = {"focused, still", "unfocused, still", "focused, under boss",
                                           "unfocused, under boss"};
            std::printf("probe at frame %d: boss life %d/%d at x %.0f, player at (%.0f, %.0f)\n", frames,
                        probe_boss->life, probe_boss->maxLife, probe_boss->position.x, s.x, s.y);
            std::fflush(stdout);
            for (int mode = 0; mode < 4; mode++) {
                pid_t pid = fork();
                if (pid == 0) {
                    const int life0 = probe_boss->life;
                    long lost = 0;
                    int prev = life0, f = 0;
                    for (; f < probe_damage; f++) {
                        std::uint16_t in = 0x01 | ((mode & 1) ? 0 : 0x04);
                        const th08::Enemy *b = th08::g_EnemyManager.bosses[0];
                        if (mode >= 2 && b) in |= b->position.x < s.x - 4 ? 0x40 : b->position.x > s.x + 4 ? 0x80 : 0;
                        s = session.step(in);
                        b = th08::g_EnemyManager.bosses[0];
                        const int now = b ? b->life : 0;
                        if (now < prev) lost += prev - now;
                        prev = now;
                        if (s.player_state == 2) break;
                    }
                    std::printf("  %-22s boss life lost %6ld in %d frames (%.2f per frame)%s\n", names[mode], lost, f,
                                f ? double(lost) / f : 0.0, f < probe_damage ? ", player hit" : "");
                    std::fflush(stdout);
                    _exit(0);
                }
                int st;
                waitpid(pid, &st, 0);
            }
            return 0;
        }
        const Policy &active = s.stage >= 0 && s.stage <= 8 && has_member[s.stage] ? members[s.stage] : policy;
        active.logits(obs, logits);
        if (temperature != 1.0)
            for (int i = 0; i < N_ACTIONS; i++) logits[i] = float(logits[i] / temperature);
        rng = rng * 6364136223846793005ull + 1442695040888963407ull;
        float logp;
        int a = choose_action(logits, N_ACTIONS, double(rng >> 11) * (1.0 / 9007199254740992.0), !sample, &logp);
        if (trace_from >= 0 && frames >= trace_from) {
            // Action probabilities (at the temperature in use) and the nearest bullets.
            static const char *dirs[N_DIRECTIONS] = {"-", "U", "D", "L", "R", "UL", "UR", "DL", "DR"};
            float mx = logits[0], z = 0, p[N_ACTIONS];
            for (int i = 1; i < N_ACTIONS; i++) mx = std::max(mx, logits[i]);
            for (int i = 0; i < N_ACTIONS; i++) z += p[i] = std::exp(logits[i] - mx);
            std::vector<std::pair<float, int>> top;
            for (int i = 0; i < N_ACTIONS; i++) top.push_back({-p[i] / z, i});
            std::sort(top.begin(), top.end());
            std::printf("T %6d pos (%5.1f, %5.1f) act %s%s |", frames, s.x, s.y, dirs[a % N_DIRECTIONS],
                        a >= N_DIRECTIONS ? "f" : "");
            for (int j = 0; j < 4; j++)
                std::printf(" %s%s %.2f", dirs[top[j].second % N_DIRECTIONS], top[j].second >= N_DIRECTIONS ? "f" : "",
                            -top[j].first);
            std::vector<std::pair<float, int>> near;
            const auto &bl = session.bullets();
            for (int i = 0; i < (int)bl.size(); i++)
                near.push_back({std::max(std::fabs(bl[i].x - s.x) - bl[i].full_width / 2 - s.hurt_half_x,
                                         std::fabs(bl[i].y - s.y) - bl[i].full_height / 2 - s.hurt_half_y), i});
            std::sort(near.begin(), near.end());
            std::printf(" |");
            for (int j = 0; j < (int)near.size() && j < 3; j++) {
                const auto &b = bl[near[j].second];
                std::printf(" gap %5.1f d (%+6.1f, %+6.1f) v (%+5.2f, %+5.2f) s%u", near[j].first, b.x - s.x, b.y - s.y,
                            b.vx, b.vy, b.state);
            }
            {
                const float *c = obs + OBS_DIM - N_ACTIONS * OBS_CLEARANCE_FEATURES;
                int safest = 0;
                for (int i = 1; i < N_ACTIONS; i++)
                    if (c[i * OBS_CLEARANCE_FEATURES + 2] < c[safest * OBS_CLEARANCE_FEATURES + 2] ||
                        (c[i * OBS_CLEARANCE_FEATURES + 2] == c[safest * OBS_CLEARANCE_FEATURES + 2] &&
                         c[i * OBS_CLEARANCE_FEATURES + 1] > c[safest * OBS_CLEARANCE_FEATURES + 1]))
                        safest = i;
                std::printf(" | clear %s%s %.2f %.2f %.2f, safest %s%s %.2f %.2f %.2f", dirs[a % N_DIRECTIONS],
                            a >= N_DIRECTIONS ? "f" : "", c[a * 3], c[a * 3 + 1], c[a * 3 + 2],
                            dirs[safest % N_DIRECTIONS], safest >= N_DIRECTIONS ? "f" : "", c[safest * 3],
                            c[safest * 3 + 1], c[safest * 3 + 2]);
            }
            if (const th08::Enemy *bb = th08::g_EnemyManager.bosses[0])
                std::printf(" | boss dx %+6.1f", bb->position.x - s.x);
            float best = 1e9f, ix = 0, iy = 0;
            int n_items = 0;
            for (const th08::Item *it = th08::g_ItemManager.itemListHead.next; it; it = it->next, n_items++) {
                const float dx = it->currentPosition.x - s.x, dy = it->currentPosition.y - s.y;
                if (dx * dx + dy * dy < best) best = dx * dx + dy * dy, ix = dx, iy = dy;
            }
            if (n_items) std::printf(" | items %d nearest (%+6.1f, %+6.1f)", n_items, ix, iy);
            std::printf("\n");
        }
        decisions++;
        focused += a >= N_DIRECTIONS;
        still += a % N_DIRECTIONS == 0;
        const char *end = nullptr;
        for (int f = 0; f < decision_frames && !end; f++) {
            int prev = s.player_state;
            s = session.step(frame_input(a, s, std::uint32_t(frames)));
            frames++;
            if (frames % every == 0) log("");
            if (s.player_state == 2 && prev != 2) end = "MISS";
            if (s.stage_complete && !was_complete) {
                log("clear");
                if (++cleared >= stages) end = "CLEAR";
            }
            was_complete = s.stage_complete;
            if (frames >= max_frames) end = "TIMEOUT";
        }
        last = a;
        if (end) {
            log(end);
            if (std::strcmp(end, "MISS") == 0) {
                // The hazards nearest the player at the miss.
                std::vector<std::pair<float, int>> near;
                const auto &bl = session.bullets();
                for (int i = 0; i < (int)bl.size(); i++)
                    near.push_back({std::max(std::fabs(bl[i].x - s.x) - bl[i].full_width / 2,
                                             std::fabs(bl[i].y - s.y) - bl[i].full_height / 2), i});
                std::sort(near.begin(), near.end());
                for (int j = 0; j < (int)near.size() && j < 6; j++) {
                    const auto &b = bl[near[j].second];
                    std::printf("  bullet gap %5.1f at (%+6.1f, %+6.1f) v (%+5.2f, %+5.2f) size %4.1f x %4.1f state %u\n",
                                near[j].first, b.x - s.x, b.y - s.y, b.vx, b.vy, b.full_width, b.full_height, b.state);
                }
                for (const auto &l : session.lasers())
                    std::printf("  laser at (%+6.1f, %+6.1f) angle %.2f width %.1f state %u\n", l.origin_x - s.x,
                                l.origin_y - s.y, l.angle, l.width, l.state);
            }
            std::printf("actions: %ld decisions, %.1f%% focused, %.1f%% no movement\n", decisions,
                        100.0 * focused / decisions, 100.0 * still / decisions);
            if (!replay_out.empty() && std::strcmp(end, "CLEAR") == 0) {
                // SaveReplay frees and mutates the recorder: run it in a child.
                pid_t pid = fork();
                if (pid == 0) {
                    th08::ReplayManager::SaveReplay(replay_out.c_str(), "TH08RL  ");
                    _exit(0);
                }
                int status = 0;
                waitpid(pid, &status, 0);
                std::printf("replay %s: %s\n", replay_out.c_str(),
                            WIFEXITED(status) && WEXITSTATUS(status) == 0 ? "saved" : "failed");
            }
            return 0;
        }
        danger = build_observation(session, s, last, obs);
    }
}
