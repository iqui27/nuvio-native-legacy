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

valid_ipv4() {
  local host="$1" octet
  [[ "$host" =~ ^([0-9]{1,3}\.){3}[0-9]{1,3}$ ]] || return 1
  local -a octets
  IFS=. read -r -a octets <<< "$host"
  for octet in "${octets[@]}"; do
    [ "$octet" = "${octet#0}" ] || [ "$octet" = 0 ] || return 1
    [ "$octet" -le 255 ] || return 1
  done
}

valid_hostname() {
  [[ "$1" =~ ^[A-Za-z0-9]([A-Za-z0-9-]*[A-Za-z0-9])?(\.[A-Za-z0-9]([A-Za-z0-9-]*[A-Za-z0-9])?)*$ ]]
}

valid_dotted_hostname() {
  [[ "$1" == *.* && ! "$1" =~ ^[0-9.]+$ ]] && valid_hostname "$1"
}

valid_short_hostname() {
  [[ ! "$1" =~ ^[0-9]+$ ]] && valid_hostname "$1"
}

normalize_target() {
  local target="$1" host port
  [ -n "$target" ] || die "alvo vazio"
  valid_serial "$target" || die "alvo invalido: $target"
  if [[ "$target" =~ ^([^:]+):([0-9]+)$ ]]; then
    host="${BASH_REMATCH[1]}"; port=$((10#${BASH_REMATCH[2]}))
    [ "$port" -ge 1 ] && [ "$port" -le 65535 ] || die "porta invalida: $target"
    if [[ "$host" =~ ^[0-9.]+$ ]]; then
      valid_ipv4 "$host" || die "host invalido: $target"
    else
      valid_hostname "$host" || die "host invalido: $target"
    fi
    printf '%s:%d\n' "$host" "$port"
  elif valid_ipv4 "$target"; then
    printf '%s:26101\n' "$target"
  elif [[ "$target" == *.* ]]; then
    valid_dotted_hostname "$target" || die "host invalido: $target"
    printf '%s:26101\n' "$target"
  elif [[ "$target" == *:* ]]; then
    die "alvo invalido: $target"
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
  awk -v s="$serial" 'NF >= 2 && $1 == s && $2 == "device" { found = 1 } END { exit !found }' <<<"$rows"
}

serial_present() {
  local serial="$1" rows
  rows="$("$SDB" devices)"
  awk -v s="$serial" 'NF >= 2 && $1 == s { found = 1 } END { exit !found }' <<<"$rows"
}

connect_target() {
  local fail_die="${1:-1}" connect_addr="${2:-$TARGET}" out resolved
  if ! out="$("$SDB" connect "$connect_addr" 2>&1)"; then
    [ "$fail_die" -eq 0 ] || die "nao conectou em $connect_addr"
    return 0
  fi
  if serial_status "$connect_addr"; then
    TARGET="$connect_addr"
  elif ! serial_status "$TARGET"; then
    resolved="$(printf '%s\n' "$out" | sed -nE 's/.*connected to ([^[:space:]]+).*/\1/p' | tail -n 1)"
    if [ -n "$resolved" ] && valid_serial "$resolved" && serial_status "$resolved"; then
      TARGET="$resolved"
    fi
  fi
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
  online_raw="$("$SDB" devices | awk 'NF >= 2 && $2 == "device" { print $1 }')"
  online_count=0
  online_first=
  while IFS= read -r dev; do
    if [ -n "$dev" ]; then
      online_count=$((online_count + 1))
      if [ "$online_count" -eq 1 ]; then
        online_first="$dev"
      fi
    fi
  done <<<"$online_raw"
  [ "$online_count" -eq 1 ] || die "informe -s serial ou um alvo ip:porta"
  TARGET="$online_first"
fi
if [ "$COMMAND" != devices ] && [ -z "$TARGET" ]; then
  usage; exit 2
fi

DIAG_FILTER='NV-DIAG|NV-ERRO|\[arranque\]|\[mem\]|\[fios\]|\[tex\]|\[video\]|\[dados\]|\[t\]|\[desc\]|FPS=|Aborted|RuntimeError|OOM'

case "$COMMAND" in
  devices) exec "$SDB" devices ;;
  check)
    if is_network_target "$TARGET"; then
      connect_target 1
    elif ! serial_present "$TARGET" && valid_short_hostname "$TARGET"; then
      connect_target 1 "${TARGET}:26101"
    fi
    serial_status "$TARGET" || die "alvo offline ou ausente: $TARGET"
    printf '%s\n' "$TARGET"
    ;;
  log|diag)
    if is_network_target "$TARGET"; then
      connect_target 0
    elif ! serial_present "$TARGET" && valid_short_hostname "$TARGET"; then
      connect_target 0 "${TARGET}:26101"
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
