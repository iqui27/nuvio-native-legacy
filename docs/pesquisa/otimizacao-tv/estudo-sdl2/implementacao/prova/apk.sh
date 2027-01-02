#!/bin/bash
export NUVIO_ANDROID_OFFLINE=1 NUVIO_APK_LITE=1 NUVIO_BUILD_JOBS="${NUVIO_BUILD_JOBS:-6}"  # NUVIO_ANDROID_CACHE vem do ambiente
cd "$(dirname "$0")/fonte" && bash tools/android.sh --release-only
