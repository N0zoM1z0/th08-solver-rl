// Extracts demonstrations from a replay: plays it back naturally in the
// headless session and records, at every decision point, the observation the
// worker would build and the player's input mapped to the action set.
//
// Decision points are every --decision-frames frames of normal play: frames
// with dialogue or with the player not alive are skipped, and so are the
// decisions in the --drop-before-miss frames before each miss (the input that
// led to a hit is not worth imitating). The previous-action entry of the
// observation is the previous recorded action, as in the worker.
//
// Output: header {magic "T08D", version 1, count, obs_dim}, then
// float obs[count][obs_dim], uint8 action[count], int8 stage[count].
// Usage: th08_extract <th08.dat> <replay.rpy> <out.bin> [--decision-frames N] [--drop-before-miss N]
#include "obs.hpp"
#include "protocol.hpp"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <exception>
#include <string>
#include <vector>

using namespace th08rl;

namespace {

// Input bits to an action: directions (opposite keys cancel) x focus.
int input_action(std::uint16_t input) {
    const int up = !!(input & 0x10), down = !!(input & 0x20), left = !!(input & 0x40), right = !!(input & 0x80);
    const int v = up == down ? 0 : up ? -1 : 1;  // -1 up, +1 down
    const int h = left == right ? 0 : left ? -1 : 1;
    // none, up, down, left, right, up-left, up-right, down-left, down-right
    int dir = 0;
    if (v == -1 && h == 0) dir = 1;
    else if (v == 1 && h == 0) dir = 2;
    else if (v == 0 && h == -1) dir = 3;
    else if (v == 0 && h == 1) dir = 4;
    else if (v == -1 && h == -1) dir = 5;
    else if (v == -1 && h == 1) dir = 6;
    else if (v == 1 && h == -1) dir = 7;
    else if (v == 1 && h == 1) dir = 8;
    return dir + ((input & 0x04) ? N_DIRECTIONS : 0);
}

struct Sample {
    std::vector<float> obs;
    std::uint8_t action;
    std::int8_t stage;
    std::uint64_t frame;
};

}  // namespace

int main(int argc, char **argv) {
    if (argc < 4) {
        std::fprintf(stderr, "usage: %s <th08.dat> <replay.rpy> <out.bin> [options]\n", argv[0]);
        return 2;
    }
    int decision_frames = 2, drop_before_miss = 60;
    for (int i = 4; i + 1 < argc; i += 2) {
        std::string k = argv[i];
        if (k == "--decision-frames") decision_frames = std::atoi(argv[i + 1]);
        else if (k == "--drop-before-miss") drop_before_miss = std::atoi(argv[i + 1]);
        else return 2;
    }
    th08::headless::Config cfg;
    cfg.dat_path = argv[1];
    cfg.replay = argv[2];
    std::vector<Sample> kept;
    std::deque<Sample> recent;  // samples still within drop_before_miss of the present
    long misses = 0, frames = 0, skipped = 0;
    std::string end = "limit";
    try {
        th08::headless::Session session(cfg);
        auto s = session.state();
        int last_action = -1;
        std::vector<float> obs(OBS_DIM);
        for (std::uint64_t f = 0; f < 2000000; f++) {
            const bool decide = f % decision_frames == 0 && s.player_state == 0 && !s.dialogue_present;
            if (decide) build_observation(session, s, last_action, obs.data());
            const int prev_state = s.player_state;
            s = session.step(0);
            frames++;
            if (decide) {
                // Playback writes the recorded input to g_GuiMessageInputCurrent (State::latched_input).
                Sample smp{obs, std::uint8_t(input_action(s.latched_input)), std::int8_t(s.stage), f};
                last_action = smp.action;
                recent.push_back(std::move(smp));
            } else if (f % decision_frames == 0) {
                skipped++;
            }
            if (s.player_state == 2 && prev_state != 2) {
                misses++;
                while (!recent.empty() && recent.back().frame + drop_before_miss > f) recent.pop_back();
            }
            while (!recent.empty() && recent.front().frame + drop_before_miss <= f) {
                kept.push_back(std::move(recent.front()));
                recent.pop_front();
            }
            if (s.stage >= 6 && s.stage <= 8 && s.stage_complete) {
                end = "final clear";
                break;
            }
        }
    } catch (const std::exception &e) {
        end = e.what();  // playback ran to its end
    }
    for (auto &smp : recent) kept.push_back(std::move(smp));
    FILE *out = std::fopen(argv[3], "wb");
    if (!out) return 1;
    const std::uint32_t header[4] = {0x44383054u, 1, std::uint32_t(kept.size()), OBS_DIM};
    std::fwrite(header, sizeof header, 1, out);
    for (const auto &smp : kept) std::fwrite(smp.obs.data(), sizeof(float), OBS_DIM, out);
    for (const auto &smp : kept) std::fwrite(&smp.action, 1, 1, out);
    for (const auto &smp : kept) std::fwrite(&smp.stage, 1, 1, out);
    std::fclose(out);
    std::printf("{\"replay\": \"%s\", \"frames\": %ld, \"samples\": %zu, \"skipped_decisions\": %ld, \"misses\": %ld, "
                "\"end\": \"%s\"}\n",
                argv[2], frames, kept.size(), skipped, misses, end.c_str());
    return 0;
}
