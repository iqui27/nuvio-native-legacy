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
  -s) [ "$3" = dlog ] || exit 2
      if [ -n "${SDB_DLOG_BODY+x}" ]; then printf '%s' "$SDB_DLOG_BODY"; else printf 'system log\nNV-DIAG info\n'; fi
      exit "${SDB_DLOG_STATUS:-0}" ;;
  *) exit 2 ;;
esac
MOCK
chmod +x "$T/bin/sdb"
unset SDB SDB_BIN TIZEN_SDK
helper="$RAIZ/tools/tizen-sdb.sh"
legacy="$RAIZ/tools/tizen-log.sh"
cd "$T"

no_match() {
  local pattern="$1" file="$2" label="$3"
  if grep -qE "$pattern" "$file"; then
    echo "$label ($file)" >&2
    exit 1
  fi
}

printf 'OTHER\tdevice\tTV\n192.0.2.10:26101\tdevice\tSamsung\n' > "$SDB_DEVICES"
"$helper" 192.0.2.10 log > "$T/output"
grep -qx -- '-s 192.0.2.10:26101 dlog' "$SDB_CALLS"
grep -qx 'system log' "$T/output"
: > "$SDB_CALLS"
"$helper" -s OTHER diag > "$T/output"
grep -qx -- '-s OTHER dlog' "$SDB_CALLS"
grep -qx 'NV-DIAG info' "$T/output"
no_match '^system log$' "$T/output" 'diag nao filtrou system log'
no_match '^connect ' "$SDB_CALLS" 'diag chamou connect para serial USB'
if "$helper" check; then echo 'aceitou alvo ambiguo' >&2; exit 1; fi
if SDB_DLOG_STATUS=7 "$helper" -s OTHER diag; then echo 'ocultou falha do dlog' >&2; exit 1; fi
SDB_DLOG_BODY=$'system log only\n' "$helper" -s OTHER diag > "$T/empty-diag"
[ ! -s "$T/empty-diag" ]

bash "$legacy" 192.0.2.10 > "$T/output"
log=$(sed -n 's/^conectado\. Gravando em \([^ ]*\) .*/\1/p' "$T/output")
[ -n "$log" ] && grep -qx 'NV-DIAG info' "$log"
no_match 'system log' "$log" 'tizen-log padrao nao filtrou system log'
bash "$legacy" 192.0.2.10 tudo > "$T/output"
log=$(sed -n 's/^conectado\. Gravando em \([^ ]*\) .*/\1/p' "$T/output")
grep -qx 'system log' "$log"

printf 'OTHER\tdevice\tTV\n192.0.2.10:26101\toffline\tSamsung\n' > "$SDB_DEVICES"
: > "$SDB_CALLS"
if bash "$legacy" 192.0.2.10; then echo 'aceitou alvo offline com outra TV online' >&2; exit 1; fi
grep -qx 'connect 192.0.2.10:26101' "$SDB_CALLS"
no_match 'dlog' "$SDB_CALLS" 'chamou dlog para alvo offline'
[ "$("$helper" check)" = OTHER ]

printf 'tv.local\tdevice\tTV\n' > "$SDB_DEVICES"
: > "$SDB_CALLS"
[ "$("$helper" tv.local check)" = 'tv.local' ]
grep -qx 'connect tv.local' "$SDB_CALLS"
: > "$SDB_CALLS"
bash "$legacy" tv.local > "$T/output"
grep -qx 'connect tv.local' "$SDB_CALLS"

printf '192X0X2X10:26101\tdevice\tFake\n' > "$SDB_DEVICES"
if "$helper" 192.0.2.10 check >/dev/null 2>&1; then
  echo 'serial_status tratou ponto como curinga de regex' >&2; exit 1
fi

printf 'tv.example:26200\tdevice\tTV\n' > "$SDB_DEVICES"
[ "$("$helper" tv.example:26200 check)" = 'tv.example:26200' ]
[ "$("$helper" tv.example:026200 check 2>/dev/null || true)" = 'tv.example:26200' ]
: > "$SDB_CALLS"
for alvo in '-x' 'x;reboot' 'tv host' 'host:0' 'host:65536' '192.0.2.256' '192.0.2.01' 'host..example'; do
  if "$helper" "$alvo" check; then echo "aceitou alvo invalido: $alvo" >&2; exit 1; fi
done
if "$helper" -s --help check; then echo 'aceitou serial invalido' >&2; exit 1; fi
[ ! -s "$SDB_CALLS" ]
env -u SDB_BIN -u TIZEN_SDK PATH=/bin:/usr/bin "$helper" --help >/dev/null 2>&1
echo 'PASS: SDB mock, selecao de alvo, sessao, logs e CLI legada'
