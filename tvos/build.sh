#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
export PATH="$PATH:/opt/homebrew/bin"
target="${1:-appletvsimulator}"
action="${2:-build}"
if [[ "$action" != build && "$action" != build-for-testing ]]; then
  echo 'Ação esperada: build ou build-for-testing' >&2
  exit 2
fi
case "$target" in
  test) ;;
  appletvsimulator*) destination='generic/platform=tvOS Simulator' ;;
  appletvos*) destination='generic/platform=tvOS' ;;
  *) echo 'Uso: bash tvos/build.sh [test|appletvsimulator|appletvos] [build|build-for-testing]' >&2; exit 2 ;;
esac

python3 -I prepare.py
mkdir -p .build
if [[ "$target" == test ]]; then
  xcrun --sdk macosx swiftc -swift-version 6 -warnings-as-errors \
    -import-objc-header ../src/nv_tokens.h Sources/Catalog.swift \
    Sources/Navigation.swift Sources/NuvioTokens.swift Tests/main.swift -o .build/check
  .build/check
  exit
fi

xcodegen generate --spec project.yml
xcodebuild -project NuvioTV.xcodeproj -scheme NuvioTV -configuration Debug \
  -sdk "$target" -destination "$destination" -derivedDataPath "$PWD/.build/$target" \
  CODE_SIGNING_ALLOWED=NO CODE_SIGNING_REQUIRED=NO "$action"
