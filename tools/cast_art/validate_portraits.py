"""Validate the delivered transparent PNG set and write its artifact manifest."""
import hashlib
import json
from pathlib import Path
import subprocess
import sys

from PIL import Image

sys.path.insert(0, str(Path(__file__).resolve().parent))
from designs import COMPOSITIONS, FIVE_SOURCE_REF, INDIVIDUAL, PUBLISHED_COMPOSITIONS, SOURCE_REF, describe

ROOT = Path(__file__).resolve().parents[2]
FOLDER = ROOT / "docs/cast/portraits"


def main():
    assert len(INDIVIDUAL) == 62
    assert len(PUBLISHED_COMPOSITIONS) == 3
    assert len(COMPOSITIONS) == 38
    rows = []
    for number in range(1,101):
        design = describe(number)
        assert len(design["units"]) == number
        assert sum(design["components"]) == number
        assert [cell["id"] for cell in design["units"]] == list(range(number))
        if number not in INDIVIDUAL:
            assert len(design["components"]) == 2
            assert all(partner in INDIVIDUAL for partner in design["components"])
        path = FOLDER / f"{number:03d}.png"
        with Image.open(path) as image:
            assert image.mode == "RGBA", (number, image.mode)
            assert image.size == (448,448), (number,image.size)
            alpha = image.getchannel("A")
            assert alpha.getextrema() == (0,255), number
            bounds = alpha.getbbox()
            assert bounds is not None
            assert min(bounds[:2]) >= 3 and max(bounds[2:]) <= 445, (number,bounds)
            design.pop("units")
            design.update({"unit_count":number,"width":image.width,"height":image.height,
                           "mode":image.mode,"alpha_bbox":list(bounds),
                           "bytes":path.stat().st_size,"sha256":hashlib.sha256(path.read_bytes()).hexdigest()})
        rows.append(design)
    assert len({row["sha256"] for row in rows}) == 100
    source_assets = {}
    for number,name in [(1,"SM_CoastOne_Face03.glb"),(2,"SM_CoastTwo_Study01.glb"),(3,"SM_CoastThree_Study01.glb"),(5,"SM_CoastFive_Study01.glb")]:
        path = "unreal/LoreCoast/SourceArt/Characters/"+name
        revision = FIVE_SOURCE_REF if number==5 else SOURCE_REF
        data = subprocess.check_output(["git","show",revision+":"+path],cwd=ROOT)
        source_assets[str(number)] = {"path":path,"source_ref":revision,"sha256":hashlib.sha256(data).hexdigest()}
    renderer_version = subprocess.check_output(["blender","--version"],text=True).splitlines()[0]
    manifest = {"source_ref":SOURCE_REF,"renderer":renderer_version+" / Cycles CPU",
                "samples":64,"transparent":True,"count":100,"source_assets":source_assets,
                "construction_script_sha256":hashlib.sha256(Path(__file__).with_name("render_portraits.py").read_bytes()).hexdigest(),
                "portraits":rows}
    destination = FOLDER.parent / "portrait-manifest.json"
    destination.write_text(json.dumps(manifest,indent=2)+"\n")
    print("PASS: 100 distinct 448x448 RGBA portraits; transparent margins; exact unit totals; 38 separate-partner compositions")
    print(destination)


if __name__ == "__main__":
    main()
