#!/bin/bash
# Isolated test of the production UITableViewCell with synthetic profile slots.
set -euo pipefail
out="${1:?output directory required}"
app="$out/InboxRows.app"
mkdir -p "$app"
cat > "$out/expected.txt" <<'EXPECT'
Five chat rows. The first two share one title but have different owner colors and names.
Switching to profiles hides the owner slot and badge on all five reused cells.
Dark profiles switch back to chats at 320 pt. Long text must truncate without touching
the time or badge. The small profile circle must stay on the owner line.
No animation between these states is requested. Colored slots stand in for live photos.
EXPECT
python3 - "$app" <<'PY'
import plistlib, pathlib, sys
p=dict(CFBundleIdentifier='com.codegram.InboxRows', CFBundleName='InboxRows',
       CFBundleExecutable='InboxRows', CFBundlePackageType='APPL', CFBundleVersion='1',
       CFBundleShortVersionString='1.0', MinimumOSVersion='26.0', UIDeviceFamily=[1],
       UILaunchScreen={}, UIApplicationSceneManifest={'UIApplicationSupportsMultipleScenes': False})
pathlib.Path(sys.argv[1], 'Info.plist').write_bytes(plistlib.dumps(p))
PY
xcrun --sdk iphonesimulator swiftc -parse-as-library -warnings-as-errors \
    -target "$(uname -m)-apple-ios26.0-simulator" -sdk "$(xcrun --sdk iphonesimulator --show-sdk-path)" \
    submodules/TelegramUI/Components/PeerInfo/PeerInfoScreen/Sources/CodeGramInboxCell.swift \
    tools/nikita/tests/InboxRowHarness.swift -o "$app/InboxRows"
codesign --force --sign - "$app"
read -r device runtime <<< "$(xcrun simctl list runtimes -j | python3 -c '
import json,sys
entries = [(r["version"], d["identifier"], r["identifier"]) for r in json.load(sys.stdin)["runtimes"]
           if r.get("isAvailable") and r.get("platform")=="iOS" and int(r["version"].split(".")[0])>=26
           for d in r["supportedDeviceTypes"] if d["name"] in ("iPhone 17 Pro", "iPhone 18 Pro", "iPhone 16 Pro")]
print(*max(entries)[1:])')"
sim=$(xcrun simctl create "Inbox Rows ${GITHUB_RUN_ID:-local}" "$device" "$runtime")
rec=""
cleanup() {
  if [[ -n "$rec" ]]; then kill -INT "$rec" || true; wait "$rec" || true; fi
  xcrun simctl shutdown "$sim" || true
  xcrun simctl delete "$sim" || true
}
trap cleanup EXIT
xcrun simctl boot "$sim"
xcrun simctl bootstatus "$sim" -b
xcrun simctl install "$sim" "$app"
docs="$(xcrun simctl get_app_container "$sim" com.codegram.InboxRows data)/Documents"
xcrun simctl io "$sim" recordVideo --codec=h264 --force "$out/rows.mp4" > "$out/recording.log" 2>&1 &
rec=$!
for i in {1..100}; do if grep -q 'Recording started' "$out/recording.log"; then break; fi; sleep .1; done
grep -q 'Recording started' "$out/recording.log"
xcrun simctl launch "$sim" com.codegram.InboxRows
for phase in chats-light accounts-light accounts-dark chats-dark; do
  for i in {1..150}; do if [[ -f "$docs/phase" ]] && grep -qx "$phase" "$docs/phase"; then break; fi; sleep .2; done
  grep -qx "$phase" "$docs/phase"
  sleep .5
  xcrun simctl io "$sim" screenshot "$out/$phase.png"
  touch "$docs/$phase"
  echo "Passed: $phase"
done
kill -INT "$rec"; wait "$rec"; rec=""
