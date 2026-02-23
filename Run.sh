#!/usr/bin/env bash
set -e
cd build

# On Windows/MSYS2 the output is typically Cosmic_Text.exe.
if [ -f "./AstroCosmicThemeSong" ]; then
  ./AstroCosmicThemeSong
elif [ -f "./AstroCosmicThemeSong.exe" ]; then
  ./AstroCosmicThemeSong.exe
else
  echo "Couldn't find AstroCosmicThemeSong (or AstroCosmicThemeSong.exe) in ./build" >&2
  exit 1
fi
