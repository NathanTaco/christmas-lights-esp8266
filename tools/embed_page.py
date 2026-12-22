"""Before every build: packs web/index.html into src/web_page.h."""
import gzip
from pathlib import Path

Import("env")  # noqa: F821 (provided by PlatformIO)

root = Path(env["PROJECT_DIR"])  # noqa: F821
page = (root / "web/index.html").read_text(encoding="utf-8")
# Tells the page that a garland is on the other end; opened as a file, it is a preview.
page = page.replace('<html lang="en">', '<html lang="en" data-device>', 1)
packed = gzip.compress(page.encode("utf-8"), 9, mtime=0)
rows = [",".join(str(b) for b in packed[i:i + 32]) for i in range(0, len(packed), 32)]
header = (
    "#pragma once\n\n#include <Arduino.h>\n\n"
    "// Made by tools/embed_page.py from web/index.html, do not edit.\n"
    "static const uint8_t WEB_PAGE[] PROGMEM = {\n" + ",\n".join(rows) + "};\n"
)
target = root / "src/web_page.h"
if not target.exists() or target.read_text() != header:
    target.write_text(header)
print(f"Web page: {len(packed)} bytes packed")
