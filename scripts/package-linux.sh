#!/bin/sh
# Builds the Linux package in an Ubuntu 22.04 container (packaging/linux):
#   dist/Thrift-Store-FM-<version>-Linux-x86_64.tar.gz
# with the VST3, the LV2, the standalone app, INSTALL.txt, the manual and the
# licences. Needs Docker. Uses the JUCE and ymfm sources in build/_deps when
# they are there, so nothing has to be downloaded twice.
set -eu

ROOT=$(cd "$(dirname "$0")/.." && pwd)
cd "$ROOT"
VERSION=$(sed -n 's/^project(ThriftStoreFM VERSION \([0-9.]*\).*/\1/p' CMakeLists.txt)
IMAGE=thrift-store-fm-linux-build
BUILD=build-linux-release

docker build -q -t "$IMAGE" packaging/linux > /dev/null

DEPS=""
[ -d build/_deps/juce-src ] && DEPS="$DEPS -DFETCHCONTENT_SOURCE_DIR_JUCE=/src/build/_deps/juce-src"
[ -d build/_deps/ymfm-src ] && DEPS="$DEPS -DFETCHCONTENT_SOURCE_DIR_YMFM=/src/build/_deps/ymfm-src"
[ -d build/_deps/lloydstellar_update_check-src ] && DEPS="$DEPS -DFETCHCONTENT_SOURCE_DIR_LLOYDSTELLAR_UPDATE_CHECK=/src/build/_deps/lloydstellar_update_check-src"
docker run --rm -u "$(id -u):$(id -g)" -e HOME=/tmp -v "$ROOT:/src" -w /src "$IMAGE" sh -c "
    set -e
    cmake -S . -B $BUILD -G Ninja -DCMAKE_BUILD_TYPE=Release $DEPS
    cmake --build $BUILD
    ctest --test-dir $BUILD --output-on-failure"

ART="$BUILD/ThriftStoreFM_artefacts/Release"
NAME="Thrift Store FM $VERSION"
DIR="dist/$NAME"
rm -rf "$DIR"
mkdir -p "$DIR"
cp -r "$ART/VST3/Thrift Store FM.vst3" "$ART/LV2/Thrift Store FM.lv2" "$ART/Standalone/Thrift Store FM" "$DIR/"
# the update check loads libcurl when it runs; the plug-in must not need it to load
if find "$DIR" -type f \( -name "*.so" -o -name "Thrift Store FM" \) -exec readelf -d {} + | grep -q "NEEDED.*libcurl"; then
    echo "error: a binary links libcurl" >&2
    exit 1
fi
find "$DIR" -type f \( -name "*.so" -o -name "Thrift Store FM" \) -exec strip --strip-unneeded {} +
cp packaging/INSTALL.txt packaging/THIRD-PARTY-NOTICES.txt "docs/manual/Thrift Store FM Manual.pdf" "$DIR/"
cp LICENSE "$DIR/LICENSE.txt"

OUT="dist/Thrift-Store-FM-$VERSION-Linux-x86_64.tar.gz"
tar -C dist --sort=name --owner=0 --group=0 --numeric-owner -czf "$OUT" "$NAME"
echo "$OUT"
