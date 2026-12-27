#!/bin/bash
# Podepíše soubor trvalým klíčem appky (RSA, SHA-256): tools/podpis-pc.sh soubor → soubor.podpis   (složka s klíčem v KLIC_DIR)
set -euo pipefail; K=${KLIC_DIR:-$HOME/podpis}
openssl pkcs12 -in "$K/studio.keystore" -passin "file:$K/heslo" -nocerts -nodes 2>/dev/null | openssl dgst -sha256 -sign /dev/stdin -out "$1.podpis" "$1"
openssl dgst -sha256 -verify "$(dirname "$0")/../pc/klic.pem" -signature "$1.podpis" "$1"
