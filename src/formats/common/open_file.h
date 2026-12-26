// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 Vladislav Tislenko (keklick1337)
//
// C streams by a UTF-8 path. The game keeps every path in UTF-8, and on Windows std::fopen takes the system's code
// page: a folder with a letter outside it (a user name, "Игры") would hide every file the game opens that way.
// Everything in src/ and tools/ opens its files here or through a std::filesystem::path.
#pragma once

#include <cstdio>
#include <string>
#include <vector>

namespace sh {

// std::fopen and std::freopen; null when the path is null or not UTF-8.
std::FILE* open_file(const char* path, const char* mode);
std::FILE* reopen_file(const char* path, const char* mode, std::FILE* stream);

// The program's arguments in UTF-8, the program's own name first.
std::vector<std::string> utf8_arguments(int argc, char** argv);

}  // namespace sh
