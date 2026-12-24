#!/bin/sh
# Sestaví test na PC: test/build.sh soubor.cpp výstup
set -e; S=$(realpath "$1"); cd "$(dirname "$0")"; T=../third_party
case "$(uname -m)" in aarch64|arm64) M="-march=armv8-a";; *) M="-march=x86-64-v2 -mfma";; esac
F="-O3 $M -std=c++20 -DNAM_SAMPLE_FLOAT -DNAM_ENABLE_A2_FAST -DEIGEN_STACK_ALLOCATION_LIMIT=0 -ffast-math -fno-finite-math-only -I$T/nam -I$T/nam/Dependencies/nlohmann -I$T/eigen"
mkdir -p /tmp/namo
if [ ! -f /tmp/namo/lib.a ]; then
  find -L $T/nam/NAM -name '*.cpp' | xargs -P4 -I{} sh -c 'clang++ '"$F"' -c {} -o /tmp/namo/x$(echo {} | tr / _).o'
  ar rcs /tmp/namo/lib.a /tmp/namo/*.o
fi
clang++ $F -Wall -Wno-misleading-indentation -o "$2" "$S" /tmp/namo/*.o -lpthread
