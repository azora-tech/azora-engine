#!/usr/bin/env bash
# Build the real application first. Its resolved sources give the unit tests
# the same module layout and native dependencies as the integration checks.
set -euo pipefail

root="$(cd "$(dirname "$0")/.." && pwd)"
export AZORA_COMPILER_BIN="${AZORA_COMPILER_BIN:-$root/../azora-lang/build/release/azora}"
export AZORA_STDLIB="${AZORA_STDLIB:-$root/../azora-lang/std}"
export AZORA_SHADER_SCOPE=project
project="$root/tests/tilemap-animation"
build="$project/.azora-build"
runtime="$root/runtime/build"

case "$(uname -s)" in
    Darwin)
        export AZORA_TARGET=macos AZORA_RENDERER=metal
        link=(--link "$runtime/libazora_runtime.dylib" --link -lobjc --link "-Wl,-rpath,$runtime")
        ;;
    Linux)
        export AZORA_TARGET=linux AZORA_RENDERER=vulkan
        build="$build/vulkan-linux"
        link=(--link "$runtime/libazora_runtime.so" --link "-Wl,-rpath,$runtime")
        ;;
    *) echo "This native test runner requires macOS or Linux." >&2; exit 2 ;;
esac

bash "$root/runtime/build.sh"
bash "$root/tools/build.sh" "$project" build
"$build/tilemap-animation"
for module in animation/core physics/d2 tilemap; do
    sources="$build/src/engine/$module"
    # Also check files without inline tests, including the draw and ECS APIs.
    for source in "$sources"/*.az; do
        "$AZORA_COMPILER_BIN" check "$source"
    done
    "$AZORA_COMPILER_BIN" test --strict --llvm "$sources" "${link[@]}"
done
