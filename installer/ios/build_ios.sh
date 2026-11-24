#!/bin/bash
# Builds SoftSpoken for iPhone/iPad: an app with the SoftSpoken AUv3 plug-in inside it.
#
# Usage:
#   TEAM_ID=ABCDE12345 ./installer/ios/build_ios.sh            # install on a connected device / make an .ipa
#   TEAM_ID=ABCDE12345 METHOD=app-store ./installer/ios/build_ios.sh   # .ipa for TestFlight / App Store
#
# TEAM_ID is your 10-character Apple Developer Team ID (Xcode > Settings > Accounts, or
# developer.apple.com > Membership). A free Apple ID works for METHOD=development on your own devices.
set -euo pipefail

: "${TEAM_ID:?Set TEAM_ID to your Apple Developer Team ID}"
METHOD="${METHOD:-development}"          # development | ad-hoc | app-store
HERE="$(cd "$(dirname "$0")" && pwd)"
ROOT="$(cd "$HERE/../.." && pwd)"
cd "$ROOT"

cmake -B build-ios -G Xcode -DCMAKE_SYSTEM_NAME=iOS \
      -DCMAKE_XCODE_ATTRIBUTE_DEVELOPMENT_TEAM="$TEAM_ID" \
      -DCMAKE_XCODE_ATTRIBUTE_CODE_SIGN_STYLE=Automatic

xcodebuild archive -project build-ios/SoftSpoken.xcodeproj -scheme SoftSpoken_Standalone \
           -configuration Release -destination "generic/platform=iOS" \
           -archivePath build-ios/SoftSpoken.xcarchive -allowProvisioningUpdates

sed -e "s/__METHOD__/$METHOD/" -e "s/__TEAM__/$TEAM_ID/" "$HERE/ExportOptions.plist" > build-ios/ExportOptions.plist
xcodebuild -exportArchive -archivePath build-ios/SoftSpoken.xcarchive \
           -exportOptionsPlist build-ios/ExportOptions.plist -exportPath dist/ios -allowProvisioningUpdates

echo "Done: dist/ios/SoftSpoken.ipa"
echo "Install on a device: open Xcode > Window > Devices and Simulators, select the device, and drag the .ipa"
echo "onto 'Installed Apps' (development / ad-hoc), or upload it to TestFlight (app-store)."
