#!/bin/bash
# Builds SoftSpoken-<version>-macOS.pkg from a Release build.
# Run from the SoftSpoken folder after:  cmake -B build -G Xcode && cmake --build build --config Release
#
# Optional signing / notarization (needs a paid Apple Developer account):
#   APP_CERT="Developer ID Application: Your Name (TEAMID)"
#   INST_CERT="Developer ID Installer: Your Name (TEAMID)"
#   NOTARY_PROFILE="softspoken-notary"   # created once with: xcrun notarytool store-credentials softspoken-notary
set -euo pipefail

VERSION="1.0.0"
HERE="$(cd "$(dirname "$0")" && pwd)"
ROOT="$(cd "$HERE/../.." && pwd)"
ART="${BUILD_DIR:-$ROOT/build}/SoftSpoken_artefacts/Release"
OUT="$ROOT/dist"
STAGE="$(mktemp -d)"
trap 'rm -rf "$STAGE"' EXIT

for f in "$ART/AU/SoftSpoken.component" "$ART/VST3/SoftSpoken.vst3"; do
    [ -e "$f" ] || { echo "Missing $f - build Release first."; exit 1; }
done

mkdir -p "$STAGE/au" "$STAGE/vst3" "$STAGE/docs/Humble Bexar Audio" "$STAGE/pkgs" "$OUT"
cp -R "$ART/AU/SoftSpoken.component" "$STAGE/au/"
cp -R "$ART/VST3/SoftSpoken.vst3"    "$STAGE/vst3/"
cp "$ROOT/docs/SoftSpoken User Guide.pdf" "$STAGE/docs/Humble Bexar Audio/"

if [ -n "${APP_CERT:-}" ]; then
    echo "Signing plug-ins..."
    codesign --force --timestamp --options runtime --sign "$APP_CERT" "$STAGE/au/SoftSpoken.component"
    codesign --force --timestamp --options runtime --sign "$APP_CERT" "$STAGE/vst3/SoftSpoken.vst3"
fi

# Component packages. Plug-in bundles must not be "relocatable", or macOS may install them
# wherever an older copy happens to be instead of the Plug-Ins folder.
component_pkg () {   # name root install-location
    local plist="$STAGE/$1.plist"
    pkgbuild --analyze --root "$2" "$plist" >/dev/null
    /usr/libexec/PlistBuddy -c "Set :0:BundleIsRelocatable false" "$plist" 2>/dev/null || true
    pkgbuild --root "$2" --component-plist "$plist" \
             --identifier "com.humblebexar.softspoken.$1" --version "$VERSION" \
             --install-location "$3" "$STAGE/pkgs/SoftSpoken-$1.pkg"
}
component_pkg au   "$STAGE/au"   "/Library/Audio/Plug-Ins/Components"
component_pkg vst3 "$STAGE/vst3" "/Library/Audio/Plug-Ins/VST3"
pkgbuild --root "$STAGE/docs" --identifier "com.humblebexar.softspoken.docs" --version "$VERSION" \
         --install-location "/Applications" "$STAGE/pkgs/SoftSpoken-docs.pkg"

PKG="$OUT/SoftSpoken-$VERSION-macOS.pkg"
# (No arrays here: macOS's bash 3.2 treats an empty array as unbound under `set -u`.)
if [ -n "${INST_CERT:-}" ]; then
    productbuild --distribution "$HERE/distribution.xml" --resources "$HERE/resources" \
                 --package-path "$STAGE/pkgs" --sign "$INST_CERT" "$PKG"
else
    productbuild --distribution "$HERE/distribution.xml" --resources "$HERE/resources" \
                 --package-path "$STAGE/pkgs" "$PKG"
fi

if [ -n "${NOTARY_PROFILE:-}" ] && [ -n "${INST_CERT:-}" ]; then
    echo "Notarizing..."
    xcrun notarytool submit "$PKG" --keychain-profile "$NOTARY_PROFILE" --wait
    xcrun stapler staple "$PKG"
fi

echo "Created $PKG"
