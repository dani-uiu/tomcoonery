#!/bin/sh
# Builds Tomcoonery.app (Apple silicon and Intel in one) and Tomcoonery-mac.zip.
# Needs the Xcode command line tools: xcode-select --install
set -e
cd "$(dirname "$0")"
VERSION="${VERSION:-1.1.1}"
APP=build/Tomcoonery.app
rm -rf build && mkdir -p "$APP/Contents/MacOS" "$APP/Contents/Resources"

SRC="src/mac/main.m src/mac/plat_mac.m src/mac/den_mac.m src/mac/menu_mac.m src/mac/save_mac.m src/mac/sound_mac.m
     src/den.c src/menu.c src/pet.c src/acts.c src/sky.c src/rig.c src/art.c src/gfx.c src/font.c src/words.c src/save.c src/synth.c"

clang -arch arm64 -arch x86_64 -mmacosx-version-min=11.0 -O2 -std=gnu11 -fobjc-arc \
      -Wall -Wextra -Wno-unused-parameter -Wno-missing-field-initializers \
      $SRC -o "$APP/Contents/MacOS/Tomcoonery" \
      -framework Cocoa -framework QuartzCore -weak_framework ServiceManagement

sed "s/VERSION/$VERSION/g" res/mac/Info.plist > "$APP/Contents/Info.plist"
cp res/tomcoonery.icns "$APP/Contents/Resources/tomcoonery.icns"
cp res/status.png res/status@2x.png "$APP/Contents/Resources/"
printf 'APPL????' > "$APP/Contents/PkgInfo"

codesign --force --deep -s - "$APP"      # no Apple developer account: signed only by itself
(cd build && ditto -c -k --keepParent Tomcoonery.app Tomcoonery-mac.zip)
ls -l build/Tomcoonery-mac.zip "$APP/Contents/MacOS/Tomcoonery"
