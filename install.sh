#!/bin/sh
# Builds Systol and puts it in the Applications folder, where Spotlight, Raycast and the Dock find it.
# Run it again after each change. A Systol that is open keeps running the old one until you quit it.
set -eu
cd "$(dirname "$0")"
PATH="$HOME/.blood/bin:$PATH"
made=$(mktemp -d)
trap 'rm -rf "$made"' EXIT
app="$made/Systol.app"
mkdir -p "$app/Contents/MacOS" "$app/Contents/Resources"
blood build --release -o "$app/Contents/MacOS/systol"
cp systol.icns "$app/Contents/Resources/"
cat > "$app/Contents/Info.plist" <<'PLIST'
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0"><dict>
    <key>CFBundleName</key><string>Systol</string>
    <key>CFBundleIdentifier</key><string>local.systol</string>
    <key>CFBundleExecutable</key><string>systol</string>
    <key>CFBundleIconFile</key><string>systol</string>
    <key>CFBundlePackageType</key><string>APPL</string>
    <key>CFBundleShortVersionString</key><string>0.1.0</string>
    <key>LSApplicationCategoryType</key><string>public.app-category.music</string>
    <key>LSMinimumSystemVersion</key><string>15.0</string>
    <key>NSHighResolutionCapable</key><true/>
</dict></plist>
PLIST
codesign --force --sign - "$app"
rm -rf /Applications/Systol.app
mv "$app" /Applications/
echo "Systol is in /Applications."
