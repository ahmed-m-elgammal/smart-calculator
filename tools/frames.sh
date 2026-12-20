#!/usr/bin/env bash
# Convert the simulator's PPM frames to PNG at 3x, which is what you want to
# look at on a normal screen. Needs python3 with Pillow.
set -euo pipefail
cd "$(dirname "$0")/.."
python3 - <<'PY'
from PIL import Image
import glob
files = sorted(glob.glob('build/frames/*.ppm'))
for f in files:
    im = Image.open(f)
    im.resize((im.width * 3, im.height * 3), Image.NEAREST).save(f.replace('.ppm', '.png'))
print(f"{len(files)} frames -> build/frames/*.png")
PY
