#!/bin/bash
# Docker-free build with the locally installed devkitPro (Windows, devkitPro's MSYS2 shell).
# Same CMake options as yabause/src/nx/build_switch.sh. Run from Windows with:
#   C:/devkitPro/msys2/usr/bin/bash.exe -l <path to this folder>/build_local.sh [step]
# Steps: third_party | configure | core | all (default)
set -e
export DEVKITPRO=/opt/devkitpro DEVKITA64=/opt/devkitpro/devkitA64
# mingw64 supplies the PC compiler for the build-time generator (m68kmake); keep it last
export PATH=$DEVKITA64/bin:$DEVKITPRO/tools/bin:/usr/bin:$PATH:/mingw64/bin
ROOT="$(cd "$(dirname "$0")" && pwd)"
SRC=$ROOT/yabause B=$ROOT/build JOBS=${JOBS:-12}
mkdir -p "$B"

third_party() {
  cmake -G "Unix Makefiles" -S "$SRC/src/nx/third_party" -B "$B/third_party" \
    -DCMAKE_TOOLCHAIN_FILE=$DEVKITPRO/cmake/Switch.cmake -DCMAKE_DEPENDS_USE_COMPILER=OFF -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_INSTALL_PREFIX="$B/third_party/install" &&
  cmake --build "$B/third_party" -j$JOBS && cmake --install "$B/third_party"
}
configure() {
  cd "$B" && cmake -G "Unix Makefiles" "$SRC" \
    -DCMAKE_TOOLCHAIN_FILE="$ROOT/local-toolchain.cmake" -DCMAKE_BUILD_TYPE=Release \
    -DYAB_PORTS=nx -DYAB_WANT_DYNAREC_DEVMIYAX=ON -DSH2_DYNAREC=OFF -DYAB_WANT_VULKAN=OFF \
    -DYAB_WANT_OPENAL=OFF -DYAB_WANT_OPENSL=OFF \
    -DSDL2_INCLUDE_DIR=$DEVKITPRO/portlibs/switch/include/SDL2 \
    -DSDL2_LIBRARY=$DEVKITPRO/portlibs/switch/lib/libSDL2.a \
    -DYAB_NETWORK=OFF -DYAB_USE_SSF=OFF -DSH2_TRACE=OFF
}
case "${1:-all}" in
  third_party) third_party ;;
  configure) configure ;;
  core) cd "$B" && make -k -j$JOBS yabause ;;
  all) third_party; configure; cd "$B" && make -j$JOBS
       mkdir -p "$ROOT/dist/switch/darkonss"
       cp "$B/darkonss.nro" "$ROOT/dist/switch/darkonss/" ;;
esac
