// Plays one episode with an exported policy and logs what happens: the
// diagnostic counterpart of the worker (same session setup, observation,
// action set and episode end).
// Usage: th08_play <th08.dat> <policy.bin> [--seed N] [--difficulty N] [--shot N] [--stage N]
//          [--stages N] [--decision-frames N] [--max-frames N] [--every N] [--sample]
//          [--replay-out FILE]   save the game's replay of a cleared episode
//          [--practice]          start --stage in practice mode (as the worker's --start-stages)
//          [--member STAGE=FILE[,FILE...]] play STAGE with another policy (a per-stage bundle); repeatable;
//                                several files: an ensemble averaging their logits
//          [--probe-damage N]    at the first boss frame, measure the boss life fixed inputs take in N frames
//          [--temperature T]     with --sample: sample from softmax(logits / T)
//          [--trace FRAME]       from FRAME on, print every decision: action probabilities and nearest bullets
//          [--rewinds N]         after a miss, continue from a snapshot ~720 frames earlier (as the worker
//                                does in training), up to N times; each miss is logged
//          [--shield K]          (evaluation only, not RL) before sampling, rule out actions whose clearance
//                                predicts contact within K frames when another action has none within K
//          [--anti-trap]         with --shield: also rule out actions without escapes (OBS_ESCAPE) when others have some
//          [--shield-margin PX]  with --shield: then also those passing closer than PX px within 8 frames
//          [--forecast-check]    at the end, the error of bullet positions forecast 8 frames ahead by a
//                                straight line and by the clearance's turning model (obs.cpp)
#include "obs.hpp"
#include "policy.hpp"
#include "protocol.hpp"

#include "EnemyManager.hpp"
#include "GameManager.hpp"
#include "ItemManager.hpp"
#include "ReplayManager.hpp"
#include "Spellcard.hpp"

#include <signal.h>
#include <sys/wait.h>
#include <unistd.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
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
    int probe_damage = 0, trace_from = -1, rewinds_left = 0, shield = 0;
    long shielded = 0;
    // Snapshots for --rewinds: forked copies blocked on a pipe, every 240 frames, the last 3.
    struct Snap { pid_t pid; int fd; };
    std::vector<Snap> snaps;
    bool snapshot_now = false;
    bool forecast_check = false, anti_trap = false;
    float shield_margin = 0;
    int dumped_stage = -1;
    // Forecast check: per pool slot, the bullet's last state and how long it
    // has been followed; forecasts are due 8 frames after they were made.
    struct Seen { float x, y, vx, vy, ang, ds; int frame, since, measured; };
    struct Due { int slot, frame, since; float lx, ly, tx, ty; bool turning; };
    std::vector<Seen> seen;
    std::vector<Due> due;
    double err_lin = 0, err_turn = 0, err_lin_t = 0, err_turn_t = 0;
    long n_err = 0, n_err_t = 0;
    double temperature = 1.0;
    for (int i = 3; i < argc; i++) {
        std::string k = argv[i];
        if (k == "--sample") { sample = true; continue; }
        if (k == "--forecast-check") { forecast_check = true; continue; }
        if (k == "--anti-trap") { anti_trap = true; continue; }
        if (k == "--shield-margin" && i + 1 < argc) { shield_margin = float(std::atof(argv[++i])); continue; }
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
        else if (k == "--rewinds") rewinds_left = v;
        else if (k == "--shield") shield = v;
        else return 2;
    }
    Policy policy;
    std::string err = policy.load(argv[2], OBS_DIM, N_ACTIONS);
    if (!err.empty()) {
        std::fprintf(stderr, "%s\n", err.c_str());
        return 1;
    }
    // A member may be an ensemble: comma-separated files whose logits are averaged.
    std::vector<std::unique_ptr<Policy>> members[9];
    bool has_member[9] = {};
    for (const auto &m : member_files) {
        if (m.first < 0 || m.first > 8) return 2;
        for (size_t start = 0;;) {
            const size_t comma = m.second.find(',', start);
            members[m.first].push_back(std::make_unique<Policy>());
            err = members[m.first].back()->load(
                m.second.substr(start, comma == std::string::npos ? std::string::npos : comma - start), OBS_DIM,
                N_ACTIONS);
            if (!err.empty()) {
                std::fprintf(stderr, "%s\n", err.c_str());
                return 1;
            }
            if (comma == std::string::npos) break;
            start = comma + 1;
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
                    " dialogue %d score %u lives %.0f bombs %.0f\n",
                    th08::g_GameManager.globals ? th08::g_GameManager.globals->playerPower : 0.0f, s.stage, s.x, s.y, s.player_state, s.bullets, s.spell, s.spell_active ? "on" : "off",
                    b ? "yes" : "no", b ? b->life : 0, b ? b->maxLife : 0, s.dialogue_present, s.score, s.lives,
                    th08::g_GameManager.globals ? float(th08::g_GameManager.globals->bombsRemaining) : 0.0f);
    };
    for (;;) {
        if (rewinds_left > 0 && (frames % 240 == 0 || snapshot_now)) {
            snapshot_now = false;
            int p[2];
            if (pipe(p) == 0) {
                std::fflush(stdout);
                pid_t pid = fork();
                if (pid == 0) {
                    close(p[1]);
                    for (auto &sn : snaps) close(sn.fd);
                    snaps.clear();
                    std::uint64_t seed;
                    if (read(p[0], &seed, sizeof seed) != sizeof seed) _exit(0);
                    close(p[0]);
                    rng = seed;
                    rewinds_left--;
                    snapshot_now = true;  // keep the resume point, as the worker does
                    std::printf("%6d rewind   %d left\n", frames, rewinds_left);
                } else if (pid > 0) {
                    close(p[0]);
                    snaps.push_back({pid, p[1]});
                    if (snaps.size() > 3) {
                        kill(snaps.front().pid, SIGKILL);
                        close(snaps.front().fd);
                        waitpid(snaps.front().pid, nullptr, 0);
                        snaps.erase(snaps.begin());
                    }
                }
            }
        }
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
        if (s.stage >= 0 && s.stage <= 8 && has_member[s.stage]) {
            const auto &ens = members[s.stage];
            ens[0]->logits(obs, logits);
            if (ens.size() > 1) {
                float more[N_ACTIONS];
                for (size_t k = 1; k < ens.size(); k++) {
                    ens[k]->logits(obs, more);
                    for (int i = 0; i < N_ACTIONS; i++) logits[i] += more[i];
                }
                for (int i = 0; i < N_ACTIONS; i++) logits[i] /= float(ens.size());
            }
        } else {
            policy.logits(obs, logits);
        }
        if (temperature != 1.0)
            for (int i = 0; i < N_ACTIONS; i++) logits[i] = float(logits[i] / temperature);
        if (shield > 0) shielded += apply_shield(obs, logits, shield, anti_trap, shield_margin);  // a safety rule
        rng = rng * 6364136223846793005ull + 1442695040888963407ull;
        float logp;
        int a = choose_action(logits, N_ACTIONS, double(rng >> 11) * (1.0 / 9007199254740992.0), !sample, &logp);
        if (trace_from >= 0 && frames >= trace_from && std::getenv("TH08_TRACE_LASERS")) {
            for (const auto &l : session.lasers())
                std::printf("L %6ld slot %d state %u timer %d angle %.4f d %+.4f origin (%.1f, %.1f) d (%+.2f, %+.2f) "
                            "seen %d offsets %.1f-%.1f width %.1f\n", frames, l.slot, l.state, l.timer, l.angle,
                            l.angle_delta, l.origin_x, l.origin_y, l.origin_delta_x, l.origin_delta_y,
                            int(l.motion_observed), l.start_offset, l.end_offset, l.width);
        }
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
                const float *c = obs + OBS_CLEARANCE_OFFSET;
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
            if (forecast_check) {
                constexpr int H = 8;
                for (const auto &b : session.bullets()) {
                    if (b.slot < 0) continue;
                    if ((int)seen.size() <= b.slot) seen.resize(b.slot + 1, Seen{0, 0, 0, 0, 0, 0, -10, -10, -10});
                    Seen &sv = seen[b.slot];
                    const bool cont = sv.frame == frames - 1 && std::fabs(b.x - sv.x - b.vx) < 1.5f &&
                                      std::fabs(b.y - sv.y - b.vy) < 1.5f;
                    float c = 1, sn = 0, ds = 0, ang = 0, dsp = 0;
                    int measured = -10;
                    if (cont) {
                        const float s0 = std::hypot(sv.vx, sv.vy), s1 = std::hypot(b.vx, b.vy);
                        if (s0 > 0.05f && s1 > 0.05f) {
                            ang = std::atan2(sv.vx * b.vy - sv.vy * b.vx, sv.vx * b.vx + sv.vy * b.vy);
                            dsp = s1 - s0;
                            measured = frames;
                            if (sv.measured == frames - 1 && std::fabs(ang - sv.ang) < 0.02f &&
                                std::fabs(dsp - sv.ds) < 0.05f) {
                                const float a = std::max(-0.15f, std::min(0.15f, ang));
                                c = std::cos(a), sn = std::sin(a);
                                ds = std::max(-0.2f, std::min(0.2f, dsp));
                            }
                        }
                    }
                    const int since = cont ? sv.since : frames;
                    sv = {b.x, b.y, b.vx, b.vy, ang, dsp, frames, since, measured};
                    if (b.state != 1) continue;
                    float x = b.x, y = b.y, vx = b.vx, vy = b.vy, sp = std::hypot(vx, vy);
                    for (int t = 0; t < H; t++) {
                        const float rx = vx * c - vy * sn, ry = vx * sn + vy * c, now = std::hypot(rx, ry);
                        sp = std::max(0.0f, sp + ds);
                        vx = now > 1e-6f ? rx * sp / now : 0;
                        vy = now > 1e-6f ? ry * sp / now : 0;
                        x += vx, y += vy;
                    }
                    due.push_back({b.slot, frames + H, since, b.x + H * b.vx, b.y + H * b.vy, x, y,
                                   std::fabs(sn) > 0.005f || std::fabs(ds) > 0.005f});
                }
                std::vector<Due> keep;
                for (const auto &d : due) {
                    if (d.frame > frames) { keep.push_back(d); continue; }
                    const Seen &sv = seen[d.slot];
                    if (sv.frame != frames || sv.since != d.since) continue;  // gone or another bullet
                    const double el = std::hypot(sv.x - d.lx, sv.y - d.ly), et = std::hypot(sv.x - d.tx, sv.y - d.ty);
                    err_lin += el, err_turn += et, n_err++;
                    if (d.turning) err_lin_t += el, err_turn_t += et, n_err_t++;
                }
                due.swap(keep);
            }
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
                    std::printf("  laser at (%+6.1f, %+6.1f) angle %.2f (%+.4f/frame) origin moving (%+.2f, %+.2f) "
                                "width %.1f state %u slot %d offsets %.1f-%.1f length %.1f speed %.2f timer %d\n",
                                l.origin_x - s.x, l.origin_y - s.y, l.angle, l.angle_delta, l.origin_delta_x,
                                l.origin_delta_y, l.width, l.state, l.slot, l.start_offset, l.end_offset,
                                l.start_length, l.speed, l.timer);
                // What the native collision test hit.
                const auto hit = session.collision();
                static const char *kinds[] = {"none", "bullet", "lethal region", "laser"};
                std::printf("  hit by %s (frame %llu): hazard [%.1f, %.1f]-[%.1f, %.1f] player [%.1f, %.1f]-[%.1f, %.1f]",
                            kinds[int(hit.kind)], (unsigned long long)hit.frame, hit.hazard.left, hit.hazard.top,
                            hit.hazard.right, hit.hazard.bottom, hit.player.left, hit.player.top, hit.player.right,
                            hit.player.bottom);
                if (hit.kind == th08::headless::CollisionKind::Bullet) std::printf(" bullet slot %d", hit.bullet_slot);
                if (hit.kind == th08::headless::CollisionKind::Laser)
                    std::printf(" laser slot %d call %d centre (%.1f, %.1f) size %.1f x %.1f origin (%+.1f, %+.1f) "
                                "angle %.3f", hit.laser_slot, hit.laser_hitbox_call, hit.laser_center_x,
                                hit.laser_center_y, hit.laser_full_width, hit.laser_full_height,
                                hit.laser_origin_x - s.x, hit.laser_origin_y - s.y, hit.laser_angle);
                std::printf("\n");
            }
            if (std::strcmp(end, "MISS") == 0 && rewinds_left > 0 && !snaps.empty()) {
                Snap wake = snaps.front();
                snaps.erase(snaps.begin());
                for (auto &sn : snaps) {
                    kill(sn.pid, SIGKILL);
                    close(sn.fd);
                    waitpid(sn.pid, nullptr, 0);
                }
                std::fflush(stdout);
                const std::uint64_t seed = rng * 6364136223846793005ull + 99991;
                if (write(wake.fd, &seed, sizeof seed) != sizeof seed) return 1;
                close(wake.fd);
                int st = 0;
                waitpid(wake.pid, &st, 0);
                return WIFEXITED(st) ? WEXITSTATUS(st) : 1;
            }
            for (auto &sn : snaps) {
                kill(sn.pid, SIGKILL);
                close(sn.fd);
                waitpid(sn.pid, nullptr, 0);
            }
            snaps.clear();
            std::printf("actions: %ld decisions, %.1f%% focused, %.1f%% no movement\n", decisions,
                        100.0 * focused / decisions, 100.0 * still / decisions);
            if (shield > 0) std::printf("shield: masked actions at %ld decisions\n", shielded);
            if (forecast_check)
                std::printf("forecast 8 frames: %ld bullets, mean error straight %.2f px, turning %.2f px; "
                            "%ld changing velocity: straight %.2f px, turning %.2f px\n",
                            n_err, err_lin / std::max(n_err, 1L), err_turn / std::max(n_err, 1L), n_err_t,
                            err_lin_t / std::max(n_err_t, 1L), err_turn_t / std::max(n_err_t, 1L));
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
        if (std::getenv("TH08_DUMP_SCALARS") && s.stage != dumped_stage && s.player_state == 0 && !s.dialogue_present) {
            // Debug: the scalar observation entries at the first live frame of each stage.
            dumped_stage = s.stage;
            std::printf("scalars stage %d frame %d:", s.stage, frames);
            for (int i = 0; i < OBS_SCALARS; i++) std::printf(" %.3f", obs[i]);
            std::printf("\n");
        }
    }
}
