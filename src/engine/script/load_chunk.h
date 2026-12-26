// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 Vladislav Tislenko (keklick1337)
#pragma once

#include <string>

struct lua_State;

namespace sh::script {

// luaL_loadfilex for a UTF-8 path, which Lua's own fopen does not take on Windows. Text chunks only: a crafted
// binary chunk is a known way out of a Lua sandbox, and mods can supply files. Leaves the chunk or the error message
// on the stack; LUA_ERRFILE when the file cannot be read.
int load_text_chunk(lua_State* L, const std::string& path);

}  // namespace sh::script
