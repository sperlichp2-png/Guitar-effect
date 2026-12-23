#!/bin/sh
# Stáhne přesné verze knihoven do third_party (nejsou v repozitáři)
set -e; cd "$(dirname "$0")/.."; mkdir -p third_party; cd third_party
get() { [ -e "$2" ] && return; mkdir "$2"; cd "$2"; git init -q; git remote add origin "https://github.com/$1"; git fetch -q --depth 1 origin "$3"; git checkout -q FETCH_HEAD; cd ..; }
get sdatkinson/NeuralAmpModelerCore nam 98e6836298529c130241c3a54fc990a2c841f3ec
get eigen-mirror/eigen eigen 9ef6e100d6cbae1a3b7c1584405cb79007008d6c
