#!/bin/bash
# Podepíše předběžnou verzi trvalým klíčem a zveřejní ji: tools/podepsat.sh v1.0.N   (složka s klíčem v KLIC_DIR)
set -euo pipefail
V=$1; K=${KLIC_DIR:-$HOME/podpis}; R=sperlichp2-png/Guitar-effect; D=$(mktemp -d)
ID=$(gh api repos/$R/releases/tags/$V --jq '.assets[]|select(.name=="k-podpisu.apk")|.id'); gh api -H "Accept: application/octet-stream" repos/$R/releases/assets/$ID > $D/k.apk
apksigner sign --ks $K/studio.keystore --ks-key-alias studio --ks-pass file:$K/heslo --key-pass file:$K/heslo --min-sdk-version 29 --out $D/aparatove-studio.apk $D/k.apk 2> >(grep -v JAVA >&2)
apksigner verify --min-sdk-version 29 --print-certs $D/aparatove-studio.apk 2>/dev/null | grep "SHA-256" | head -1
gh release upload $V $D/aparatove-studio.apk -R $R
gh release edit $V -R $R --title "Aparátové studio ${V#v}" --prerelease=false --latest
