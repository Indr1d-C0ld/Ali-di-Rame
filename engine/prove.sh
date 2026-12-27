#!/bin/bash
# Le prove, un caso per processo e più processi insieme. Esce con 1 se un caso fallisce o se ne manca uno.
set -uo pipefail
P="${PROVE:-$(cd "$(dirname "$0")" && pwd)/build/prove}"   # PROVE=copia: per continuare a compilare mentre girano
N="$("$P" --count 2>/dev/null | sed -n 's/.*filters: *\([0-9][0-9]*\).*/\1/p' | tail -1)"
[[ -n "$N" && "$N" -gt 0 ]] || { echo "nessuna prova trovata" >&2; exit 1; }
D="$(mktemp -d)"; trap 'rm -rf "$D"' EXIT
J=$(( $(nproc) > 4 ? $(nproc) / 2 : 1 ))
seq 1 "$N" | xargs -P "$J" -I{} bash -c '"$0" --first={} --last={} -d > "$1/{}.log" 2>&1; echo $? > "$1/{}.esito"' "$P" "$D"
ko=0
for i in $(seq 1 "$N"); do
  [[ "$(cat "$D/$i.esito" 2>/dev/null)" == 0 ]] || { ko=$((ko+1)); cat "$D/$i.log"; }
done
fatti=$(cat "$D"/*.log | grep -cE '^[0-9.]+ s: ')
grep -hE '^[0-9.]+ s: ' "$D"/*.log | sort -rn | head -"${LENTE:-3}"
echo "prove: $fatti eseguite su $N, $ko fallite"
[[ "$ko" -eq 0 && "$fatti" -eq "$N" ]]
