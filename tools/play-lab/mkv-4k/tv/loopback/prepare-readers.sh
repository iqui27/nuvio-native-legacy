#!/bin/bash
set -euo pipefail
umask 077
repo=$(cd "${1:-.}" && pwd -P)
cd "$(dirname "$0")"
old=2a9862df67980cd5a7cbc6fd9a19b5205d1d11f8
new=e6163cf8a3924e11fc53259d19aab275efc82bba
sources=android/app/src/main/java/space/nuvio/nativelegacy
mkdir before fixed common
git -C "$repo" show "$old:$sources/ParaleloDataSource.kt" >before/ParaleloDataSource.kt
git -C "$repo" show "$new:$sources/ParaleloDataSource.kt" >fixed/ParaleloDataSource.kt
for name in PassivoMedidor MediaHttpBudget ThumbnailTimeline ProgressiveBodyReader ExtratoresSemRange; do
    file="$sources/$name.kt"
    git -C "$repo" diff --quiet "$old" "$new" -- "$file"
    git -C "$repo" show "$new:$file" >"common/$name.kt"
done
cat >common/AudioFeedDiagnostics.kt <<'EOF'
package space.nuvio.nativelegacy
internal object AudioFeedDiagnostics { @Volatile var enabled = false }
EOF
shasum -a 256 before/*.kt fixed/*.kt common/*.kt >readers.sha256
