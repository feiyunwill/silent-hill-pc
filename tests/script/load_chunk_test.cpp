// Lua files by a path with any letters (engine/script/load_chunk.h): what luaL_loadfilex does with a file, without its
// fopen.

#include "engine/script/load_chunk.h"

#include <filesystem>
#include <fstream>
#include <string>

#include "framework/sh_test.h"

extern "C" {
#include "lauxlib.h"
#include "lua.h"
}

namespace {

namespace fs = std::filesystem;

struct Chunk {
    lua_State* L = luaL_newstate();
    fs::path root = fs::temp_directory_path() / fs::path(u8"sh_chunk_\u0418\u0433\u0440\u044b_\u6e38\u620f");
    Chunk() { fs::create_directories(root); }
    ~Chunk() {
        lua_close(L);
        std::error_code ec;
        fs::remove_all(root, ec);
    }
    int load(const std::string& text) {
        lua_settop(L, 0);
        const fs::path file = root / "main.lua";
        std::ofstream(file, std::ios::binary | std::ios::trunc) << text;
        return sh::script::load_text_chunk(L, file.string());
    }
};

}  // namespace

SH_TEST(lua_chunk_loads_from_a_folder_with_any_letters) {
    Chunk chunk;
    SH_CHECK(chunk.load("return 7") == LUA_OK);
    SH_CHECK(lua_pcall(chunk.L, 0, 1, 0) == LUA_OK && lua_tointeger(chunk.L, -1) == 7);
}

SH_TEST(lua_chunk_treats_the_file_as_lua_does) {
    Chunk chunk;
    SH_CHECK(chunk.load("\xEF\xBB\xBFreturn 1") == LUA_OK);
    SH_CHECK(chunk.load("#!/usr/bin/lua\nreturn 1") == LUA_OK);
    SH_CHECK(chunk.load("# only this line") == LUA_OK);
    SH_CHECK(chunk.load("") == LUA_OK);
    // The skipped line is counted: the message names the line of the file.
    SH_CHECK(chunk.load("#!lua\n\n)") == LUA_ERRSYNTAX);
    SH_CHECK(std::string(lua_tostring(chunk.L, -1)).find("main.lua:3:") != std::string::npos);
    SH_CHECK(chunk.load("\x1bLua") == LUA_ERRSYNTAX);  // no binary chunks
    lua_settop(chunk.L, 0);
    SH_CHECK(sh::script::load_text_chunk(chunk.L, (chunk.root / "none.lua").string()) == LUA_ERRFILE);
    SH_CHECK(lua_isstring(chunk.L, -1));
}
