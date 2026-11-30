// Smoke test of the headless game: a story run from Stage 1 with the given
// difficulty, shot and seed, holding Shoot and nothing else, until the first
// miss or a frame limit. Reports frame rate and object counts.
// Usage: th08_smoke <th08.dat> [difficulty] [shot] [seed] [frames]
#include "modern/headless/session.hpp"
#include <chrono>
#include <cstdio>
#include <cstdlib>

int main(int argc, char **argv) {
    if (argc < 2) {
        std::fprintf(stderr, "usage: %s <th08.dat> [difficulty] [shot] [seed] [frames]\n", argv[0]);
        return 2;
    }
    th08::headless::Config cfg;
    cfg.dat_path = argv[1];
    cfg.story = true;
    cfg.stage = 0;
    cfg.difficulty = argc > 2 ? std::atoi(argv[2]) : 0;
    cfg.shot = argc > 3 ? std::atoi(argv[3]) : 2;
    cfg.seed = argc > 4 ? std::uint16_t(std::atoi(argv[4])) : 1;
    long limit = argc > 5 ? std::atol(argv[5]) : 20000;
    auto t0 = std::chrono::steady_clock::now();
    th08::headless::Session session(cfg);
    auto t1 = std::chrono::steady_clock::now();
    auto s = session.state();
    std::printf("setup %.3f s: stage %d, lives %.0f, hurtbox half %.2f x %.2f, at (%.1f, %.1f)\n",
                std::chrono::duration<double>(t1 - t0).count(), s.stage, s.lives, s.hurt_half_x, s.hurt_half_y, s.x, s.y);
    float deaths = s.deaths;
    int max_bullets = 0;
    long n = 0;
    for (; n < limit; n++) {
        s = session.step(1);  // TH_BUTTON_SHOOT
        if (s.bullets > max_bullets) max_bullets = s.bullets;
        if (s.deaths != deaths) {
            std::printf("first miss at frame %ld (gameplay updates %llu)\n", n, (unsigned long long)s.calculation_updates);
            break;
        }
    }
    auto t2 = std::chrono::steady_clock::now();
    double dt = std::chrono::duration<double>(t2 - t1).count();
    std::printf("%ld frames in %.3f s: %.0f frames/s; max bullets %d, stage %d, score %u\n", n, dt, n / dt, max_bullets,
                s.stage, s.score);
    return 0;
}
