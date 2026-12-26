#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
HE="$ROOT/helium"
HCR="${HC_ROOT:-$HOME/ai/amni-lang/helium}"
NDK="${ANDROID_NDK:-$(ls -d "$HOME"/Android/Sdk/ndk/* | sort -V | tail -1)}"
BIN="$NDK/toolchains/llvm/prebuilt/linux-x86_64/bin"
STAGE="${XDG_CACHE_HOME:-$HOME/.cache}/amni-connect-helium-ndk"
mkdir -p "$STAGE" "$ROOT/mobile/ios/AmniConnect/Core"
HC_LIB="$HCR/hc/lib" "$HCR/build/hc" build --c "$HE/connect_core.amni" -o "$STAGE/connect_core.c"
cp -f "$HCR/hc/hrt.h" "$STAGE/hrt.h"
cp -f "$HE/connect_jni.c" "$STAGE/connect_jni.c"
cp -f "$STAGE/connect_core.c" "$ROOT/mobile/ios/AmniConnect/Core/connect_core.c"
cp -f "$STAGE/hrt.h" "$ROOT/mobile/ios/AmniConnect/Core/hrt.h"
build_abi() {
  local abi="$1" cc="$2"
  local outdir="$ROOT/mobile/android/app/src/main/jniLibs/$abi"
  mkdir -p "$outdir"
  "$BIN/$cc" -shared -fPIC -O2 -fwrapv -w -Dmain=amni_he_stub_main -Wl,-z,max-page-size=16384 -I"$STAGE" \
    "$STAGE/connect_core.c" "$STAGE/connect_jni.c" -llog -lm -ldl -o "$outdir/libamni_connect_he.so"
  "$BIN/llvm-strip" "$outdir/libamni_connect_he.so"
}
build_abi "arm64-v8a" "aarch64-linux-android26-clang"
build_abi "x86_64" "x86_64-linux-android26-clang"
JAVA_INC="$(dirname "$(dirname "$(readlink -f "$(which javac)")")")/include"
mkdir -p "$ROOT/helium/build-host"
cc -shared -fPIC -O2 -fwrapv -w -Dmain=amni_he_stub_main -I"$STAGE" -I"$JAVA_INC" -I"$JAVA_INC/linux" \
  "$STAGE/connect_core.c" "$STAGE/connect_jni.c" -lm -ldl -o "$ROOT/helium/build-host/libamni_connect_he.so"
ls -lh "$ROOT/mobile/android/app/src/main/jniLibs/"*/libamni_connect_he.so "$ROOT/helium/build-host/libamni_connect_he.so"
