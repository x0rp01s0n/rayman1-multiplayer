#!/usr/bin/env bash
# Builds the game from source: fetches the pinned Rayverse revision, applies the co-op patch
# and overlay, and compiles it to .build/bin/rayman1-coop. Extra arguments go to CMake.
set -euo pipefail

root=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)
source "$root/upstream.env"
build=${BUILD_DIR:-$root/.build}

for tool in git cmake tar; do
    command -v "$tool" >/dev/null || { echo "missing: $tool" >&2; exit 1; }
done

if [[ ! -d $build/upstream/.git ]]; then
    git init -q "$build/upstream"
fi
if ! git -C "$build/upstream" cat-file -e "$RAYVERSE_COMMIT^{commit}" 2>/dev/null; then
    git -C "$build/upstream" fetch -q --depth 1 "$RAYVERSE_URL" "$RAYVERSE_COMMIT"
fi

rm -rf "$build/engine"
mkdir -p "$build/engine"
git -C "$build/upstream" archive "$RAYVERSE_COMMIT" src LICENSE | tar -x -C "$build/engine"
git -C "$build/engine" --git-dir="$build/upstream/.git" --work-tree="$build/engine" apply "$root/patches/coop.patch"
cp -R "$root/overlay/." "$build/engine/"

if [[ $(uname -s) == Darwin ]] && command -v brew >/dev/null; then
    set -- "-DCMAKE_PREFIX_PATH=$(brew --prefix)" "$@"
fi
jobs=$(getconf _NPROCESSORS_ONLN 2>/dev/null || echo 4)
cmake -S "$build/engine" -B "$build/cmake" -DCMAKE_BUILD_TYPE=Release "$@"
cmake --build "$build/cmake" --config Release --parallel "$jobs"
echo "built $build/bin/rayman1-coop"
