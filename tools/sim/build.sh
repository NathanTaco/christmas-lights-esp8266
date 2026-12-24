#!/bin/sh
# Builds the firmware for this computer: tools/sim/build.sh <output file>. Needs
# clang and one "pio run" for the FastLED sources and src/web_page.h.
set -e
cd "$(dirname "$0")/../.."
WORK=$(mktemp -d)
trap 'rm -rf "$WORK"' EXIT
cp -R "$(ls -d .pio/libdeps/*/FastLED/src | head -1)"/. "$WORK"
rm "$WORK/FastLED.h"
FLAGS="-std=gnu++17 -g -O1 -w -fsanitize=address,undefined -fno-sanitize=shift -DUSE_GET_MILLISECOND_TIMER -Itools/sim -I$WORK -Isrc"
clang++ $FLAGS -Dtime=simTime -Dgettimeofday=simGettimeofday -include tools/sim/sim_time.h -c src/clock.cpp -o "$WORK/clock.o"
clang++ $FLAGS ${MAIN:-tools/sim/main.cpp} "$WORK/clock.o" src/calibration.cpp src/effects.cpp src/firmware.cpp src/garland.cpp src/geometry.cpp src/groups.cpp \
  src/newyear.cpp src/music.cpp src/presets.cpp src/recipe.cpp src/recipes.cpp src/sparkles.cpp src/schedule.cpp src/settings.cpp src/store.cpp src/web.cpp \
  "$WORK"/lib8tion.cpp "$WORK"/hsv2rgb.cpp "$WORK"/colorutils.cpp "$WORK"/colorpalettes.cpp "$WORK"/noise.cpp -o "$1"
