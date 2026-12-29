#!/bin/sh
# Needs llvm-mingw in PATH.
set -e
cd "$(dirname "$0")"
mkdir -p build
C="i686-w64-mingw32-clang -O2 -Wall -Wextra -mstackrealign -msse2 -mfpmath=sse"
for f in imgui imgui_draw imgui_tables imgui_widgets imgui_impl_dx11 imgui_impl_win32; do
    [ build/$f.o -nt imgui/$f.cpp ] || i686-w64-mingw32-clang++ -O2 -w -mstackrealign -msse2 -DIMGUI_IMPL_WIN32_DISABLE_GAMEPAD -DIMGUI_DISABLE_DEMO_WINDOWS -c -o build/$f.o imgui/$f.cpp &
done
wait
$C -c -o build/indoor_lights.o indoor_lights.c
link() { i686-w64-mingw32-clang++ -O2 -Wall -Wextra -mstackrealign -msse2 -mfpmath=sse -fno-exceptions -shared -static -s "$@" panel.cpp build/*.o -ld3d11 -ldxgi -ld3dcompiler_47 -ldwmapi -lgdi32; }
link -DPANEL_TEST -o build/test_panel.asi &
link -o AppRecipes.IndoorLights.asi
wait $!
i686-w64-mingw32-clang -O1 -Wall -Wextra -static -Wl,--image-base=0x400000,--no-dynamicbase -o test_indoor_lights.exe test_indoor_lights.c
