#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
xcrun xcodebuild -project Kromka.xcodeproj -scheme Kromka \
  -configuration Release -destination 'generic/platform=iOS' \
  -derivedDataPath "$PWD/build/DerivedData" \
  CODE_SIGNING_ALLOWED=NO CODE_SIGNING_REQUIRED=NO build
printf '\nСборка без подписи завершена. Для экспорта откройте Xcode и выберите свою команду.\n'

