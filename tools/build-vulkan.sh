#!/usr/bin/env bash
# Called after azpm staging. Keep target objects and cooked shaders separate
# from both the macOS app and other target ABIs.
set -euo pipefail
echo "azora-engine: $ACTION ($APP_NAME, Vulkan, $TARGET)"
IR="$BUILD_DIR/$APP_NAME.ll"
SHADERS="$BUILD_DIR/shaders"
RUNTIME="$LIB_DIR/runtime"
DRIVER="$RUNTIME/src/vulkan"
FLAGS=("${AZORA_OPTIMIZE:--O2}" -Wno-override-module -I"$RUNTIME/vendor/stb")
SOURCES=("$RUNTIME/src/ffi/az_ffi.c" "$DRIVER/driver.c" "$DRIVER/raster.c" "$DRIVER/audio.c")
LINK=()
if [ "$TARGET" = android ]; then
    # Finder-launched Studio inherits a minimal PATH on macOS.
    if [ "$HOST" = macos ]; then export PATH="$PATH:/opt/homebrew/bin:/usr/local/bin"; fi
    SDK="${ANDROID_SDK_ROOT:-${ANDROID_HOME:-$HOME/Library/Android/sdk}}"
    NDK="${ANDROID_NDK_HOME:-}"
    if [ -z "$NDK" ]; then
        NDK="$(python3 - "$SDK/ndk" <<'PY'
from pathlib import Path
import sys
print(max(Path(sys.argv[1]).glob("[0-9]*"), key=lambda p: tuple(map(int,p.name.split("."))), default=""))
PY
)"
    fi
    TOOLCHAINS=("$NDK"/toolchains/llvm/prebuilt/*)
    CLANG_BIN="${TOOLCHAINS[0]}/bin/aarch64-linux-android29-clang"
    GLUE="$NDK/sources/android/native_app_glue"
    if [ ! -x "$CLANG_BIN" ]; then echo "Set ANDROID_NDK_HOME to an installed Android NDK." >&2; exit 1; fi
    FLAGS[0]="${AZORA_ANDROID_OPTIMIZE:--O3}"
    case "${AZORA_ANDROID_PROFILE:-performance}" in
        performance) EDGE=720 ;;
        quality) EDGE=0 ;;
        *) echo "AZORA_ANDROID_PROFILE must be performance or quality" >&2; exit 2 ;;
    esac
    SHORT_EDGE="${AZORA_ANDROID_SHORT_EDGE:-$EDGE}"
    if ! [[ "$SHORT_EDGE" =~ ^(0|[1-9][0-9]{2,3})$ ]]; then echo "Invalid Android short edge" >&2; exit 2; fi
    FLAGS+=(-DAZORA_ANDROID_SHORT_EDGE="$SHORT_EDGE" -DAZORA_MOBILE_PERFORMANCE="$((EDGE != 0))" -fPIC -shared -I"$GLUE")
    SOURCES+=("$DRIVER/android.c" "$GLUE/android_native_app_glue.c")
    LINK+=(-Wl,--no-undefined -Wl,-z,max-page-size=16384 -landroid -llog -laaudio -lvulkan -lm -ldl)
    OUT="$BUILD_DIR/libazora.so"
else
    SOURCES+=("$DRIVER/desktop.c")
    OUT="$BUILD_DIR/$APP_NAME"
    if [ "$TARGET" = windows ]; then OUT="$OUT.exe"; fi
    if [ "$HOST" != "$TARGET" ]; then
        # A cross wrapper supplies its own target, sysroot, SDL2 and Vulkan.
        : "${AZORA_CLANG:?Set AZORA_CLANG to a target compiler wrapper for cross builds}"
    else
        if ! pkg-config --atleast-version=2.0.18 sdl2 || ! pkg-config --exists vulkan; then
            echo "Install SDL2 >= 2.0.18 and Vulkan development packages with pkg-config." >&2; exit 1
        fi
        read -r -a CFLAGS_NATIVE <<< "$(pkg-config --cflags sdl2 vulkan)"
        read -r -a LIBS_NATIVE <<< "$(pkg-config --libs sdl2 vulkan)"
        FLAGS+=("${CFLAGS_NATIVE[@]}")
        LINK+=("${LIBS_NATIVE[@]}" -lm)
        case "$TARGET" in
            macos) LINK+=(-lobjc) ;;
            linux) LINK+=(-ldl -pthread) ;;
        esac
    fi
fi
"$AZORA_COMPILER_BIN" compile llvm "$ENTRY_SOURCE" > "$IR" || { cat "$IR" >&2; exit 1; }
if [ "$TARGET" = windows ]; then
    # The Windows CRT is LLP64. Keep 64-bit file offsets at the Azora boundary.
    python3 - "$IR" <<'PY'
from pathlib import Path
import sys
ir = Path(sys.argv[1])
s = ir.read_text()
for symbol in ["ftell", "fseek", "mkdir"]:
    s = s.replace(f"@{symbol}(", f"@az_{symbol}(")
ir.write_text(s)
PY
fi
if grep -q '@az_speech_start(' "$IR"; then
    if [ -n "${AZORA_VOICE_LIB:-}" ]; then
        LINK=("$AZORA_VOICE_LIB" ${LINK[@]+"${LINK[@]}"})
    elif [ "$TARGET" = android ] || { [ "$TARGET" = "$HOST" ] && [ "$TARGET" != windows ]; }; then
        ARCHIVER="${AR:-ar}"
        if [ "$TARGET" = android ]; then ARCHIVER="${TOOLCHAINS[0]}/bin/llvm-ar"; fi
        AR="$ARCHIVER" AZORA_CLANG="$CLANG_BIN" bash "$RUNTIME/voice/build.sh" "$BUILD_DIR/voice"
        LINK=("$BUILD_DIR/voice/libazora_voice.a" ${LINK[@]+"${LINK[@]}"})
    else
        echo "azora-engine: speech disabled. Set AZORA_VOICE_LIB to a $TARGET Flite adapter archive." >&2
        SOURCES+=("$DRIVER/voice-unavailable.c")
    fi
fi
bash "$LIB_DIR/tools/shader-cook.sh" "$PROJECT_DIR" "$SHADERS" spv
python3 "$LIB_DIR/tools/vulkan-shaders.py" "$SHADERS/spirv" "$LIB_DIR/packages" "$PROJECT_DIR"
"$CLANG_BIN" "${FLAGS[@]}" "$IR" "${SOURCES[@]}" ${LINK[@]+"${LINK[@]}"} -o "$OUT"
if [ "$TARGET" = android ]; then
    exec python3 "$LIB_DIR/tools/android-apk.py" "$SDK" "$PROJECT_DIR" "$BUILD_DIR" "$APP_NAME"
fi
echo "azora-engine: $OUT"
if [ "$ACTION" = run ]; then
    if [ "$HOST" != "$TARGET" ]; then echo "Run the executable on $TARGET." >&2; exit 1; fi
    cd "$PROJECT_DIR"
    export AZORA_SHADER_DIR="$SHADERS"
    exec "$OUT"
fi
