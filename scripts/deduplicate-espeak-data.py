#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
import hashlib
import os
from pathlib import Path
import sys
root=Path(sys.argv[1]).resolve()
a=root/"espeak-ng-data"
b=root/"piper-espeak-ng-data"
assert a.is_dir() and b.is_dir()
def digest(p):
    return hashlib.sha256(p.read_bytes()).hexdigest()
def inventory(d):
    return {str(p.relative_to(d)):digest(p) for p in d.rglob("*") if p.is_file()}
before_a=inventory(a)
before_b=inventory(b)
count=0
saved=0
for name,sha in before_b.items():
    if before_a.get(name)!=sha:continue
    src=a/name
    dst=b/name
    assert not src.is_symlink() and not dst.is_symlink()
    if src.stat().st_mode!=dst.stat().st_mode:continue
    size=dst.stat().st_size
    # A relative symlink keeps the separate data paths and resolves inside
    # the installed application directory. No change to source trees.
    tmp=dst.with_name(dst.name+".across-link")
    assert not tmp.exists() and not tmp.is_symlink()
    tmp.symlink_to(os.path.relpath(src,dst.parent))
    tmp.replace(dst)
    count+=1
    saved+=size
assert inventory(a)==before_a and inventory(b)==before_b
print("PASS: Both data inventories unchanged;",count,"shared files;",saved,"bytes")
