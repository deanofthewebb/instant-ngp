"""Portable independent audit of saved scene evidence, without Blender."""
import collections
import hashlib
import json
from pathlib import Path

OUT=Path(__file__).resolve().parent
ROOT=OUT.parents[2]
data=json.loads((OUT/'counts-and-render-evidence.json').read_text())
assert len(data['variants'])==2
for variant in data['variants']:
    cells=variant['units']
    assert len(cells)==46
    assert sorted(cell['id'] for cell in cells)==list(range(1,47))
    assert len({tuple(cell['center']) for cell in cells})==46
    assert collections.Counter(cell['color'] for cell in cells)=={'65B742':40,'8651AB':6}
    assert all(abs(cell['center'][1])<.000001 for cell in cells),'No depth-hidden cells in either pose'
    low=min(cell['center'][2] for cell in cells)
    rows=collections.Counter(round(cell['center'][2]-low) for cell in cells)
    assert rows==({row:2 for row in range(23)} if variant['label']=='current' else {**{row:6 for row in range(7)},7:4})
    assert hashlib.sha256((OUT/variant['file']).read_bytes()).hexdigest()==variant['sha256']
assert hashlib.sha256((OUT/data['detail']['file']).read_bytes()).hexdigest()==data['detail']['sha256']
assert hashlib.sha256((ROOT/'docs/cast/portraits/046.png').read_bytes()).hexdigest()==data['existing_catalog_046_sha256']
print('PASS: both actual scenes have 46 unique numbered units; 40 green + 6 violet; no hidden depth; all 3 render hashes match; source 046 unchanged')
