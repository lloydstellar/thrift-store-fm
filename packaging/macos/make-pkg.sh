#!/bin/sh
# Builds the macOS installer: Thrift-Store-FM-<version>-macOS.pkg with three
# parts the user can pick (VST3, AU, standalone app). The package is not signed
# or notarized; INSTALL.txt and the manual explain how to open it.
#
#   packaging/macos/make-pkg.sh <artefacts dir> <version> <output dir>
#   e.g. packaging/macos/make-pkg.sh build/ThriftStoreFM_artefacts/Release 1.0.0 dist
#
# Runs on macOS only (pkgbuild, productbuild, codesign).
set -eu

ART=$1
VERSION=$2
OUT=$3
HERE=$(cd "$(dirname "$0")" && pwd)
WORK=$(mktemp -d)
trap 'rm -rf "$WORK"' EXIT
mkdir -p "$OUT"

# part id, bundle, install location
set -- \
    vst3 "$ART/VST3/Thrift Store FM.vst3" "/Library/Audio/Plug-Ins/VST3" \
    au "$ART/AU/Thrift Store FM.component" "/Library/Audio/Plug-Ins/Components" \
    app "$ART/Standalone/Thrift Store FM.app" "/Applications"

while [ $# -gt 0 ]; do
    id=$1 bundle=$2 dest=$3
    shift 3
    root="$WORK/root-$id"
    mkdir -p "$root"
    ditto "$bundle" "$root/$(basename "$bundle")"
    # Apple Silicon only runs signed code; an ad-hoc signature is enough for
    # an unsigned release
    codesign --force --deep --sign - "$root/$(basename "$bundle")"
    # keep the installer from "relocating" to an older copy elsewhere on disk
    # (pkgbuild may list no bundle at all, for the VST3 for example; then
    # there is nothing to relocate)
    pkgbuild --analyze --root "$root" "$WORK/$id.plist"
    i=0
    while /usr/libexec/PlistBuddy -c "Print :$i" "$WORK/$id.plist" > /dev/null 2>&1; do
        /usr/libexec/PlistBuddy -c "Delete :$i:BundleIsRelocatable" "$WORK/$id.plist" > /dev/null 2>&1 || true
        /usr/libexec/PlistBuddy -c "Add :$i:BundleIsRelocatable bool false" "$WORK/$id.plist"
        i=$((i + 1))
    done
    pkgbuild --root "$root" --component-plist "$WORK/$id.plist" \
        --identifier "com.lloydstellar.thriftstorefm.$id" --version "$VERSION" \
        --install-location "$dest" "$WORK/$id.pkg"
done

mkdir -p "$WORK/resources"
cp "$HERE/../../LICENSE" "$WORK/resources/LICENSE.txt"
sed "s/@VERSION@/$VERSION/g" "$HERE/distribution.xml" > "$WORK/distribution.xml"
productbuild --distribution "$WORK/distribution.xml" --package-path "$WORK" \
    --resources "$WORK/resources" "$OUT/Thrift-Store-FM-$VERSION-macOS.pkg"
echo "$OUT/Thrift-Store-FM-$VERSION-macOS.pkg"
