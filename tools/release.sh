#!/usr/bin/env bash
# Cut a firmware release: build, hash, write a manifest, create the GitHub
# Release. Usage: TAG=v1.1.0 GITHUB_TOKEN=... ./tools/release.sh
set -euo pipefail
cd "$(dirname "$0")/.."

REPO=${REPO:-ahmed-m-elgammal/smart-calculator}
TAG=${TAG:-}
[ -n "$TAG" ] || { echo "set TAG, e.g. TAG=v1.1.0 $0"; exit 1; }

VERSION=$(sed -n 's/#define CALC_VERSION "\(.*\)"/\1/p' firmware/ai_calculator/src/config.h)
BIN=build/esp32/ai_calculator.ino.bin
MANIFEST=build/manifest.json

./tools/build.sh esp32
SHA=$(sha256sum "$BIN" | cut -d' ' -f1)
URL="https://github.com/$REPO/releases/download/$TAG/ai_calculator.ino.bin"

cat > "$MANIFEST" <<JSON
{
  "version": "$VERSION",
  "url": "$URL",
  "sha256": "$SHA",
  "size": $(stat -c %s "$BIN")
}
JSON

echo "version $VERSION"
echo "sha256  $SHA"
echo "manifest $MANIFEST"
cat "$MANIFEST"

if [ -z "${GITHUB_TOKEN:-}" ]; then
  cat <<HINT

No GITHUB_TOKEN, so nothing was uploaded. To publish by hand:

curl -sS -X POST -H "Authorization: Bearer \$GITHUB_TOKEN" \\
  https://api.github.com/repos/$REPO/releases \\
  -d '{"tag_name":"$TAG","name":"$TAG","draft":false}'

curl -sS -X POST -H "Authorization: Bearer \$GITHUB_TOKEN" \\
  -H "Content-Type: application/octet-stream" --data-binary @"$BIN" \\
  "https://uploads.github.com/repos/$REPO/releases/\$ID/assets?name=ai_calculator.ino.bin"

then upload $MANIFEST the same way with name=manifest.json.
HINT
  exit 0
fi

REL=$(curl -sS -X POST -H "Authorization: Bearer $GITHUB_TOKEN" \
  -H "Accept: application/vnd.github+json" \
  https://api.github.com/repos/$REPO/releases \
  -d "{\"tag_name\":\"$TAG\",\"name\":\"$TAG\",\"draft\":false}")
ID=$(jq -r .id <<<"$REL")
[ "$ID" != "null" ] || { echo "$REL"; exit 1; }

for pair in "$BIN:ai_calculator.ino.bin" "$MANIFEST:manifest.json"; do
  f=${pair%%:*}; name=${pair##*:}
  curl -sS -X POST -H "Authorization: Bearer $GITHUB_TOKEN" \
    -H "Content-Type: application/octet-stream" --data-binary @"$f" \
    "https://uploads.github.com/repos/$REPO/releases/$ID/assets?name=$name" >/dev/null
  echo "uploaded $name"
done

echo "release $TAG is live: https://github.com/$REPO/releases/tag/$TAG"
