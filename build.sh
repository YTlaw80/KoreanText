#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
target=${1:-all}
export GEODE_SDK="$PWD/.deps/sdk"
export GEODE_BINDINGS_REPO_PATH="$PWD/.deps/bindings"
ndk=${ANDROID_NDK_HOME:-"$PWD/.deps/android-ndk-r29"}
mod=ytlaw80.korean_text
package() {
  local out=$1
  shift
  local tmp="$out.new.zip"
  zip -qj -FS "$tmp" mod.json about.md changelog.md LICENSE.txt logo.png "$@"
  zip -q "$tmp" include/KoreanText/*.hpp
  unzip -tq "$tmp"
  mv "$tmp" "$out.geode"
}
build_native() {
  local arch=$1 suffix=$2
  shift 2
  local dir="build/$arch"
  mkdir -p "$dir/bindings/codegen"
  cp .deps/Codegen "$dir/bindings/codegen/Codegen"
  cmake -S . -B "$dir" -DGEODE_DISABLE_CLI_CALLS=ON -DCMAKE_BUILD_TYPE=Release \
    -DCPM_SOURCE_CACHE="$PWD/.deps/cache" -DSKIP_BUILDING_CODEGEN=ON "$@"
  cmake --build "$dir" -j "${JOBS:-5}"
  local binary="$dir/$mod.$suffix"
  if [[ "$arch" == mac ]]; then "$dir/text-test"; "$dir/font-test"; fi
  if [[ "$arch" == mac || "$arch" == ios ]]; then
    codesign --force --sign - "$binary"
    codesign --verify --strict "$binary"
  else
    "$ndk/toolchains/llvm/prebuilt/darwin-x86_64/bin/llvm-strip" --strip-unneeded "$binary"
  fi
  package "$dir/$mod" "$binary"
}
build_android() {
  build_native "$1" "$1.so" -DCMAKE_TOOLCHAIN_FILE="$ndk/build/cmake/android.toolchain.cmake" \
    -DANDROID_PLATFORM=android-23 -DANDROID_ABI="$2" -DANDROID_STL=c++_shared
}
case "$target" in
  mac|windows|ios|android|android32|android64|mobile|all) ;;
  *) echo "Usage: ./build.sh [mac|windows|ios|android|android32|android64|mobile|all]" >&2; exit 2 ;;
esac
case "$target" in
  mac|all) build_native mac dylib -DCMAKE_OSX_ARCHITECTURES=arm64 -DCMAKE_OSX_DEPLOYMENT_TARGET=14.0 ;;
esac
case "$target" in
  windows|all) python3 tools/cross-win.py ;;
esac
case "$target" in
  ios|mobile|all) build_native ios ios.dylib -DCMAKE_SYSTEM_NAME=iOS -DCMAKE_OSX_SYSROOT="$(xcrun --sdk iphoneos --show-sdk-path)" -DCMAKE_OSX_ARCHITECTURES=arm64 -DCMAKE_OSX_DEPLOYMENT_TARGET=14.0 ;;
esac
case "$target" in
  android64|android|mobile|all) build_android android64 arm64-v8a ;;
esac
case "$target" in
  android32|android|mobile|all) build_android android32 armeabi-v7a ;;
esac
android=("build/android32/$mod.android32.so" "build/android64/$mod.android64.so")
mobile=("build/ios/$mod.ios.dylib" "${android[@]}")
case "$target" in
  android|mobile|all) mkdir -p build/android; package "build/android/$mod" "${android[@]}" ;;
esac
case "$target" in
  mobile|all) mkdir -p build/mobile; package "build/mobile/$mod" "${mobile[@]}" ;;
esac
if [[ "$target" == all ]]; then
  package "build/$mod" "build/mac/$mod.dylib" "build/windows/$mod.dll" "${mobile[@]}"
fi
