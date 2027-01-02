#!/bin/sh
set -eu

ROOT=$(CDPATH= cd -- "$(dirname "$0")/.." && pwd)
MATRIX="$ROOT/docs/superpowers/evidence/fluxo11-parity-matrix.tsv"

test -s "$MATRIX"
count=0
seen=""
while IFS="	" read -r state vidro solido modules tests; do
  case "$state" in ""|\#*) continue ;; esac
  count=$((count + 1))
  case " $seen " in *" $state "*) echo "duplicate state: $state" >&2; exit 1 ;; esac
  seen="$seen $state"
  test -n "$vidro"
  test -n "$solido"
  test "$vidro" != "$solido"
  grep -Fq "$state" "$ROOT/src/player.c" || { echo "state has no code anchor: $state" >&2; exit 1; }
  for path in $(printf '%s' "$modules" | tr ';' ' '); do
    test -f "$ROOT/$path" || { echo "missing code module: $path" >&2; exit 1; }
  done
  for path in $(printf '%s' "$tests" | tr ';' ' '); do
    test -f "$ROOT/$path" || { echo "missing test: $path" >&2; exit 1; }
  done
done < "$MATRIX"

test "$count" -eq 32
for state in \
  F11-01 F11-02 F11-03 F11-04 F11-05 F11-06 F11-06b \
  F11-07 F11-08 F11-09 F11-10 F11-11 F11-12 F11-13 F11-14 \
  F11-15 F11-16 F11-17 F11-18 F11-19 F11-20 F11-21 F11-22 \
  F11-23 F11-24 F11-25 F11-26 F11-27 F11-28 F11-29 F11-30 F11-31; do
  grep -Fq "$state" "$MATRIX" || { echo "missing matrix state: $state" >&2; exit 1; }
done

printf 'Fluxo 11 parity matrix: PASS (%s states, 32 Vidro + 32 Sólido refs)\n' "$count"
