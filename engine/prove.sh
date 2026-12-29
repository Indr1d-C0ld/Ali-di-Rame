#!/bin/bash
# Le prove, un caso per processo e più processi insieme. Esce con 1 se un caso fallisce o se ne manca uno.
#   PROVE=copia     per continuare a compilare mentre girano
#   INSIEME=n       quanti processi per volta
#   FETTA=2/4       solo la seconda di quattro parti: per dividerle fra più macchine
#   LENTE=n         quante delle più lente si elencano alla fine
set -uo pipefail
P="${PROVE:-$(cd "$(dirname "$0")" && pwd)/build/prove}"
N="$("$P" --count 2>/dev/null | sed -n 's/.*filters: *\([0-9][0-9]*\).*/\1/p' | tail -1)"
[[ -n "$N" && "$N" -gt 0 ]] || { echo "nessuna prova trovata" >&2; exit 1; }
QUALE="${FETTA:-1/1}"; K="${QUALE%/*}"; DI="${QUALE#*/}"
[[ "$K" =~ ^[0-9]+$ && "$DI" =~ ^[0-9]+$ && "$K" -ge 1 && "$K" -le "$DI" && "$DI" -le "$N" ]] || { echo "FETTA va scritta come 2/4" >&2; exit 1; }
D="$(mktemp -d)"; trap 'rm -rf "$D"' EXIT
J="${INSIEME:-$(( $(nproc) > 4 ? $(nproc) / 2 : 1 ))}"
MIE="$(seq "$K" "$DI" "$N")"; TOT="$(wc -l <<< "$MIE")"
una() {                                            # ogni caso ha una cartella temporanea sua: due serie insieme non si scrivono addosso
  local q="$D/t$1"; mkdir -p "$q"
  local t="$q"; command -v cygpath >/dev/null && t="$(cygpath -w "$q")"
  TMPDIR="$t" TMP="$t" TEMP="$t" "$P" --first="$1" --last="$1" -d > "$D/$1.log" 2>&1; echo $? > "$D/$1.esito"
  rm -rf "$q"
}
export -f una; export P D
xargs -P "$J" -I{} bash -c 'una {}' <<< "$MIE"
ko=0
for i in $MIE; do
  [[ "$(cat "$D/$i.esito" 2>/dev/null)" == 0 ]] || { ko=$((ko+1)); cat "$D/$i.log"; }
done
fatti=$(cat "$D"/*.log | grep -cE '^[0-9.]+ s: ')
grep -hE '^[0-9.]+ s: ' "$D"/*.log | sort -rn | head -"${LENTE:-3}"
echo "prove: $fatti eseguite su $TOT, $ko fallite"
[[ "$ko" -eq 0 && "$fatti" -eq "$TOT" ]]
