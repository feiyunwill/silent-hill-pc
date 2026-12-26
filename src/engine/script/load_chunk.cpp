// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 Vladislav Tislenko (keklick1337)

#include "engine/script/load_chunk.h"

#include <algorithm>
#include <cstdint>
#include <optional>
#include <string_view>
#include <vector>

#include "formats/common/background_read.h"

extern "C" {
#include "lauxlib.h"
#include "lua.h"
}

namespace sh::script {

int load_text_chunk(lua_State* L, const std::string& path) {
    const std::optional<std::vector<std::uint8_t>> bytes = sh::read_whole_file(path);
    if (!bytes) {
        lua_pushfstring(L, "cannot open %s", path.c_str());
        return LUA_ERRFILE;
    }
    std::string_view text(reinterpret_cast<const char*>(bytes->data()), bytes->size());
    // As luaL_loadfilex: a UTF-8 mark is dropped, and a first line with '#' is empty but still counted.
    if (text.starts_with("\xEF\xBB\xBF")) text.remove_prefix(3);
    if (text.starts_with('#')) text.remove_prefix(std::min(text.find('\n'), text.size()));
    return luaL_loadbufferx(L, text.data(), text.size(), ("@" + path).c_str(), "t");
}

}  // namespace sh::script
