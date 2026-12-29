#!/bin/bash
# Builds the filter and the indoor lights add-on, and packs them with the installer into gtaiv-rtx-faithful-mood.zip.
# Needs llvm-mingw, slangc and zip in PATH. We run this on GitHub for each release, see .github/workflows/release.yml.
set -e
cd "$(dirname "$0")"
filter/build.sh
indoor-lights/source/build.sh
mv indoor-lights/source/AppRecipes.IndoorLights.asi indoor-lights/
rm -f gtaiv-rtx-faithful-mood.zip
cp indoor-lights/source/LICENSE indoor-lights/LICENSE
zip -r gtaiv-rtx-faithful-mood.zip Install.cmd Uninstall.cmd install.ps1 filter/*.slang filter/*.spv street-materials \
    indoor-lights/AppRecipes.IndoorLights.asi indoor-lights/AppRecipes.IndoorLights.ini indoor-lights/LICENSE
