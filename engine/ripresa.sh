#!/bin/bash
# ripresa.sh <cartella> [scene…]: gira le scene del gioco vero, immagini e suono, tre per volta, e le unisce in <cartella>/duello_intero.mp4 (1920×1080, pixel raddoppiati)
set -uo pipefail
B="$(cd "$(dirname "$0")" && pwd)/build/ripresa"; D="$1"; shift; mkdir -p "$D"
T=("$@"); [[ $# -gt 0 ]] || T=(cabina duello vittoria olio schianto rapporto)
export B D
printf '%s\n' "${T[@]}" | xargs -P 3 -I{} bash -c 'nice "$B" {} --suono "$D/{}.wav" | nice ffmpeg -loglevel error -y -f rawvideo -pix_fmt rgb24 -s 960x540 -r 30 -i - -vf scale=1920:1080:flags=neighbor -c:v libx264 -preset medium -crf 25 -pix_fmt yuv420p -threads 4 "$D/{}.mp4" && echo "{} fatto"'
for t in "${T[@]}"; do [[ -s "$D/$t.mp4" ]] && echo "file '$t.mp4'"; done > "$D/elenco_ripresa.txt"
sed 's/\.mp4/.wav/' "$D/elenco_ripresa.txt" > "$D/elenco_suono.txt"
ffmpeg -loglevel error -y -f concat -safe 0 -i "$D/elenco_ripresa.txt" -f concat -safe 0 -i "$D/elenco_suono.txt" -c:v copy -c:a aac -b:a 160k "$D/duello_intero.mp4" && ls -la "$D/duello_intero.mp4"
