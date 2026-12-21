#!/bin/bash
# Makes dist/RazerMac-<version>.dmg (Apple silicon + Intel) and dist/RazerMac-<version>-source.zip.
set -euo pipefail
cd "$(dirname "$0")"
UNIVERSAL=1 RELEASE=1 ./build.sh
V=$(/usr/libexec/PlistBuddy -c "Print CFBundleShortVersionString" RazerMac.app/Contents/Info.plist)
mkdir -p dist; rm -f "dist/RazerMac-$V.dmg" "dist/RazerMac-$V-source.zip"
STAGE=$(mktemp -d); cp -R RazerMac.app "$STAGE/"; ln -s /Applications "$STAGE/Applications"
hdiutil create -quiet -volname "RazerMac $V" -srcfolder "$STAGE" -fs HFS+ -format UDZO "dist/RazerMac-$V.dmg"
rm -rf "$STAGE"
git archive --format zip --prefix "RazerMac-$V/" -o "dist/RazerMac-$V-source.zip" HEAD
shasum -a 256 dist/RazerMac-$V.dmg dist/RazerMac-$V-source.zip
# The website serves these from site/download (cf deploy site publishes it).
rm -rf site/download; mkdir -p site/download; cp "dist/RazerMac-$V.dmg" "dist/RazerMac-$V-source.zip" site/download/
UNIVERSAL=0 RELEASE=0 ./build.sh >/dev/null   # put the local, locally signed build back
