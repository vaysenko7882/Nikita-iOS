#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
PROJECT_ROOT="$PWD"
if [ ! -f Media/matter.bin ]; then
  gzip -d Media/matter.bin.gz
fi
shasum -a 256 -c SOURCE-SHA256.txt
OUTPUT="${KROMKA_OUTPUT_DIR:-$PROJECT_ROOT/build/ipa}"
mkdir -p "$OUTPUT"
OUTPUT="$(cd "$OUTPUT" && pwd)"

xcodebuild -version | tee "$OUTPUT/toolchain.txt"
xcrun --sdk iphoneos --show-sdk-version | tee -a "$OUTPUT/toolchain.txt"
xcrun clang++ -std=c++17 -O2 Tests/Play.cpp -o "$OUTPUT/KromkaPlay"
"$OUTPUT/KromkaPlay" | tee "$OUTPUT/game-tests.txt"

xcrun xcodebuild -project Kromka.xcodeproj -scheme Kromka \
  -configuration Release -sdk iphoneos -destination 'generic/platform=iOS' \
  -derivedDataPath "$OUTPUT/DerivedData" \
  ARCHS=arm64 ONLY_ACTIVE_ARCH=NO \
  CODE_SIGNING_ALLOWED=NO CODE_SIGNING_REQUIRED=NO CODE_SIGN_IDENTITY= \
  build 2>&1 | tee "$OUTPUT/xcodebuild.log"

APP="$OUTPUT/DerivedData/Build/Products/Release-iphoneos/Kromka.app"
test -x "$APP/Kromka"
test "$(xcrun lipo -archs "$APP/Kromka")" = arm64
xcrun vtool -show-build "$APP/Kromka" | tee "$OUTPUT/platform.txt"
grep -Eq 'platform[[:space:]]+IOS$' "$OUTPUT/platform.txt"
test -s "$APP/Media/matter.bin"
test -s "$APP/Media/glyphs.raw"
test -s "$APP/PrivacyInfo.xcprivacy"
if codesign -dv "$APP" 2>/dev/null; then
  echo 'Expected an unsigned application.' >&2
  exit 1
fi

STAGING="$(mktemp -d "$OUTPUT/package.XXXXXX")"
trap 'rm -rf "$STAGING"' EXIT
mkdir "$STAGING/Payload"
ditto "$APP" "$STAGING/Payload/Kromka.app"
(
  cd "$STAGING"
  ditto -c -k --norsrc --keepParent Payload "$OUTPUT/Kromka-unsigned.ipa"
)
export KROMKA_BUILD_APP="$APP"
export KROMKA_BUILD_OUTPUT="$OUTPUT"
python3 - <<'PY'
import json, os, pathlib, plistlib, zipfile
out = pathlib.Path(os.environ['KROMKA_BUILD_OUTPUT'])
app = pathlib.Path(os.environ['KROMKA_BUILD_APP'])
with (app / 'Info.plist').open('rb') as f:
    info = plistlib.load(f)
with zipfile.ZipFile(out / 'Kromka-unsigned.ipa') as z:
    assert z.testzip() is None
    assert 'Payload/Kromka.app/Kromka' in z.namelist()
    assert not any('_CodeSignature/' in n or n.endswith('embedded.mobileprovision') for n in z.namelist())
metadata = {
    'name': info['CFBundleDisplayName'],
    'bundle_identifier': info['CFBundleIdentifier'],
    'version': info['CFBundleShortVersionString'],
    'build': info['CFBundleVersion'],
    'minimum_ios': info['MinimumOSVersion'],
    'platform': info['DTPlatformName'],
    'architecture': 'arm64',
    'signed': False,
    'commit': os.environ.get('GITHUB_SHA'),
    'run_url': f"https://github.com/{os.environ.get('GITHUB_REPOSITORY', '')}/actions/runs/{os.environ.get('GITHUB_RUN_ID', '')}",
}
assert metadata['platform'] == 'iphoneos'
(out / 'Build.json').write_text(json.dumps(metadata, ensure_ascii=False, indent=2) + '\n')
print(json.dumps(metadata, ensure_ascii=False, indent=2))
PY
(
  cd "$OUTPUT"
  shasum -a 256 Kromka-unsigned.ipa > Kromka-unsigned.ipa.sha256
)
echo "IPA: $OUTPUT/Kromka-unsigned.ipa"
