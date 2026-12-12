"""Emit link-only GLES2 symbols for the ARM cross-build."""
from pathlib import Path
import re

header = Path("src/GLES2/gl2.h").read_text()
names = re.findall(r"GL_APIENTRY\s+(gl[A-Z]\w*)\s*\(", header)
if not names or len(set(names)) != len(names):
    raise SystemExit("Cannot read the GLES2 declarations")
# These functions provide names only. The Brick loads its own libGLESv2.so.2.
for name in names:
    print(f"void {name}(void) {{ __builtin_trap(); }}")
