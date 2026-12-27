// SPDX-License-Identifier: GPL-3.0-or-later
//
// The world under a full-screen screen (the inventory, the paper map, the options, an examined picture) and under a
// message. The original stops it there, and so does a game alone. It goes on in a shared game, whose partners do not
// wait (docs/coop/architecture.md), and in a game alone where a mod's script asked for it (sh.game.live_screens).
#pragma once

namespace sh::gameflow::game {

// A mod's script keeps the world running under the inventory, the map and the messages of a game alone. The pause and
// the options still stop it (the player keeps a way to rest), and a cutscene plays as in the original.
void set_live_screens(bool on);
bool live_screens();

// Whether the world goes on under the inventory, the map and the messages now: a shared game, or live_screens.
bool world_keeps_running();

// The monsters' update as play runs it, whatever message or menu the player has open: they may strike him.
void npc_update_as_play();

// One update of the monsters and of the player's body as play runs them, with no input (it goes to the screen), no
// camera, no events and no room changes. Nothing of it is drawn: what it put into the frame's lists is dropped.
void update_world_under_screen();

// Asks the open inventory or paper map (with `options` the options screen too) to close as Cancel would. False when
// none is open or it cannot close yet (it opens, a command runs): ask again.
bool close_screen(bool options);

// Each frame of the main loop: the world of a game alone under its screens, when live_screens asks for it.
void live_screens_frame();

}  // namespace sh::gameflow::game
