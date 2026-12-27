// The frame caps of a phone's screen (src/engine/loop/frame_caps.h).
#include "engine/loop/frame_caps.h"

#include "framework/sh_test.h"

using namespace sh::loop;

SH_TEST(frame_caps_are_the_rates_of_the_screen) {
    SH_CHECK(frame_caps_of({}) == std::vector<int>({30, 60}));
    SH_CHECK(frame_caps_of({60, 90}) == std::vector<int>({30, 60, 90}));
    SH_CHECK(frame_caps_of({1, 10, 24, 48, 60, 120, 144}) == std::vector<int>({30, 60, 120, 144}));
}

SH_TEST(frame_cap_of_a_config_is_one_the_screen_has) {
    const std::vector<int> caps = frame_caps_of({60, 90, 120});
    SH_CHECK(frame_cap_for(60, caps) == 60 && frame_cap_for(90, caps) == 90 && frame_cap_for(30, caps) == 30);
    SH_CHECK(frame_cap_for(240, caps) == 120 && frame_cap_for(100, caps) == 90 && frame_cap_for(20, caps) == 30);
    SH_CHECK(frame_cap_for(0, caps) == 120);  // no cap: as fast as the screen
    SH_CHECK(frame_cap_for(120, frame_caps_of({60})) == 60);
}

SH_TEST(screen_runs_at_the_rate_of_the_frames) {
    SH_CHECK(screen_rate_for(120, 120) == 120 && screen_rate_for(90, 90) == 90 && screen_rate_for(30, 30) == 60);
    // A scene at 60: 120 shows every frame twice, 90 and 144 cannot.
    SH_CHECK(screen_rate_for(60, 120) == 120 && screen_rate_for(60, 90) == 60 && screen_rate_for(60, 144) == 60);
}
