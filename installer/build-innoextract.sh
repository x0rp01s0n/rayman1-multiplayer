#!/bin/sh
# Builds innoextract at the commit pinned in upstream.env into .build/innoextract.
# The setup ships it to unpack the GOG installer. Extra arguments go to CMake.
set -eu
cd "$(dirname "$0")/.."
. ./upstream.env

src=.build/innoextract-src
if [ ! -d "$src/.git" ]; then
    git init -q "$src"
fi
if ! git -C "$src" rev-parse --quiet --verify "$INNOEXTRACT_COMMIT^{commit}" >/dev/null; then
    git -C "$src" fetch -q --depth 1 "$INNOEXTRACT_URL" "$INNOEXTRACT_COMMIT"
fi
git -C "$src" checkout -q -f "$INNOEXTRACT_COMMIT"
# Boost.System is header-only these days and newer Boost releases no longer ship the stub library
perl -0pi -e 's/\n\tsystem\n/\n/' "$src/CMakeLists.txt"
# Newer MinGW headers declare isatty() themselves, which clashes with innoextract's own replacement
perl -pi -e 's/^using util::isatty;\n//' "$src/src/util/windows.hpp"

cmake -S "$src" -B .build/innoextract -DCMAKE_BUILD_TYPE=Release -DUSE_STATIC_LIBS=ON \
    -DCMAKE_POLICY_DEFAULT_CMP0167=OLD -DBUILD_TESTS=OFF "$@"
cmake --build .build/innoextract --parallel
echo "built $(pwd)/.build/innoextract"
