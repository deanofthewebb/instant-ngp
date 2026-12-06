#!/usr/bin/env python3
"""Pack/check the final cast PNGs as seven bounded, offline Unreal UI atlases.

Authoring dependency: Pillow. Runtime/editor import needs neither Pillow nor
the original 100 PNGs: it uses the checked-in atlas PNGs and manifest only.
"""
import argparse
import hashlib
import json
from pathlib import Path
import sys

from PIL import Image

PROJECT = Path(__file__).resolve().parents[1]
ROOT = PROJECT.parents[1]
OUTPUT = PROJECT / "SourceArt/UI/CrewAlbum"
COUNT, SIZE, COLUMNS, ROWS, STRIDE, PADDING, PORTRAIT = 100, 1024, 4, 4, 256, 4, 248
PER_PAGE = COLUMNS * ROWS
PAGE_COUNT = (COUNT + PER_PAGE - 1) // PER_PAGE
FIVE_FINAL_SHA256 = "4ca65087127dc8ce473ebc4b22df0da3f08761642dbb4ef54a6e22ffe3c0236e"


def digest(data):
    return hashlib.sha256(data).hexdigest()


def region(number):
    slot = (number-1) % PER_PAGE
    return ((number-1)//PER_PAGE, (slot % COLUMNS)*STRIDE+PADDING,
            (slot//COLUMNS)*STRIDE+PADDING, PORTRAIT, PORTRAIT)


def thumbnail(image):
    # Resample premultiplied color, then store straight alpha for Unreal import.
    # This avoids dark/colored halos from RGB values in transparent source pixels.
    return image.convert("RGBA").convert("RGBa").resize(
        (PORTRAIT,PORTRAIT), Image.Resampling.LANCZOS).convert("RGBA")


def padded(image):
    tile = Image.new("RGBA", (STRIDE,STRIDE))
    tile.paste(image, (PADDING,PADDING))
    tile.paste(image.crop((0,0,1,PORTRAIT)).resize((PADDING,PORTRAIT)), (0,PADDING))
    tile.paste(image.crop((PORTRAIT-1,0,PORTRAIT,PORTRAIT)).resize((PADDING,PORTRAIT)), (PADDING+PORTRAIT,PADDING))
    # Extend the full row, including the horizontal gutters, into top/bottom.
    tile.paste(tile.crop((0,PADDING,STRIDE,PADDING+1)).resize((STRIDE,PADDING)), (0,0))
    tile.paste(tile.crop((0,PADDING+PORTRAIT-1,STRIDE,PADDING+PORTRAIT)).resize((STRIDE,PADDING)), (0,PADDING+PORTRAIT))
    return tile


def source_rows(source_manifest):
    evidence = json.loads(source_manifest.read_text())
    rows = {row["number"]:row for row in evidence["portraits"]}
    if sorted(rows) != list(range(1,COUNT+1)):
        raise ValueError("Source manifest must contain all numbers1–100 exactly once")
    if rows[5]["sha256"] != FIVE_FINAL_SHA256:
        raise ValueError("Source manifest is not the final authored Five portrait edition")
    return rows


def pack(source, source_manifest):
    rows = source_rows(source_manifest)
    OUTPUT.mkdir(parents=True,exist_ok=True)
    pages = [Image.new("RGBA",(SIZE,SIZE)) for _ in range(PAGE_COUNT)]
    records=[]
    for number in range(1,COUNT+1):
        path=source/f"{number:03d}.png"
        raw=path.read_bytes()
        if digest(raw) != rows[number]["sha256"]:
            raise ValueError(f"Source portrait checksum differs from final manifest: {path}")
        with Image.open(path) as image:
            if image.mode!="RGBA" or image.size!=(448,448):
                raise ValueError(f"Expected final448px RGBA portrait: {path}")
            portrait=thumbnail(image)
        page,x,y,width,height=region(number)
        pages[page].paste(padded(portrait),(x-PADDING,y-PADDING))
        records.append({"number":number,"page":page,"rect":[x,y,width,height],
                        "uv":[x/SIZE,y/SIZE,(x+width)/SIZE,(y+height)/SIZE],
                        "source_png_sha256":digest(raw),"portrait_rgba_sha256":digest(portrait.tobytes()),
                        "art_status":rows[number]["art_status"],"components":rows[number]["components"]})
    page_records=[]
    for index,image in enumerate(pages):
        filename=f"T_CrewPortraits_{index:02d}.png"
        path=OUTPUT/filename
        image.save(path,compress_level=9)
        page_records.append({"page":index,"file":filename,"sha256":digest(path.read_bytes()),
                             "asset":f"/Game/Coast/UI/CrewAlbum/T_CrewPortraits_{index:02d}"})
    manifest={"schema":1,"portrait_count":COUNT,"atlas_size":SIZE,"page_count":PAGE_COUNT,
              "columns":COLUMNS,"rows":ROWS,"stride":STRIDE,"padding":PADDING,"portrait_size":PORTRAIT,
              "source_manifest_sha256":digest(source_manifest.read_bytes()),
              "final_five_source_png_sha256":FIVE_FINAL_SHA256,
              "resample":"Pillow LANCZOS in premultiplied RGBa, then straight RGBA",
              "pages":page_records,"portraits":records}
    (OUTPUT/"atlas-manifest.json").write_text(json.dumps(manifest,indent=2)+"\n")
    return manifest


def check(source=None, source_manifest=None):
    manifest=json.loads((OUTPUT/"atlas-manifest.json").read_text())
    for key,value in {"schema":1,"portrait_count":COUNT,"atlas_size":SIZE,"page_count":PAGE_COUNT,
                      "columns":COLUMNS,"rows":ROWS,"stride":STRIDE,"padding":PADDING,"portrait_size":PORTRAIT}.items():
        assert manifest[key]==value,(key,manifest[key],value)
    records=manifest["portraits"]
    assert [row["number"] for row in records]==list(range(1,COUNT+1))
    assert records[4]["source_png_sha256"]==FIVE_FINAL_SHA256
    source_evidence=source_rows(source_manifest) if source_manifest else None
    if source_manifest:
        assert digest(source_manifest.read_bytes())==manifest["source_manifest_sha256"]
    pages=[]
    for row in manifest["pages"]:
        path=OUTPUT/row["file"]
        assert digest(path.read_bytes())==row["sha256"],path
        image=Image.open(path)
        image.load()
        assert image.mode=="RGBA" and image.size==(SIZE,SIZE),path
        pages.append(image)
    occupied=set()
    for row in records:
        number=row["number"]
        page,x,y,width,height=region(number)
        assert row["page"]==page and row["rect"]==[x,y,width,height]
        assert row["uv"]==[x/SIZE,y/SIZE,(x+width)/SIZE,(y+height)/SIZE]
        slot=(page,(x-PADDING)//STRIDE,(y-PADDING)//STRIDE)
        assert slot not in occupied
        occupied.add(slot)
        portrait=pages[page].crop((x,y,x+width,y+height))
        assert digest(portrait.tobytes())==row["portrait_rgba_sha256"],number
        assert portrait.getchannel("A").getbbox() is not None,number
        # Check the entire256px tile, including all replicated edge/corner pixels.
        actual_tile=pages[page].crop((x-PADDING,y-PADDING,x-PADDING+STRIDE,y-PADDING+STRIDE))
        assert actual_tile.tobytes()==padded(portrait).tobytes(),number
        if source:
            path=source/f"{number:03d}.png"
            assert digest(path.read_bytes())==row["source_png_sha256"]==source_evidence[number]["sha256"],number
            with Image.open(path) as original:
                assert portrait.tobytes()==thumbnail(original).tobytes(),number
    # The unused twelve slots are truly empty, not stale portraits from an old batch.
    for slot in range(COUNT,PAGE_COUNT*PER_PAGE):
        page=slot//PER_PAGE; local=slot%PER_PAGE
        x=(local%COLUMNS)*STRIDE;y=(local//COLUMNS)*STRIDE
        assert pages[page].crop((x,y,x+STRIDE,y+STRIDE)).getbbox() is None
    print(f"PASS: {COUNT} atlas regions,7 pages, final Five, exact pixel/gutter hashes"+
          (", all regions matched to original final PNGs" if source else " (packed-artifact validation)"))


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--portraits",type=Path,default=ROOT/"docs/cast/portraits")
    parser.add_argument("--manifest",type=Path,default=ROOT/"docs/cast/portrait-manifest.json")
    mode=parser.add_mutually_exclusive_group()
    mode.add_argument("--check",action="store_true",help="Compare all100 packed regions to the final source PNGs")
    mode.add_argument("--check-packed",action="store_true",help="Validate checked-in atlases without the source PNGs")
    args=parser.parse_args()
    if args.check_packed:
        check()
    else:
        if not args.check:
            pack(args.portraits,args.manifest)
        check(args.portraits,args.manifest)


if __name__=="__main__":
    main()
