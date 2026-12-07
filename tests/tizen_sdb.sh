#!/bin/bash
# All SDB calls go through the fixture, on a PATH without the real executable.
set -euo pipefail
RAIZ=$(cd "$(dirname "$0")/.." && pwd)
T=$(mktemp -d)
trap 'rm -rf "$T"' EXIT
mkdir "$T/bin"
export PATH="$T/bin:$PATH" SDB_CALLS="$T/calls" SDB_DEVICES="$T/devices"
cat > "$T/bin/sdb" <<'MOCK'
#!/bin/bash
printf '%s\n' "$*" >> "$SDB_CALLS"
case "$1" in
  devices) printf 'List of devices attached\n'; cat "$SDB_DEVICES" ;;
  connect) printf 'connected to %s\n' "$2" ;;
  -s) [ "$3" = dlog ] || exit 2; printf 'system log\nNV-DIAG info\n'; exit "${SDB_DLOG_STATUS:-0}" ;;
  *) exit 2 ;;
esac
MOCK
chmod +x "$T/bin/sdb"
unset SDB TIZEN_SDK
helper="$RAIZ/tools/tizen-sdb.sh"
legacy="$RAIZ/tools/tizen-log.sh"
cd "$T"

printf 'OTHER\tdevice\tTV\n192.0.2.10:26101\tdevice\tSamsung\n' > "$SDB_DEVICES"
"$helper" 192.0.2.10 log > "$T/output"
grep -qx -- '-s 192.0.2.10:26101 dlog' "$SDB_CALLS"
grep -qx 'system log' "$T/output"
: > "$SDB_CALLS"
"$helper" -s OTHER diag > "$T/output"
grep -qx -- '-s OTHER dlog' "$SDB_CALLS"
grep -qx 'NV-DIAG info' "$T/output"
! grep -qE '^system log|^connect ' "$T/output" "$SDB_CALLS"
if "$helper" check; then echo 'aceitou alvo ambiguo' >&2; exit 1; fi
if SDB_DLOG_STATUS=7 "$helper" -s OTHER diag; then echo 'ocultou falha do dlog' >&2; exit 1; fi

bash "$legacy" 192.0.2.10 > "$T/output"
log=$(sed -n 's/^conectado\. Gravando em \([^ ]*\) .*/\1/p' "$T/output")
[ -n "$log" ] && grep -qx 'NV-DIAG info' "$log" && ! grep -q 'system log' "$log"
bash "$legacy" 192.0.2.10 tudo > "$T/output"
log=$(sed -n 's/^conectado\. Gravando em \([^ ]*\) .*/\1/p' "$T/output")
grep -qx 'system log' "$log"

printf 'OTHER\tdevice\tTV\n192.0.2.10:26101\toffline\tSamsung\n' > "$SDB_DEVICES"
: > "$SDB_CALLS"
if bash "$legacy" 192.0.2.10; then echo 'aceitou alvo offline com outra TV online' >&2; exit 1; fi
grep -qx 'connect 192.0.2.10:26101' "$SDB_CALLS"
! grep -q 'dlog' "$SDB_CALLS"
[ "$("$helper" check)" = OTHER ]

printf 'tv.example:26200\tdevice\tTV\n' > "$SDB_DEVICES"
[ "$("$helper" tv.example:26200 check)" = 'tv.example:26200' ]
[ "$("$helper" tv.example:026200 check 2>/dev/null || true)" = 'tv.example:26200' ]
: > "$SDB_CALLS"
for alvo in '-x' 'x;reboot' 'tv host' 'host:0' 'host:65536' '192.0.2.256' '192.0.2.01' 'host..example'; do
  if "$helper" "$alvo" check; then echo "aceitou alvo invalido: $alvo" >&2; exit 1; fi
done
if "$helper" -s --help check; then echo 'aceitou serial invalido' >&2; exit 1; fi
[ ! -s "$SDB_CALLS" ]
echo 'PASS: SDB mock, selecao de alvo, sessao, logs e CLI legada'
