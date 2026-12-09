#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
from pathlib import Path
import re
ROOT=Path(__file__).resolve().parents[1]
package=ROOT/"scripts/package-ui.sh"
spec=ROOT/"rpm/harbour-across-ui.spec"
p=package.read_text()
r=spec.read_text()
anchor='tar -czf "$top/SOURCES/$name.tar.gz" -C "$stage" "$name"'
assert p.count(anchor)==1
p=p.replace(anchor,'''# Omit only empty notice placeholders; retain all nonempty upstream texts.
find "$stage/$name/licenses" -type f -empty -print -delete
# Keep distinct eSpeak revisions intact; link only byte-identical staged files.
python3 "$root/scripts/deduplicate-espeak-data.py" "$stage/$name"
'''+anchor)
r,n=re.subn(r'^Release:.*$', 'Release: 16.1',r,count=1,flags=re.M)
assert n==1
anchor='%changelog\n'
assert r.count(anchor)==1
r=r.replace(anchor,anchor+'''* Wed Dec 09 2026 Mike Green - 0.3.0-16.1
- Package reviewed neural downloads and built-in offline speech fallback.
- Preserve distinct phonemization data while sharing identical files.
- Remove empty notice placeholders; retain original upstream licence texts.
- Internal release candidate pending distribution clearance.
''')
package.write_text(p)
spec.write_text(r)
print("PASS: Packaging cleanup integrated; public distribution gate unchanged")
