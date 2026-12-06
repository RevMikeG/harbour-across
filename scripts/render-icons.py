#!/usr/bin/env python3
# Run on the build host, not the phone. Requires python3-cairosvg.
from pathlib import Path
import cairosvg
root=Path(__file__).resolve().parents[1]/"icons"
for size in (86,108,128,172):
    cairosvg.svg2png(url=str(root/"harbour-across.svg"),write_to=str(root/f"{size}.png"),output_width=size,output_height=size)
