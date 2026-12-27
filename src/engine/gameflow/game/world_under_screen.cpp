// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/gameflow/game/world_under_screen.h"

#include <cstddef>
#include <cstdint>
#include <vector>

#include "engine/coop/coop_link.h"
#include "engine/game_state/game_state.h"
#include "engine/game_state/game_state_world.h"
#include "engine/game_state/session.h"
#include "engine/inventory/game/inventory_host.h"
#include "engine/log/sh_log.h"
#include "engine/math/geometry_state.h"
#include "engine/player/player.h"
#include "engine/screens/paper_map_view.h"
#include "render/frame/frame.h"
#include "render/scene/scene.h"

extern "C" {
int Pc_Options_RequestLeave(void);
extern const unsigned char* g_sdlKeyboardState;
extern unsigned char* GsOUT_PACKET_P;
}

namespace sh::gameflow::game {

namespace gs = sh::game_state;

namespace {

bool s_live_screens = false;

bool shared_game() {
    const auto keep_running = sh::coop::link().keep_world_running;
    return keep_running != nullptr && keep_running();
}

// The player's body and the monsters, without the player's input: the pad and the keys are the screen's.
void update_bodies() {
    sh::game::PadState& pad = sh::game::session().game.pads[0];
    const sh::game::PadState pressed = pad;
    pad.held = pad.clicked = pad.released = pad.pulsed = pad.pulsed_menu = 0;
    pad.sticks = {};
    pad.sticks_past_dead_zone = {};
    pad.steer = {};
    pad.raw.buttons = 0xFFFF;
    pad.raw.left_x = pad.raw.left_y = pad.raw.right_x = pad.raw.right_y = 128;
    const unsigned char* keys = g_sdlKeyboardState;
    g_sdlKeyboardState = nullptr;
    unsigned char* const packets = GsOUT_PACKET_P;

    sh::game::player().tick();
    npc_update_as_play();

    GsOUT_PACKET_P = packets;
    g_sdlKeyboardState = keys;
    pad = pressed;
}

}  // namespace

void set_live_screens(bool on) { s_live_screens = on; }
bool live_screens() { return s_live_screens; }

bool world_keeps_running() {
    if (shared_game()) return true;
    // A scene of a game alone plays as written, and the title's demos replay their input against the original's rules.
    const sh::game::Session& game = sh::game::session();
    return s_live_screens && !game.cutscene_live() && !game.sys_flag(sh::game::sys_flag::kDemo);
}

void update_world_under_screen() {
    if (!gs::map_events_loaded()) return;
    sh::frame::Frame& lists = sh::frame::frame();
    const std::uint64_t mark = lists.next_seq();
    std::vector<sh::scene::PrelitMesh>& meshes = sh::scene::current_frame().prelit;
    const std::size_t kept = meshes.size();
    const sh::math::GeometryState view = sh::math::geometry();
    update_bodies();
    sh::math::geometry() = view;
    lists.discard_since(mark);
    if (meshes.size() > kept) meshes.erase(meshes.begin() + static_cast<std::ptrdiff_t>(kept), meshes.end());
}

bool close_screen(bool options) {
    switch (gs::game_state()) {
        case gs::GameState::InventoryScreen: return sh::inventory::game::leave_item_screen();
        case gs::GameState::PaperMapScreen: return sh::screens::leave_paper_map_screen();
        case gs::GameState::OptionScreen: return options && Pc_Options_RequestLeave() != 0;
        default: return false;
    }
}

void live_screens_frame() {
    static bool s_closing = false;
    if (!s_live_screens || shared_game() || !world_keeps_running() || !gs::map_events_loaded()) return;
    const gs::GameState g = gs::game_state();
    const bool screen = g == gs::GameState::InventoryScreen || g == gs::GameState::PaperMapScreen ||
                        g == gs::GameState::LoadStatusScreen;
    if (!screen && g != gs::GameState::MapEvent) {
        s_closing = false;
        return;
    }
    // Time stands (the console holds the game, a frame that only presents).
    if (gs::delta_time() == 0) return;
    update_world_under_screen();
    if (gs::chara_health(0) > 0) {
        s_closing = false;
        return;
    }
    // Dying under a screen: it closes as soon as it can, so he falls in the world.
    if (close_screen(false) && !s_closing) {
        s_closing = true;
        SH_LOG_INFO(EVENT, "dying under a screen (game state %d): it closes", static_cast<int>(g));
    }
}

}  // namespace sh::gameflow::game
