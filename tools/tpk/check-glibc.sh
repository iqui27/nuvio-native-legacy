#!/bin/sh
# Verify that an ELF object does not require a symbol newer than GLIBC_2.30.
set -eu
file=${1:?usage: check-glibc.sh FILE}
readelf_bin=${READELF:-readelf}
versions=$("$readelf_bin" -V "$file" 2>/dev/null) ||
  { echo "check-glibc: readelf failed for $file" >&2; exit 2; }
bad=$({ printf '%s\n' "$versions" | grep -oE 'GLIBC_[A-Za-z0-9_.]+' || true; } | awk '
  {
    if ($0 !~ /^GLIBC_[0-9]+\.[0-9]+(\.[0-9]+)?$/) {
      print
      next
    }
    n = split(substr($0, 7), v, ".")
    maj = v[1] + 0; min = v[2] + 0; pat = (n >= 3 ? v[3] + 0 : 0)
    if (maj > 2 || (maj == 2 && (min > 30 || (min == 30 && pat > 0)))) print
  }
' | sort -u)
[ -z "$bad" ] || {
  echo "check-glibc: $file requires unsupported versions: $bad" >&2
  exit 1
}
echo "check-glibc: $file GLIBC_2.30 or older"
