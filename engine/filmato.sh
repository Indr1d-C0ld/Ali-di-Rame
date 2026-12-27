#!/bin/bash
# filmato.sh <cartella> [scene…]: gira le scene, tre per volta, e le unisce in <cartella>/a_terra.mp4 (1920×1080, pixel raddoppiati)
set -uo pipefail
B="$(cd "$(dirname "$0")" && pwd)/build/filmato"; D="$1"; shift; mkdir -p "$D"
T=("$@"); [[ $# -gt 0 ]] || T=(marcia pezzo_it pezzo_au pilota attacco granata incendio)
export B D
printf '%s\n' "${T[@]}" | xargs -P 3 -I{} bash -c 'nice "$B" {} | ffmpeg -loglevel error -y -f rawvideo -pix_fmt rgb24 -s 960x540 -r 30 -i - -vf scale=1920:1080:flags=neighbor -c:v libx264 -preset medium -crf 24 -pix_fmt yuv420p "$D/{}.mp4" && echo "{} fatto"'
for t in "${T[@]}"; do [[ -s "$D/$t.mp4" ]] && echo "file '$t.mp4'"; done > "$D/elenco.txt"
ffmpeg -loglevel error -y -f concat -safe 0 -i "$D/elenco.txt" -c copy "$D/a_terra.mp4" && ls -la "$D/a_terra.mp4"
