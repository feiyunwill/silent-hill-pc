// Holds a frame rate on a slow or hot GPU by drawing the scene smaller (steady_rate, RENDER.md 7.2).
#pragma once

#include <algorithm>
#include <cmath>

namespace sh::gpu {

inline constexpr int kSteadyMost = 240;  // above most screens: what is held is the frame cap

class Steady {
public:
    static constexpr float kLeast = 0.4f;  // the smallest scene, in the screen's lines
    // The one to begin with: a phone's driver resets a GPU that is late with the first frames.
    static constexpr float kFirstOnPhone = 0.5f;
    float first = 1.0f;

    // Once a frame. `frame`: the time since the last one, `gpu`: what the GPU took for the frames that finished since
    // (negative: none did), `goal`: the time a frame may take, 0 = off; all in milliseconds. `set`: the render scale
    // the player set. Returns the scale to draw with.
    float step(float frame, float gpu, float goal, float set) {
        if (goal <= 0.0f || set <= kLeast) {
            forget();
            return set;
        }
        if (set != set_) {
            forget();
            set_ = set;
            scale_ = std::min(first, set);
        }
        if (goal != goal_) {
            // A menu or a scene at 60 between play at 120 has the time for a larger picture; play goes on with its own.
            if (goal_ > 0.0f && goal > goal_) quick_ = scale_;
            if (goal < goal_ && quick_ > 0.0f) scale_ = std::min(scale_, quick_);
            goal_ = goal;
            patience_ = kPatience;
            restart();
        }
        // One frame as long as that was a load, and what follows may be another place; one after another is a GPU that
        // needs so long for each.
        long_ = frame > kLoad && gpu > kTooLong ? long_ + 1 : 0;
        if (frame <= 0.0f || (frame > kLoad && long_ < 3)) {
            patience_ = kPatience;
            restart();
            return scale_;
        }
        if (++frames_ <= 0 && long_ < 3) return scale_;  // these were still drawn at the size from before
        if (gpu > kTooLong) {
            long_ = 0;
            change(std::max(std::sqrt(kTooLong * 0.8f / gpu), 0.5f));
            return scale_;
        }
        if (gpu >= 0.0f) {
            gpu_ += gpu;
            ++timed_;
        }
        time_ += frame;
        since_raise_ += frame;
        if (time_ < kLook || timed_ == 0) return scale_;
        const float took = time_ / static_cast<float>(frames_);
        const float busy = gpu_ / static_cast<float>(timed_);
        time_ = gpu_ = 0.0f;
        frames_ = timed_ = 0;
        if (took > goal * 1.025f && busy > took * 0.85f) {
            calm_ = 0.0f;
            if (since_raise_ < kRegret) patience_ = std::min(patience_ * 2.0f, kMostPatience);
            change(std::max(std::sqrt(goal / took) * 0.97f, 0.8f));
        } else if (took > goal * 1.015f) {
            calm_ = 0.0f;
        } else if (scale_ < set_ && (calm_ += kLook) >= (busy < goal * 0.75f ? kPatience : patience_)) {
            // A GPU chooses its own clock, slower when there is time, so its time alone does not say whether there is
            // room: a larger picture is tried now and then, more and more rarely where it did not hold.
            calm_ = since_raise_ = 0.0f;
            change(1.1f);
        }
        return scale_;
    }

private:
    static constexpr float kLook = 400.0f, kPatience = 1200.0f, kMostPatience = 60000.0f, kRegret = 3000.0f;
    static constexpr float kLoad = 250.0f;
    static constexpr float kTooLong = 60.0f;  // a phone's driver resets a GPU that works on one frame for too long

    void forget() {
        const float keep = first;
        *this = {};
        first = keep;
    }
    void restart() {
        time_ = gpu_ = calm_ = 0.0f;
        timed_ = 0;
        frames_ = -4;
    }
    void change(float by) {
        const float now = std::clamp(scale_ * by, kLeast, set_);
        if (now == scale_) return;
        scale_ = now;
        restart();
    }

    float set_ = 0.0f, scale_ = 1.0f;
    float goal_ = 0.0f, quick_ = 0.0f;  // the scale held before the goal became longer
    float time_ = 0.0f, gpu_ = 0.0f, calm_ = 0.0f, patience_ = kPatience, since_raise_ = kRegret;
    int frames_ = 0, timed_ = 0, long_ = 0;
};

}  // namespace sh::gpu
