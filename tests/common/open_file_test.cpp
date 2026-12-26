// Files behind a path with any letters: a Windows user name or a game folder in Cyrillic, Turkish or Japanese.
// This runner carries no UTF-8 manifest (assets/res/utf8.manifest), so on Windows the tests see the system's own
// code page, as the game does on a Windows older than 10 1903.

#include "formats/common/open_file.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <regex>
#include <string>
#include <vector>

#include "formats/common/background_read.h"
#include "framework/sh_test.h"

namespace {

namespace fs = std::filesystem;

struct ForeignFolder {
    // Russian, Turkish, Chinese, Arabic, French and a letter outside the first 65536 (two UTF-16 units).
    fs::path root =
        fs::temp_directory_path() /
        fs::path(
            u8"sh_open_\u0418\u0433\u0440\u044b \u0131\u011f \u6e38\u620f \u0644\u0639\u0628\u0629 \u00e9 \U0001F47B");
    ForeignFolder() {
        fs::remove_all(root);
        fs::create_directories(root);
    }
    ~ForeignFolder() {
        std::error_code ec;
        fs::remove_all(root, ec);
    }
};

}  // namespace

SH_TEST(open_file_takes_a_path_with_any_letters) {
    const ForeignFolder folder;
    const fs::path file = folder.root / fs::path(u8"\u0444\u0430\u0439\u043b.txt");
    std::FILE* out = sh::open_file(file.string().c_str(), "wb");
    SH_CHECK(out != nullptr);
    if (out == nullptr) return;
    std::fputs("abc", out);
    std::fclose(out);
    // By the name asked for, not by a mangled one beside it.
    SH_CHECK(fs::file_size(file) == 3);

    out = sh::open_file(file.string().c_str(), "ab");
    SH_CHECK(out != nullptr);
    if (out == nullptr) return;
    out = sh::reopen_file(file.string().c_str(), "ab", out);
    SH_CHECK(out != nullptr);
    if (out == nullptr) return;
    std::fputs("de", out);
    std::fclose(out);
    const auto bytes = sh::read_whole_file(file.string());
    SH_CHECK(bytes && std::string(bytes->begin(), bytes->end()) == "abcde");
}

SH_TEST(open_file_answers_null_for_what_is_not_there) {
    SH_CHECK(sh::open_file(nullptr, "rb") == nullptr);
    SH_CHECK(sh::open_file("no/such/file", "rb") == nullptr);
}

// A plain fopen works on the developer's machine and in every test with a Latin path, so it is looked for here.
SH_TEST(the_sources_open_files_only_through_open_file) {
    const std::regex narrow(
        R"((^|[^_\w])(fopen|freopen|luaL_loadfilex?|luaL_dofile|LoadLibraryA|LoadLibraryExA|CreateFileA|CreateDirectoryA|GetModuleFileNameA)\s*\()");
    std::vector<std::string> found;
    for (const char* top : {"src", "tools"}) {
        for (const auto& entry : fs::recursive_directory_iterator(fs::path(SH_PROJECT_ROOT) / top)) {
            const std::string extension = entry.path().extension().string();
            if ((extension != ".cpp" && extension != ".h") || entry.path().stem() == "open_file") continue;
            std::ifstream in(entry.path());
            int number = 0;
            for (std::string line; std::getline(in, line);) {
                ++number;
                const std::string code = line.substr(0, line.find("//"));
                if (code.find("\"/proc/") == std::string::npos && std::regex_search(code, narrow)) {
                    found.push_back(entry.path().string() + ":" + std::to_string(number));
                }
            }
        }
    }
    for (const std::string& place : found) std::fprintf(stderr, "opens a file by a narrow path: %s\n", place.c_str());
    SH_CHECK(found.empty());
}
