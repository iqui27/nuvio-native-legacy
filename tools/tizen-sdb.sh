#!/bin/bash
# Shared SDB discovery, target validation and .tpk diagnostics.
set -euo pipefail

usage() {
  echo "uso: $0 [-s serial|ip[:porta]] {check|devices|log|diag}" >&2
}

die() { echo "tizen-sdb: $*" >&2; exit 1; }

find_sdb() {
  if [ -n "${SDB_BIN:-}" ] && [ -x "$SDB_BIN" ]; then
    printf '%s\n' "$SDB_BIN"
    return
  fi
  if command -v sdb >/dev/null 2>&1; then
    command -v sdb
    return
  fi
  if [ -x "${TIZEN_SDK:-$HOME/tizen-studio}/tools/sdb" ]; then
    printf '%s\n' "${TIZEN_SDK:-$HOME/tizen-studio}/tools/sdb"
    return
  fi
  die "sdb nao encontrado. Defina SDB_BIN ou TIZEN_SDK."
}

valid_serial() {
  [[ "$1" != -* && "$1" =~ ^[A-Za-z0-9._:-]+$ ]]
}

normalize_target() {
  local target="$1" host port
  [ -n "$target" ] || die "alvo vazio"
  valid_serial "$target" || die "alvo invalido: $target"
  if [[ "$target" =~ ^([^:]+):([0-9]+)$ ]]; then
    host="${BASH_REMATCH[1]}"; port=$((10#${BASH_REMATCH[2]}))
    [ "$port" -ge 1 ] && [ "$port" -le 65535 ] || die "porta invalida: $target"
    [[ "$host" =~ ^([0-9]{1,3}\.){3}[0-9]{1,3}$ ]] && {
      local octet
      IFS=. read -r -a octets <<< "$host"
      for octet in "${octets[@]}"; do [ "$octet" -le 255 ] || die "host invalido: $target"; done
    }
    printf '%s:%d\n' "$host" "$port"
  elif [[ "$target" =~ ^([0-9]{1,3}\.){3}[0-9]{1,3}$ ]]; then
    local octet
    IFS=. read -r -a octets <<< "$target"
    for octet in "${octets[@]}"; do
      [ "$octet" = "${octet#0}" ] || [ "$octet" = 0 ] || die "host invalido: $target"
      [ "$octet" -le 255 ] || die "host invalido: $target"
    done
    printf '%s:26101\n' "$target"
  elif [[ "$target" == *.* ]]; then
    [[ "$target" =~ ^[A-Za-z0-9]([A-Za-z0-9-]*[A-Za-z0-9])?(\.[A-Za-z0-9]([A-Za-z0-9-]*[A-Za-z0-9])?)+$ ]] ||
      die "host invalido: $target"
    printf '%s\n' "$target"
  else
    printf '%s\n' "$target"
  fi
}

serial_status() {
  local serial="$1" rows
  rows="$("$SDB" devices)"
  grep -qE "^${serial}"$'\t'"device([[:space:]]|$)" <<<"$rows"
}

SDB="$(find_sdb)"
TARGET=
while [ "$#" -gt 0 ]; do
  case "$1" in
    -s|--serial) [ "$#" -ge 2 ] || die "-s exige um serial"; TARGET="$(normalize_target "$2")"; shift 2 ;;
    -h|--help) usage; exit 0 ;;
    -*) usage; exit 2 ;;
    *) break ;;
  esac
done
if [ -z "$TARGET" ] && [ "$#" -gt 0 ] && [ "$1" != devices ]; then
  case "$1" in
    check|log|diag) ;;
    *) TARGET="$(normalize_target "$1")"; shift ;;
  esac
fi
COMMAND="${1:-check}"
[ "$#" -le 1 ] || die "argumentos extras"
if [ -z "$TARGET" ] && [ "$COMMAND" = check ]; then
  mapfile -t online < <("$SDB" devices | awk -F '\t' '$2 == "device" { print $1 }')
  [ "${#online[@]}" -eq 1 ] || die "informe -s serial ou um alvo ip:porta"
  TARGET="${online[0]}"
fi
if [ "$COMMAND" != devices ] && [ -z "$TARGET" ]; then
  usage; exit 2
fi

case "$COMMAND" in
  devices) exec "$SDB" devices ;;
  check)
    if [[ "$TARGET" == *:* && "$TARGET" =~ :[0-9]+$ ]]; then
      "$SDB" connect "$TARGET" >/dev/null 2>&1 || die "nao conectou em $TARGET"
    fi
    serial_status "$TARGET" || die "alvo offline ou ausente: $TARGET"
    printf '%s\n' "$TARGET"
    ;;
  log|diag)
    [ "$COMMAND" = diag ] && mode=diag || mode=log
    "$SDB" connect "$TARGET" >/dev/null 2>&1 || true
    serial_status "$TARGET" || die "alvo offline ou ausente: $TARGET"
    if [ "$mode" = diag ]; then
      exec "$SDB" -s "$TARGET" dlog
    fi
    exec "$SDB" -s "$TARGET" dlog
    ;;
  *) usage; exit 2 ;;
esac
