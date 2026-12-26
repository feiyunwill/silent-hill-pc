// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 Vladislav Tislenko (keklick1337)

#include "formats/common/open_file.h"

#ifdef _WIN32

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
// After <windows.h>.
#include <shellapi.h>

#include <cwchar>
#include <optional>

namespace sh {

namespace {

std::optional<std::wstring> widen(const char* text) {
    if (text == nullptr) return std::nullopt;
    const int size = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, text, -1, nullptr, 0);
    if (size <= 0) return std::nullopt;
    std::wstring wide(static_cast<std::size_t>(size), L'\0');
    MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, text, -1, wide.data(), size);
    wide.pop_back();  // the terminator the size counts
    return wide;
}

std::string narrow(const wchar_t* text) {
    const int size = WideCharToMultiByte(CP_UTF8, 0, text, -1, nullptr, 0, nullptr, nullptr);
    if (size <= 0) return {};
    std::string out(static_cast<std::size_t>(size), '\0');
    WideCharToMultiByte(CP_UTF8, 0, text, -1, out.data(), size, nullptr, nullptr);
    out.pop_back();
    return out;
}

}  // namespace

std::FILE* open_file(const char* path, const char* mode) {
    const std::optional<std::wstring> wide = widen(path);
    const std::optional<std::wstring> how = widen(mode);
    return wide && how ? _wfopen(wide->c_str(), how->c_str()) : nullptr;
}

std::FILE* reopen_file(const char* path, const char* mode, std::FILE* stream) {
    const std::optional<std::wstring> wide = widen(path);
    const std::optional<std::wstring> how = widen(mode);
    return wide && how ? _wfreopen(wide->c_str(), how->c_str(), stream) : nullptr;
}

std::vector<std::string> utf8_arguments(int argc, char** argv) {
    std::vector<std::string> out;
    int count = 0;
    if (wchar_t** wide = CommandLineToArgvW(GetCommandLineW(), &count); wide != nullptr) {
        for (int i = 0; i < count; ++i) out.push_back(narrow(wide[i]));
        LocalFree(wide);
        return out;
    }
    out.assign(argv, argv + argc);
    return out;
}

}  // namespace sh

#else

namespace sh {

std::FILE* open_file(const char* path, const char* mode) { return path != nullptr ? std::fopen(path, mode) : nullptr; }

std::FILE* reopen_file(const char* path, const char* mode, std::FILE* stream) {
    return path != nullptr ? std::freopen(path, mode, stream) : nullptr;
}

std::vector<std::string> utf8_arguments(int argc, char** argv) { return {argv, argv + argc}; }

}  // namespace sh

#endif
