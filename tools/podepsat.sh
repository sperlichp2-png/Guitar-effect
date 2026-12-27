#!/bin/bash
# Podepíše předběžnou verzi trvalým klíčem a pošle ji do větve vydani, odkud ji zveřejní .github/workflows/podpis.yml: tools/podepsat.sh v1.0.N   (složka s klíčem v KLIC_DIR)
set -euo pipefail
V=$1; K=${KLIC_DIR:-$HOME/podpis}; R=sperlichp2-png/Guitar-effect; D=$(mktemp -d)
ID=$(gh api repos/$R/releases/tags/$V --jq '.assets[]|select(.name=="k-podpisu.apk")|.id'); gh api -H "Accept: application/octet-stream" repos/$R/releases/assets/$ID > $D/k.apk
apksigner sign --ks $K/studio.keystore --ks-key-alias studio --ks-pass file:$K/heslo --min-sdk-version 29 --out $D/aparatove-studio.apk $D/k.apk 2> >(grep -v JAVA >&2)
apksigner verify --min-sdk-version 29 --print-certs $D/aparatove-studio.apk 2>/dev/null | grep "SHA-256" | head -1
cd "$(dirname "$0")/.."; echo "$V" > $D/verze.txt; X=()
PC=$(gh api repos/$R/releases/tags/$V --jq '.assets[]|select(.name=="aparatove-studio.exe")|.id')
if [ -n "$PC" ]; then gh api -H "Accept: application/octet-stream" repos/$R/releases/assets/$PC > $D/aparatove-studio.exe; KLIC_DIR=$K tools/podpis-pc.sh $D/aparatove-studio.exe; X=("aparatove-studio.exe.podpis $D/aparatove-studio.exe.podpis" "klic.pem pc/klic.pem"); fi export GIT_INDEX_FILE=$D/index; git read-tree --empty
for f in "aparatove-studio.apk $D/aparatove-studio.apk" "verze.txt $D/verze.txt" ".github/workflows/podpis.yml .github/workflows/podpis.yml" "${X[@]}"; do set -- $f; git update-index --add --cacheinfo "100644,$(git hash-object -w $2),$1"; done
git push -qf origin "$(git commit-tree "$(git write-tree)" -m "Podepsaná verze $V")":refs/heads/vydani
sha256sum $D/aparatove-studio.apk
