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

is_network_target() {
  [[ "$1" =~ :[0-9]+$ || "$1" == *.* ]]
}

serial_status() {
  local serial="$1" rows
  rows="$("$SDB" devices)"
  awk -F '\t' -v s="$serial" '$1 == s && $2 == "device" { found = 1 } END { exit !found }' <<<"$rows"
}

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
case "$COMMAND" in
  devices|check|log|diag) ;;
  *) usage; exit 2 ;;
esac
if [ "$COMMAND" != devices ] && [ "$COMMAND" != check ] && [ -z "$TARGET" ]; then
  usage; exit 2
fi

SDB="$(find_sdb)"
if [ -z "$TARGET" ] && [ "$COMMAND" = check ]; then
  mapfile -t online < <("$SDB" devices | awk -F '\t' '$2 == "device" { print $1 }')
  [ "${#online[@]}" -eq 1 ] || die "informe -s serial ou um alvo ip:porta"
  TARGET="${online[0]}"
fi
if [ "$COMMAND" != devices ] && [ -z "$TARGET" ]; then
  usage; exit 2
fi

DIAG_FILTER='NV-DIAG|NV-ERRO|\[arranque\]|\[mem\]|\[fios\]|\[tex\]|\[video\]|\[dados\]|\[t\]|\[desc\]|FPS=|Aborted|RuntimeError|OOM'

case "$COMMAND" in
  devices) exec "$SDB" devices ;;
  check)
    if is_network_target "$TARGET"; then
      "$SDB" connect "$TARGET" >/dev/null 2>&1 || die "nao conectou em $TARGET"
    fi
    serial_status "$TARGET" || die "alvo offline ou ausente: $TARGET"
    printf '%s\n' "$TARGET"
    ;;
  log|diag)
    if is_network_target "$TARGET"; then
      "$SDB" connect "$TARGET" >/dev/null 2>&1 || true
    fi
    serial_status "$TARGET" || die "alvo offline ou ausente: $TARGET"
    if [ "$COMMAND" = diag ]; then
      set +e
      "$SDB" -s "$TARGET" dlog 2>&1 | grep --line-buffered -E "$DIAG_FILTER"
      rc=("${PIPESTATUS[@]}")
      set -e
      [ "${rc[0]}" -eq 0 ] || exit "${rc[0]}"
      [ "${rc[1]}" -le 1 ] || exit "${rc[1]}"
      exit 0
    fi
    exec "$SDB" -s "$TARGET" dlog
    ;;
  *) usage; exit 2 ;;
esac
