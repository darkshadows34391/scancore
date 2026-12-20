#!/usr/bin/env bash
# Pick the Android signing key for this fork.
# Secrets win when all four are set; otherwise every build uses the
# committed sideload keystore so one APK installs over the last.
set -euo pipefail

root=$(cd "$(dirname "$0")/../.." && pwd)
out=${1:-"$RUNNER_TEMP/scancore-android.keystore"}

if [ -n "${ANDROID_KEYSTORE_BASE64:-}" ] && [ -n "${ANDROID_KEYSTORE_PASSWORD:-}" ] \
   && [ -n "${ANDROID_KEY_ALIAS:-}" ] && [ -n "${ANDROID_KEY_PASSWORD:-}" ]; then
  echo "$ANDROID_KEYSTORE_BASE64" | base64 -d > "$out"
  export SCANCORE_KEYSTORE="$out"
  export SCANCORE_KEYSTORE_ALIAS="$ANDROID_KEY_ALIAS"
  export SCANCORE_KEYSTORE_STORE_PASS="$ANDROID_KEYSTORE_PASSWORD"
  export SCANCORE_KEYSTORE_KEY_PASS="$ANDROID_KEY_PASSWORD"
  echo "Signing with the repository Android keystore secret."
else
  export SCANCORE_KEYSTORE="$root/android/fork-debug.keystore"
  export SCANCORE_KEYSTORE_ALIAS=androiddebugkey
  export SCANCORE_KEYSTORE_STORE_PASS=android
  export SCANCORE_KEYSTORE_KEY_PASS=android
  echo "Signing with android/fork-debug.keystore."
fi

test -s "$SCANCORE_KEYSTORE"
export QT_ANDROID_KEYSTORE_PATH="$SCANCORE_KEYSTORE"
export QT_ANDROID_KEYSTORE_ALIAS="$SCANCORE_KEYSTORE_ALIAS"
export QT_ANDROID_KEYSTORE_STORE_PASS="$SCANCORE_KEYSTORE_STORE_PASS"
export QT_ANDROID_KEYSTORE_KEY_PASS="$SCANCORE_KEYSTORE_KEY_PASS"

if [ -n "${GITHUB_ENV:-}" ]; then
  {
    echo "SCANCORE_KEYSTORE=$SCANCORE_KEYSTORE"
    echo "SCANCORE_KEYSTORE_ALIAS=$SCANCORE_KEYSTORE_ALIAS"
    echo "SCANCORE_KEYSTORE_STORE_PASS=$SCANCORE_KEYSTORE_STORE_PASS"
    echo "SCANCORE_KEYSTORE_KEY_PASS=$SCANCORE_KEYSTORE_KEY_PASS"
    echo "QT_ANDROID_KEYSTORE_PATH=$QT_ANDROID_KEYSTORE_PATH"
    echo "QT_ANDROID_KEYSTORE_ALIAS=$QT_ANDROID_KEYSTORE_ALIAS"
    echo "QT_ANDROID_KEYSTORE_STORE_PASS=$QT_ANDROID_KEYSTORE_STORE_PASS"
    echo "QT_ANDROID_KEYSTORE_KEY_PASS=$QT_ANDROID_KEYSTORE_KEY_PASS"
  } >> "$GITHUB_ENV"
fi
