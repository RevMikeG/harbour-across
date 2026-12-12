#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""Audit statically declared QML pulley menus; reject dynamic entries for review."""
import re
from pathlib import Path
ROOT = Path(__file__).resolve().parents[1]
token = re.compile(r'''//[^\n]*|/\*[\s\S]*?\*/|"(?:\\.|[^"\\])*"|'(?:\\.|[^'\\])*'|[A-Za-z_][A-Za-z_0-9]*|[{}]''')
failed = False
count = 0
for p in sorted((ROOT / "qml").rglob("*.qml")):
    ts = [m.group() for m in token.finditer(p.read_text()) if not m.group().startswith(("//", "/*", '"', "'"))]
    for i,t in enumerate(ts[:-1]):
        if t not in ("PullDownMenu","PushUpMenu") or ts[i+1] != "{":
            continue
        depth = 1
        items = 0
        dynamic = False
        for j in range(i+2,len(ts)):
            k=ts[j]
            if k=="{": depth+=1
            elif k=="}": depth-=1
            elif depth>0 and j+1<len(ts) and ts[j+1]=="{":
                if k=="MenuItem": items+=1
                elif k in ("Repeater","Instantiator","Loader","DynamicMenu"): dynamic=True
            if depth==0: break
        count+=1
        ok=depth==0 and items<=5 and not dynamic
        failed |= not ok
        print(f"{'PASS' if ok else 'FAIL'} {p.relative_to(ROOT)} {t}: {items} items" + (" (dynamic content)" if dynamic else ""))
        if items==5: print("  Prefer four or fewer for landscape.")
if not count: raise SystemExit("No pulley menus found")
raise SystemExit(int(failed))
