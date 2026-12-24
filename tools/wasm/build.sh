#!/bin/sh
# Compiles the effects to WebAssembly and puts them into web/index.html, so that
# the tree on the page shows exactly what the garland does. Run it after changing
# an effect. Needs: pip install ziglang, and one "pio run" for the FastLED sources.
set -e
cd "$(dirname "$0")/../.."
FASTLED=${FASTLED:-$(ls -d .pio/libdeps/*/FastLED/src | head -1)}
PYTHON=${PYTHON:-python3}
WORK=$(mktemp -d)
trap 'rm -rf "$WORK"' EXIT
# FastLED.h itself wants a microcontroller; tools/wasm/FastLED.h replaces it.
cp -R "$FASTLED"/. "$WORK"
rm "$WORK/FastLED.h"
"$PYTHON" -m ziglang c++ -target wasm32-wasi -mexec-model=reactor -Os -std=gnu++17 -w \
  -fno-exceptions -fno-rtti -fno-sanitize=all -fvisibility=hidden -DUSE_GET_MILLISECOND_TIMER \
  -Itools/wasm -I"$WORK" -Isrc \
  tools/wasm/api.cpp src/calibration.cpp src/effects.cpp src/geometry.cpp src/music.cpp src/presets.cpp src/recipe.cpp src/recipes.cpp src/sparkles.cpp src/newyear.cpp \
  "$WORK"/lib8tion.cpp "$WORK"/hsv2rgb.cpp "$WORK"/colorutils.cpp "$WORK"/colorpalettes.cpp "$WORK"/noise.cpp \
  -Wl,--export-dynamic -Wl,-z,stack-size=32768 -s -o "$WORK/effects.wasm"
"$PYTHON" - "$WORK/effects.wasm" <<'PY'
import base64, re, sys
page = open('web/index.html', encoding='utf-8').read()
code = base64.b64encode(open(sys.argv[1], 'rb').read()).decode()
page, found = re.subn(r"const WASM = '[^']*';", lambda _: f"const WASM = '{code}';", page)
assert found == 1, 'const WASM not found in web/index.html'
open('web/index.html', 'w', encoding='utf-8').write(page)
print(f'effects.wasm: {len(code) * 3 // 4} bytes')
PY
