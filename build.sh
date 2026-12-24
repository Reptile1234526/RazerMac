#!/bin/bash
# Builds "RazerMac.app" next to this script.
set -euo pipefail
cd "$(dirname "$0")"
# UNIVERSAL=1 builds for Apple silicon and Intel; RELEASE=1 signs for sharing instead of with the local certificate.
ARCHS=(); [ "${UNIVERSAL:-0}" = 1 ] && ARCHS=(--arch arm64 --arch x86_64)
swift build -c release ${ARCHS[@]+"${ARCHS[@]}"}
APP="RazerMac.app"
rm -rf "$APP"
mkdir -p "$APP/Contents/MacOS"
cp "$(swift build -c release ${ARCHS[@]+"${ARCHS[@]}"} --show-bin-path)/ViperMini" "$APP/Contents/MacOS/RazerMac"
ICONS=.build/AppIcon.iconset
rm -rf "$ICONS"; mkdir -p "$ICONS" "$APP/Contents/Resources"
"$APP/Contents/MacOS/RazerMac" --icon .build/icon.png
for n in 16 32 128 256 512; do
  sips -z $n $n .build/icon.png --out "$ICONS/icon_${n}x$n.png" >/dev/null
  sips -z $((n*2)) $((n*2)) .build/icon.png --out "$ICONS/icon_${n}x$n@2x.png" >/dev/null
done
iconutil -c icns "$ICONS" -o "$APP/Contents/Resources/AppIcon.icns"
cat > "$APP/Contents/Info.plist" <<'P'
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0"><dict>
<key>CFBundleExecutable</key><string>RazerMac</string>
<key>CFBundleIdentifier</key><string>local.vipermini</string>
<key>CFBundleIconFile</key><string>AppIcon</string>
<key>CFBundleName</key><string>RazerMac</string>
<key>CFBundleDisplayName</key><string>RazerMac</string>
<key>CFBundlePackageType</key><string>APPL</string>
<key>CFBundleShortVersionString</key><string>3.5</string>
<key>CFBundleVersion</key><string>9</string>
<key>LSMinimumSystemVersion</key><string>14.0</string>
<key>NSHighResolutionCapable</key><true/>
</dict></plist>
P
# BETA_DAYS=30 makes a tester build that stops working after that many days (BETA_UNTIL=yyyy-mm-dd sets the day).
UNTIL="${BETA_UNTIL:-}"
[ -z "$UNTIL" ] && [ -n "${BETA_DAYS:-}" ] && UNTIL=$(date -v+"${BETA_DAYS}"d +%F)
if [ -n "$UNTIL" ]; then
  /usr/libexec/PlistBuddy -c "Add :RZBetaExpires string $UNTIL" "$APP/Contents/Info.plist"
  echo "Test build: works until $UNTIL"
fi
# A stable signature lets macOS remember permissions (like Input Monitoring) across rebuilds.
ID="RazerMac Local Signing"
if [ "${RELEASE:-0}" != 1 ] && security find-identity -p codesigning | grep -q "\"$ID\""; then
  codesign --force --sign "$ID" "$APP"
else
  codesign --force --sign - "$APP"
fi
echo "Built $PWD/$APP"
