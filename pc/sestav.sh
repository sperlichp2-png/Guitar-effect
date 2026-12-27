#!/bin/sh
# Sestaví verzi pro počítač: pc/sestav.sh win|linux výstup [verze]. Linuxová slouží jen ke zkouškám.
# Pro Windows se překládá na Linuxu (mingw-w64), výsledek je jeden samostatný soubor .exe.
set -e; C=$1; O=$(realpath -m "$2"); V=${3:-1.0.0}; cd "$(dirname "$0")/.."; T=third_party; B=${STAVBA:-/tmp/stavba-$C}; mkdir -p "$B/nam" pc/www; node tools/jazyky-pc.js
python3 pc/zabal.py "$B/zdroje.bin"
F="-O3 -march=x86-64-v2 -std=c++20 -DNAM_SAMPLE_FLOAT -DNAM_ENABLE_A2_FAST -DEIGEN_STACK_ALLOCATION_LIMIT=0 -ffast-math -fno-finite-math-only -I$T/nam -I$T/nam/Dependencies/nlohmann -I$T/eigen -Ipc"
if [ "$C" = win ]; then X="x86_64-w64-mingw32-g++-posix -D_WIN32_WINNT=0x0A00 -DWINVER=0x0A00 -DUNICODE -D_UNICODE -DNOMINMAX -DWIN32_LEAN_AND_MEAN"; else X=clang++; fi
if [ ! -f "$B/nam/hotovo" ]; then find -L $T/nam/NAM -name '*.cpp' | xargs -P"$(nproc)" -I{} sh -c "$X $F -c {} -o $B/nam/\$(echo {} | tr / _).o" && touch "$B/nam/hotovo"; fi
if [ "$C" = win ]; then
  mkdir -p "$B/inc"; echo "#include <windows.h>" > "$B/inc/Windows.h"
  x86_64-w64-mingw32-gcc-posix -O2 -I"$B/inc" -D_WIN32_WINNT=0x0A00 -c $T/cwasio/src/cwASIO.c -o "$B/asio.o"
  N=$(echo "$V" | tr . ,),0; sed "s/@VERZE@/$V/g; s/@CISLA@/$N/g; s|@ZDROJE@|$B/zdroje.bin|; s|@ZAVADEC@|$(realpath $T)/webview2/WebView2Loader.dll|" pc/program.rc > "$B/program.rc"
  x86_64-w64-mingw32-windres -c 65001 -I pc "$B/program.rc" "$B/program.o"
  $X $F -DVERZE="\"$V\"" -municode -mwindows -static -s -o "$O" pc/studio.cpp "$B/asio.o" "$B/program.o" "$B"/nam/*.o -lwinhttp -lbcrypt -lwinmm -lws2_32 -liphlpapi -ldwmapi -lole32 -loleaut32 -luuid -lshell32 -lshlwapi -lksuser -lavrt -ladvapi32 -luser32 -lgdi32
else $X $F -g -DVERZE="\"$V\"" -o "$O" pc/studio.cpp "$B"/nam/*.o -lpthread -ldl -lm; cp "$B/zdroje.bin" "$(dirname "$O")/zdroje.bin"; fi
ls -la "$O"
