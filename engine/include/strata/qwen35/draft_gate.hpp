// include/strata/qwen35/draft_gate.hpp - when a block-diffusion draft pass (clover_moe) pays: how many of its drafts the verify
// window takes, and pausing it where a token at a time is faster.  Only speed depends on it: the verify window decides every
// token either way.  No GPU, so a unit test can run it (src/qwen35/draft_gate_test.cpp).
#pragma once

#include <algorithm>

namespace strata::qwen35 {

struct DraftGate {
    double plain_ms = 0;          ///< a plain decode step, measured (0: not yet)
    // the request's recent rounds, older ones fading: tokens kept and milliseconds
    double tok = 0, ms = 0;
    int rounds = 0, pause = 0, next_pause = kPause;
    static constexpr int kProbe = 3, kPause = 16, kMaxPause = 128;

    void begin_request() { tok = ms = 0; rounds = pause = 0; next_pause = kPause; }
    bool draft() const { return pause == 0; }
    void plain_step(double t) {
        plain_ms = plain_ms > 0 ? 0.9 * plain_ms + 0.1 * t : t;
        if (pause > 0 && --pause == 0) tok = ms = 0, rounds = 0;   // the next rounds are judged on their own
    }
    void round(int kept, double t) {
        tok = 0.8 * tok + kept;
        ms = 0.8 * ms + t;
        if (++rounds < kProbe || plain_ms <= 0) return;
        if (ms > tok * plain_ms) {
            pause = next_pause;
            next_pause = std::min(2 * next_pause, kMaxPause);
        } else {
            next_pause = kPause;
        }
    }
    /// How many of the `n` drafts to verify: up to the first whose chance of being reached and kept (the product of the
    /// pass's own probabilities p[0] .. p[i]) is under `least`, what one more row costs against what a token is worth.
    static int keep(const float* p, int n, float least) {
        float c = 1.f;
        int k = 0;
        while (k < n && (c *= p[k]) >= least) ++k;
        return k;
    }
};

}  // namespace strata::qwen35
