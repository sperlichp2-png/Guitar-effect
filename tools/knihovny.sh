#!/bin/sh
# Stáhne přesné verze knihoven do third_party (nejsou v repozitáři)
set -e; cd "$(dirname "$0")/.."; mkdir -p third_party; cd third_party
get() { [ -e "$2" ] && return; mkdir "$2"; cd "$2"; git init -q; git remote add origin "https://github.com/$1"; git fetch -q --depth 1 origin "$3"; git checkout -q FETCH_HEAD; cd ..; }
get sdatkinson/NeuralAmpModelerCore nam 98e6836298529c130241c3a54fc990a2c841f3ec
get eigen-mirror/eigen eigen 9ef6e100d6cbae1a3b7c1584405cb79007008d6c
# Jen pro verzi na PC: zvuk Windows a ASIO
if [ -n "$PC" ]; then
  get mackron/miniaudio miniaudio 877ea4a7c2601c7b0f2a44e83dfac42e6470fea6
  get s13n/cwASIO cwasio a7f1080f3b38df6cd750ffc042f883a24d17ad5d
  # Zavaděč WebView2 od Microsoftu, vydaný v balíčku jazyka Rust
  if [ ! -e webview2/WebView2Loader.dll ]; then
    mkdir -p webview2; curl -sfL -A "aparatove-studio (github.com/sperlichp2-png/Guitar-effect)" -o webview2/w.crate https://static.crates.io/crates/webview2-com-sys/webview2-com-sys-0.33.0.crate
    echo "a3a3e2eeb58f82361c93f9777014668eb3d07e7d174ee4c819575a9208011886  webview2/w.crate" | sha256sum -c - > /dev/null
    tar xzf webview2/w.crate -C webview2 --strip-components=2 webview2-com-sys-0.33.0/x64/WebView2Loader.dll
  fi
fi
