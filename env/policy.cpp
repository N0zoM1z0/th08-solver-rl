// Policy forward pass for the environment worker; see policy.hpp.
#include "policy.hpp"

#include <cmath>
#include <cstdio>
#include <cstring>

namespace th08rl {
namespace {

// y[out] = b + x[in] . W[in][out]
void dense(const float *x, int in, const float *w, const float *b, int out, float *y) {
    std::memcpy(y, b, out * sizeof(float));
    for (int i = 0; i < in; i++) {
        const float xi = x[i];
        if (xi == 0.0f) continue;
        const float *row = w + (size_t)i * out;
        for (int o = 0; o < out; o++) y[o] += xi * row[o];
    }
}

}  // namespace

std::string Policy::load(const std::string &path, int obs_dim, int n_actions) {
    FILE *f = std::fopen(path.c_str(), "rb");
    if (!f) return "cannot open " + path;
    PolicyHeader h;
    if (std::fread(&h, sizeof h, 1, f) != 1 || h.magic != kPolicyMagic || h.format != kPolicyFormat) {
        std::fclose(f);
        return "bad policy header in " + path;
    }
    if ((int)h.obs_dim != obs_dim || (int)h.n_actions != n_actions || h.n_layers < 1 || h.n_layers > 8 ||
        h.hidden < 1 || (int)h.hidden > kPolicyMaxWidth || obs_dim > kPolicyMaxWidth) {
        std::fclose(f);
        return "policy shape does not match the worker";
    }
    size_t n = 0;
    for (std::uint32_t l = 0; l < h.n_layers; l++) n += (size_t)(l ? h.hidden : h.obs_dim) * h.hidden + h.hidden;
    n += (size_t)h.hidden * h.n_actions + h.n_actions;
    std::vector<float> blob(n);
    const bool ok = std::fread(blob.data(), sizeof(float), n, f) == n;
    std::fclose(f);
    if (!ok) return "truncated policy file " + path;
    blob_.swap(blob);
    version_ = h.version;
    obs_dim_ = h.obs_dim;
    n_actions_ = h.n_actions;
    n_layers_ = h.n_layers;
    hidden_ = h.hidden;
    w_.clear();
    b_.clear();
    const float *c = blob_.data();
    for (int l = 0; l < n_layers_; l++) {
        w_.push_back(c);
        c += (size_t)(l ? hidden_ : obs_dim_) * hidden_;
        b_.push_back(c);
        c += hidden_;
    }
    w_pi_ = c;
    c += (size_t)hidden_ * n_actions_;
    b_pi_ = c;
    return "";
}

void Policy::logits(const float *obs, float *out) const {
    float a[kPolicyMaxWidth], h[kPolicyMaxWidth];
    const float *x = obs;
    int in = obs_dim_;
    for (int l = 0; l < n_layers_; l++) {
        dense(x, in, w_[l], b_[l], hidden_, h);
        for (int o = 0; o < hidden_; o++) a[o] = h[o] > 0 ? h[o] : 0;
        x = a;
        in = hidden_;
    }
    dense(x, hidden_, w_pi_, b_pi_, n_actions_, out);
}

int choose_action(const float *logits, int n, double u, bool greedy, float *logp) {
    float mx = logits[0];
    int best = 0;
    for (int i = 1; i < n; i++)
        if (logits[i] > mx) mx = logits[i], best = i;
    double z = 0;
    for (int i = 0; i < n; i++) z += std::exp((double)logits[i] - mx);
    const double logz = std::log(z) + mx;
    int pick = best;
    if (!greedy) {
        const double t = u * z;
        double acc = 0;
        pick = n - 1;
        for (int i = 0; i < n; i++) {
            acc += std::exp((double)logits[i] - mx);
            if (t < acc) {
                pick = i;
                break;
            }
        }
    }
    *logp = (float)(logits[pick] - logz);
    return pick;
}

}  // namespace th08rl
