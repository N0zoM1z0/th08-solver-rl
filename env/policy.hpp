// Policy network evaluated inside the environment worker, exported by the
// trainer (th08rl/model.py). Format 1:
//
//   header (PolicyHeader), then for each hidden layer W[in][out] and b[out],
//   then the action head W[hidden][n_actions] and b[n_actions] (float32).
//   h = relu(W h + b) per hidden layer; logits = W_pi h + b_pi.
//
// Matrices are input-major so the forward pass is a series of independent
// axpy updates that the compiler vectorizes.
#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace th08rl {

constexpr std::uint32_t kPolicyMagic = 0x50383054u;  // "T08P"
constexpr std::uint32_t kPolicyFormat = 1;
constexpr int kPolicyMaxWidth = 2048;

struct PolicyHeader {
    std::uint32_t magic, format, version, obs_dim, n_actions, n_layers, hidden, reserved;
};

class Policy {
  public:
    // Returns an empty string on success, otherwise the problem.
    std::string load(const std::string &path, int obs_dim, int n_actions);
    std::uint32_t version() const { return version_; }
    bool loaded() const { return !blob_.empty(); }
    void logits(const float *obs, float *out) const;

  private:
    std::uint32_t version_ = 0;
    int obs_dim_ = 0, n_actions_ = 0, n_layers_ = 0, hidden_ = 0;
    std::vector<float> blob_;
    std::vector<const float *> w_, b_;
    const float *w_pi_ = nullptr, *b_pi_ = nullptr;
};

// Sample from softmax(logits) with uniform u in [0,1), or take the argmax when
// greedy. Returns the action and stores its log-probability.
int choose_action(const float *logits, int n, double u, bool greedy, float *logp);

}  // namespace th08rl
