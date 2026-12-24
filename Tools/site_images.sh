#!/bin/bash
# Renders the website's screenshots (site/public/img) and the pressed-button overlays used by the live demo.
# Performance, Lighting and Buttons show the connected mouse; Battery shows a simulated Basilisk V3 Pro (Wireless).
set -euo pipefail
cd "$(dirname "$0")/.."
B="$(swift build -c release --show-bin-path)/ViperMini"
T=$(mktemp -d); OUT=site/public/img; mkdir -p "$OUT/press"
snap() { perl -e 'alarm 30; exec @ARGV' "$B" --snapshot "$1" "$2" >/dev/null; }
for p in Performance Lighting Buttons; do snap "$T/$p.png" $p; done
RAZERMAC_SIMULATE=00AB snap "$T/Power.png" Power
for p in Performance Lighting Buttons Power; do sips -s format jpeg -s formatOptions 85 "$T/$p.png" --out "$OUT/$p.jpg" >/dev/null; done
# Overlays: only the mouse drawing, cut from a render with that button held. Crop boxes are x y w h in the 1640x1160 render.
VBOX="120 36 220 260"; GBOX="112 24 236 216"
for b in left right middle back forward; do
  RAZERMAC_PRESS=$b snap "$T/v-$b.png" Performance
  RAZERMAC_SIMULATE=00AA RAZERMAC_PRESS=$b snap "$T/g-$b.png" Power
done
python3 - "$T" "$OUT/press" "$VBOX" "$GBOX" <<'PY'
import sys
from PIL import Image
t, out, vb, gb = sys.argv[1], sys.argv[2], [int(x) for x in sys.argv[3].split()], [int(x) for x in sys.argv[4].split()]
for k, (x, y, w, h) in (("v", vb), ("g", gb)):
    for b in "left right middle back forward".split():
        Image.open(f"{t}/{k}-{b}.png").convert("RGB").crop((x, y, x + w, y + h)).save(f"{out}/{k}-{b}.jpg", quality=92)
PY
rm -rf "$T"; ls -la "$OUT/press" | awk '{s+=$5} END {print "overlays:", s, "bytes"}'
