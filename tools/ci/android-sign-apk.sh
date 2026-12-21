#!/usr/bin/env bash
# Align, sign and verify an APK with the key chosen by android-keystore.sh.
set -euo pipefail

apk=${1:?apk path}
test -n "${SCANCORE_KEYSTORE:-}"
tools="$ANDROID_HOME/build-tools/37.0.0"
aligned=$(mktemp --suffix=.apk)
"$tools/zipalign" -f -p 4 "$apk" "$aligned"
"$tools/apksigner" sign \
  --ks "$SCANCORE_KEYSTORE" \
  --ks-key-alias "$SCANCORE_KEYSTORE_ALIAS" \
  --ks-pass "pass:$SCANCORE_KEYSTORE_STORE_PASS" \
  --key-pass "pass:$SCANCORE_KEYSTORE_KEY_PASS" \
  --out "$apk" \
  "$aligned"
rm -f "$aligned"

"$tools/apksigner" verify --verbose --print-certs "$apk"
want=$(keytool -list -v -keystore "$SCANCORE_KEYSTORE" -alias "$SCANCORE_KEYSTORE_ALIAS" \
  -storepass "$SCANCORE_KEYSTORE_STORE_PASS" | awk '/SHA256:/{print $NF; exit}')
got=$("$tools/apksigner" verify --print-certs "$apk" | awk '/certificate SHA-256 digest:/{print $NF; exit}')
# apksigner prints the digest without colons.
want_flat=$(echo "$want" | tr -d ':' | tr 'A-F' 'a-f')
got_flat=$(echo "$got" | tr -d ':' | tr 'A-F' 'a-f')
if [ -z "$want_flat" ] || [ "$want_flat" != "$got_flat" ]; then
  echo "APK certificate $got does not match the signing keystore $want" >&2
  exit 1
fi
echo "APK signed with the expected certificate $want"
