// SPDX-License-Identifier: GPL-3.0-or-later
// The frame caps a phone offers: the rates its screen has (engine/platform/display_rate.h).
#pragma once

#include <algorithm>
#include <vector>

namespace sh::loop {

// 30, 60 and every rate of the screen above 60, ascending. `rates` may be empty: nothing is known.
inline std::vector<int> frame_caps_of(const std::vector<int>& rates) {
    std::vector<int> caps = {30, 60};
    for (int hz : rates) {
        if (hz > 60 && std::find(caps.begin(), caps.end(), hz) == caps.end()) caps.push_back(hz);
    }
    std::sort(caps.begin(), caps.end());
    return caps;
}

// The offered cap for a wished one: the highest that is not above it; 0, no cap, is the screen's highest.
inline int frame_cap_for(int wish, const std::vector<int>& caps) {
    if (wish <= 0) return caps.back();
    int cap = caps.front();
    for (int c : caps) {
        if (c <= wish) cap = c;
    }
    return cap;
}

// The rate to ask of the screen for frames that come at `rate` (0 = as fast as it shows them) under the cap `cap`.
// Screens and scenes that keep one frame a vertical blank come at 60, which a screen of 90 or 144 Hz shows for uneven
// times; a multiple of 60 stays, for a change of the mode can be seen.
inline int screen_rate_for(int rate, int cap) {
    if (cap % 60 == 0 || rate <= 0) return std::max(cap, 60);
    return std::max(rate, 60);
}

}  // namespace sh::loop
