#!/bin/sh
# Builds Systol and puts it in the Applications folder, where Spotlight, Raycast and the Dock find it.
# Run it again after each change. A Systol that is open keeps running the old one until you quit it.
set -eu
cd "$(dirname "$0")"
PATH="$HOME/.blood/bin:$PATH"
made=$(mktemp -d)
here=/Applications/Systol.app
trap 'rm -rf "$made" "$here.new"' EXIT
app="$made/Systol.app"
mkdir -p "$app/Contents/MacOS" "$app/Contents/Resources"
blood pkg fetch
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
    <key>CFBundleShortVersionString</key><string>0.1.15</string>
    <key>LSApplicationCategoryType</key><string>public.app-category.music</string>
    <key>LSMinimumSystemVersion</key><string>15.0</string>
    <!-- Without this, macOS keeps much of the memory that Systol and its player gave back. -->
    <key>LSEnvironment</key><dict><key>MallocSpaceEfficient</key><string>1</string></dict>
    <key>NSHighResolutionCapable</key><true/>
</dict></plist>
PLIST
codesign --force --sign - "$app"
# The old app leaves only once the new one is beside it, so a failure on the way keeps one of them whole.
rm -rf "$here.new" "$here.old"
mv "$app" "$here.new"
if [ -e "$here" ]; then mv "$here" "$here.old"; fi
mv "$here.new" "$here"
rm -rf "$here.old"
echo "Systol is in /Applications."
