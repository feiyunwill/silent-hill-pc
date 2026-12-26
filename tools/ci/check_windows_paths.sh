#!/usr/bin/env bash
# Usage: tools/ci/check_windows_paths.sh <build-win>
# Looks in the Windows objects of the project for file calls that take a path in the system's code page instead of
# UTF-8 (docs/BUILDING.md section 2.5): a stream opened by a string is not to be told from one opened by a path in
# the source, but it is another function here.
set -euo pipefail

build="${1:?the Windows build directory}"
nm="${NM:-x86_64-w64-mingw32-nm}"
narrow='U ((__imp_)?(fopen|fopen64|freopen|remove|rename|unlink|_unlink|_?stat64|_stat|_?access|_?mkdir|_?open)|__imp_(LoadLibrary(Ex)?A|CreateFileA|CreateDirectoryA|DeleteFileA|MoveFile(Ex)?A|GetFileAttributes(Ex)?A|FindFirstFileA|GetModuleFileNameA|ShellExecuteA|CreateProcessA)|std::basic_filebuf<char, .*>::open\((char const|std::).*|std::basic_[io]?fstream<char, .*>::(basic_[io]?fstream|open)\((char const|std::__cxx11::basic_string).*)$'

# cgltf's own reader stays in its object, unused: gltf_skin_reader.cpp gives it another.
objects="$(find "$build" -name '*.obj' -not -path '*/third_party/*' -not -name 'cgltf_impl.cpp.obj')"
[ -n "$objects" ] || { echo "check_windows_paths: no objects in $build" >&2; exit 1; }
found="$(tr '\n' '\0' <<<"$objects" | xargs -0 -n 50 -P 4 "$nm" -A -u -C 2>/dev/null | grep -E "$narrow" | sort -u || true)"
# The tests make their own files in folders with plain names.
found="$(grep -v 'sh_tests\.dir' <<<"$found" || true)"
if [ -n "$found" ]; then
    echo "check_windows_paths: opened by a path that is not UTF-8 on Windows:" >&2
    echo "$found" >&2
    exit 1
fi
echo "check_windows_paths: $(wc -l <<<"$objects") objects, no narrow path"
