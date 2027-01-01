#!/bin/bash
# Builds build/dirttown_utilities and build/dirttown_utilities_items with the Visual Studio 2022 Build Tools, from WSL. "./build.sh zip" also
# packs the download. "./build.sh install" also copies both into the game: set DIRT_TOWN to the game's folder.
set -e; cd "$(dirname "$0")"
TEMP_WIN=$(cd /mnt/c && cmd.exe /c 'echo %TEMP%' 2>/dev/null | tr -d '\r'); W="$(wslpath "$TEMP_WIN")/dirt_town_utilities_build"
rm -rf "${W:?}"; mkdir -p "$W"; cp -r src sdk third_party "$W/"
cat > "$W/b.bat" <<'B'
@echo off
call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul || exit /b 1
cd /d "%~dp0"
set IMGUI=/external:W0 /external:I third_party\imgui /external:I third_party\modloader /DIMGUI_USER_CONFIG="\"../modloader/imconfig_game.h\""
set FLAGS=/nologo /MP /O2 /MT /EHsc /std:c++20 /utf-8 /DNDEBUG /DNOMINMAX /DWIN32_LEAN_AND_MEAN /DUNICODE /D_UNICODE %IMGUI%
mkdir o e o\g
if not exist ..\dirt_town_utilities_imgui\imgui.obj (
  mkdir ..\dirt_town_utilities_imgui 2>nul
  cl %FLAGS% /W1 /c /Fo..\dirt_town_utilities_imgui\ third_party\imgui\imgui.cpp third_party\imgui\imgui_draw.cpp third_party\imgui\imgui_tables.cpp third_party\imgui\imgui_widgets.cpp || exit /b 1
)
cl %FLAGS% /W4 /c /Foo\g\ src\game\*.cpp || exit /b 1
cl %FLAGS% /W4 /Foo\ src\*.cpp src\base\*.cpp src\net\*.cpp src\line\*.cpp o\g\*.obj ..\dirt_town_utilities_imgui\*.obj /LD /Fe:dirttown_utilities.dll /link /Brepro user32.lib || exit /b 1
cl %FLAGS% /W4 /Isdk /Foe\ sdk\example\example.cpp /LD /Fe:utilities_example.dll /link /Brepro user32.lib || exit /b 1
B
sed -i 's/$/\r/' "$W/b.bat"; (cd "$W" && cmd.exe /c b.bat) || { echo "the build failed"; exit 1; }
M=build/dirttown_utilities; I=build/dirttown_utilities_items
rm -rf build; mkdir -p $M/utilities_licenses $I/official build/made build/utilities_example
# every file here also lies over the game's own of that name, for the loader: so none has a name another mod may use
cp "$W/dirttown_utilities.dll" mod/* $M/; cp LICENSE THIRD_PARTY.md $M/utilities_licenses/
python3 tools/models.py build/made; python3 pieces/pieces.py build/made
mv build/made/utilities/utilities_models $M/; mv build/made/utilities_items/official/utilities $I/official/; rm -rf build/made
cat > $I/mod.toml <<T
name = "Utilities, station items"
version = "$(sed -n 's/^version = "\(.*\)"/\1/p' mod/mod.toml | head -1)"
author = "Phelms215"
description = "The splicing van, boxes, brackets, cable, pipe, trench box and off-map boxes at the station. Belongs to Utilities."
loader = "4.0"
T
cp "$W/utilities_example.dll" sdk/example/*.toml build/utilities_example/
rm -rf "${W:?}"
! grep -hE '^id = ".*_[0-9]+"' $I/official/utilities/mod.toml || { echo "the game refuses items whose name ends in _ and digits"; exit 1; }
[ "$(grep -c '^\[\[item\]\]' "$I/official/utilities/mod.toml")" -le 32 ] || { echo "the game takes 32 items in one pack: split it with shared/tools/packs.py"; exit 1; }
for f in $I/official/utilities/* $M/utilities_models/*; do case "$(basename "$f")" in util_*|mod.toml|figures.toml) ;; *) echo "$f must start with util_"; exit 1;; esac; done
python3 pieces/names.py $M $I
echo "built $M and $I"
if [ "$1" = zip ]; then      # the download: build/Utilities-<version>.zip
  python3 - <<'P'
import os, tomllib, zipfile
out = 'build/Utilities-%s.zip' % tomllib.load(open('mod/mod.toml', 'rb'))['version']
with zipfile.ZipFile(out, 'w', zipfile.ZIP_DEFLATED, compresslevel=9) as z:
    for top in ('build/dirttown_utilities', 'build/dirttown_utilities_items'):
        for d, _, files in sorted(os.walk(top)):
            for f in sorted(files): z.write(os.path.join(d, f), os.path.relpath(os.path.join(d, f), 'build'))
print('packed', out)
P
fi
if [ "$1" = install ]; then
  : "${DIRT_TOWN:?set DIRT_TOWN to the folder of the game}"
  for d in dirttown_utilities dirttown_utilities_items; do rm -rf "${DIRT_TOWN:?}/mods/$d"; cp -r "build/$d" "$DIRT_TOWN/mods/"; done; echo "installed into the game"
fi
