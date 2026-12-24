// src/qwen35/draft_gate_test.cpp - DraftGate: the window's length from the draft pass's probabilities, and the pauses.
#include "strata/qwen35/draft_gate.hpp"

#include <cstdio>

using strata::qwen35::DraftGate;
static int fails = 0;
static void check(bool ok, const char* what) {
    std::printf("  %-80s %s\n", what, ok ? "ok" : "FAIL");
    fails += !ok;
}

int main() {
    const float sure[3] = {1.f, 1.f, 1.f}, fade[4] = {0.9f, 0.5f, 0.4f, 1.f}, none[2] = {0.1f, 1.f};
    check(DraftGate::keep(sure, 3, 0.2f) == 3, "certain drafts are all verified");
    check(DraftGate::keep(fade, 4, 0.2f) == 2, "the window ends where the running product falls under the limit");
    check(DraftGate::keep(none, 2, 0.2f) == 0, "an unlikely first draft leaves the token alone");
    check(DraftGate::keep(sure, 0, 0.2f) == 0, "no drafts");

    DraftGate g;
    for (int i = 0; i < 20; ++i) g.round(1, 40);
    check(g.draft(), "without a plain step's time nothing is judged");
    g.begin_request();
    g.plain_step(14);
    for (int i = 0; i < 20; ++i) g.round(5, 40);
    check(g.draft(), "rounds faster than plain steps go on");
    g.begin_request();
    g.round(1, 40);
    g.round(1, 40);
    check(g.draft(), "two slow rounds are not enough to judge");
    g.round(1, 40);
    check(!g.draft(), "a third pauses drafting");
    int n = 0;
    while (!g.draft()) g.plain_step(14), ++n;
    check(n == DraftGate::kPause, "for kPause plain steps");
    for (int i = 0; i < 3; ++i) g.round(1, 40);
    for (n = 0; !g.draft(); ++n) g.plain_step(14);
    check(n == 2 * DraftGate::kPause, "the next pause is twice as long");
    for (int k = 0; k < 6; ++k) {
        for (int i = 0; i < 3; ++i) g.round(1, 40);
        for (n = 0; !g.draft(); ++n) g.plain_step(14);
    }
    check(n == DraftGate::kMaxPause, "up to kMaxPause");
    for (int i = 0; i < 3; ++i) g.round(8, 40);
    while (g.draft()) g.round(1, 40);
    for (n = 0; !g.draft(); ++n) g.plain_step(14);
    check(n == DraftGate::kPause, "a stretch that paid starts the pauses short again");
    g.round(1, 40), g.round(1, 40), g.round(1, 40);
    g.begin_request();
    check(g.draft() && g.plain_ms > 0, "a new request drafts at once and keeps the measured step time");
    std::printf(fails ? "%d FAILED\n" : "ALL PASSED\n", fails);
    return fails != 0;
}
