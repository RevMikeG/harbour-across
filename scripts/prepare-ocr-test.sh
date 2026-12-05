#!/usr/bin/env bash
set -euo pipefail
out="$HOME/lingua-download/ocr"
mkdir -p "$out/tessdata"
curl -fL --retry 2 https://raw.githubusercontent.com/tesseract-ocr/tessdata_fast/4.1.0/eng.traineddata -o "$out/tessdata/eng.traineddata"
python3 - "$out/test.pgm" <<'PY'
from PIL import Image, ImageDraw, ImageFont
import sys
im=Image.new("L",(1200,400),255)
d=ImageDraw.Draw(im)
font=ImageFont.truetype("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",48)
d.multiline_text((35,35),"The railway station is next to the church.\nThe train leaves at eight tomorrow.\nPlease buy a ticket before travelling.",font=font,fill=0,spacing=22)
with open(sys.argv[1],"wb") as f:
    f.write(b"P5\n1200 400\n255\n")
    f.write(im.tobytes())
PY
(cd "$out"; sha256sum tessdata/eng.traineddata test.pgm > SHA256SUMS)
