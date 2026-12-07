#!/bin/sh
# Verify that an ELF object does not require a symbol newer than GLIBC_2.30.
set -eu
file=${1:?usage: check-glibc.sh FILE}
readelf_bin=${READELF:-readelf}
versions=$("$readelf_bin" -V "$file" 2>/dev/null) ||
  { echo "check-glibc: readelf failed for $file" >&2; exit 2; }
bad=$({ printf '%s\n' "$versions" | grep -oE 'GLIBC_[0-9]+\.[0-9]+([.][0-9]+)?' || true; } | awk -F'[_.]' '
  {
    maj = $2 + 0; min = $3 + 0; pat = (NF >= 4 ? $4 + 0 : 0)
    if (NF < 3 || NF > 4 || maj > 2 || (maj == 2 && (min > 30 || (min == 30 && pat > 0)))) print
  }
' | sort -u)
[ -z "$bad" ] || {
  echo "check-glibc: $file requires unsupported versions: $bad" >&2
  exit 1
}
echo "check-glibc: $file GLIBC_2.30 or older"
