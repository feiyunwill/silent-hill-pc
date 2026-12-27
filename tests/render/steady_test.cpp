#include "render/gpu/steady.h"

#include <algorithm>

#include "framework/sh_test.h"

using sh::gpu::Steady;

namespace {

constexpr float kGoal = 1000.0f / 60.0f;

// A GPU that takes `full` ms for a scene at scale 1, on a 60 Hz screen, for `seconds`.
float run(Steady& s, float full, float seconds, float set = 1.0f, float* least = nullptr, float goal = kGoal) {
    float scale = s.step(goal, -1.0f, goal, set);
    for (float t = 0.0f; t < seconds * 1000.0f;) {
        const float gpu = full * scale * scale;
        const float frame = std::max(gpu, goal);
        scale = s.step(frame, gpu, goal, set);
        if (least) *least = std::min(*least, scale);
        t += frame;
    }
    return scale;
}

}  // namespace

SH_TEST(steady_rate_finds_the_size_a_gpu_holds) {
    Steady fast;
    SH_CHECK(run(fast, 8.0f, 20.0f) == 1.0f);  // room for all of it
    Steady slow;
    const float at = run(slow, 50.0f, 20.0f);  // 0.577 of the lines take 16.7 ms
    SH_CHECK(at > 0.45f && at < 0.62f);
    Steady hopeless;
    SH_CHECK(run(hopeless, 400.0f, 5.0f) == Steady::kLeast);
    // The player's own scale is the most it draws, and one below the least stays.
    Steady set;
    SH_CHECK(run(set, 8.0f, 20.0f, 0.75f) == 0.75f);
    SH_CHECK(set.step(kGoal, 5.0f, kGoal, 0.3f) == 0.3f);
    SH_CHECK(set.step(kGoal, 5.0f, 0.0f, 1.0f) == 1.0f);  // off
}

SH_TEST(steady_rate_follows_a_change_of_the_scene) {
    Steady s;
    SH_CHECK(run(s, 8.0f, 20.0f) == 1.0f);
    SH_CHECK(run(s, 40.0f, 5.0f) < 0.75f);
    SH_CHECK(run(s, 8.0f, 60.0f) == 1.0f);
    // A frame so long that a phone's driver could reset the GPU shrinks the scene at once.
    SH_CHECK(s.step(130.0f, 130.0f, kGoal, 1.0f) < 0.75f);
}

// The rate waits for the CPU or for a frame cap: a smaller scene would not help.
SH_TEST(steady_rate_leaves_a_slow_cpu_alone) {
    Steady s;
    run(s, 8.0f, 20.0f);
    float scale = 1.0f;
    for (int i = 0; i < 300; ++i) scale = s.step(33.3f, 8.0f, kGoal, 1.0f);
    SH_CHECK(scale == 1.0f);
}

// Play at the 120 of a phone's screen, a menu that keeps 60 over it: play goes on at the size it had found.
SH_TEST(steady_rate_keeps_the_size_of_a_faster_goal) {
    Steady s;
    constexpr float kFast = 1000.0f / 120.0f;
    const float play = run(s, 14.0f, 20.0f, 1.0f, nullptr, kFast);
    SH_CHECK(play > 0.6f && play < 0.8f);
    SH_CHECK(run(s, 14.0f, 20.0f) == 1.0f);
    SH_CHECK(s.step(kFast, 8.0f, kFast, 1.0f) <= play);
}

// A phone begins small, a PC with the whole picture; both keep that over a change of the player's own scale.
SH_TEST(steady_rate_begins_by_the_gpu) {
    Steady pc;
    SH_CHECK(pc.step(kGoal, -1.0f, kGoal, 1.0f) == 1.0f && pc.step(kGoal, -1.0f, kGoal, 0.8f) == 0.8f);
    Steady phone;
    phone.first = Steady::kFirstOnPhone;
    SH_CHECK(phone.step(kGoal, -1.0f, kGoal, 1.0f) == 0.5f && phone.step(kGoal, -1.0f, kGoal, 0.8f) == 0.5f);
}
