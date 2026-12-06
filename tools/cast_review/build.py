"""Build the offline cast review, printable character book and zoomable wall sheet."""
import base64
from io import BytesIO
import json
from zipfile import ZIP_DEFLATED, ZipFile, ZipInfo
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont, ImageOps
from reportlab.lib import colors
from reportlab.lib.utils import ImageReader
from reportlab.pdfbase.pdfmetrics import registerFont, stringWidth
from reportlab.pdfbase.ttfonts import TTFont
from reportlab.pdfgen import canvas

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
OUT = ROOT / "docs/cast"
ART = OUT / "portraits"
SINGLES = "Zero One Two Three Four Five Six Seven Eight Nine Ten Eleven Twelve Thirteen Fourteen Fifteen Sixteen Seventeen Eighteen Nineteen".split()
TENS = "Zero Ten Twenty Thirty Forty Fifty Sixty Seventy Eighty Ninety".split()


def name(n):
    if n < 20:
        return SINGLES[n]
    if n == 100:
        return "One Hundred"
    tens, ones = divmod(n, 10)
    return TENS[tens] + ("-" + SINGLES[ones].lower() if ones else "")


def load_rows(verify_portraits=True):
    missions = []
    for path in sorted(HERE.glob("missions-*.json")):
        missions.extend(json.loads(path.read_text()))
    evidence = json.loads((HERE / "evidence.json").read_text())
    for data in [missions, evidence]:
        assert [row["number"] for row in data] == list(range(1, 101)), "Incomplete or duplicated cast"
    rows = []
    for mission, reference in zip(missions, evidence):
        n = mission["number"]
        assert mission["role"] in {"Main", "Side"} and all(mission[k].strip() for k in ["chapter", "action", "title", "payoff"])
        assert min(mission["left"], mission["right"]) > 0
        assert mission["left"] + mission["right"] == max(n, 2)
        assert reference["source"].startswith("https://") and reference["artNote"].strip()
        if verify_portraits:
            assert (ART / f"{n:03d}.png").is_file()
        rows.append(dict(mission, **{k:v for k,v in reference.items() if k != "number"}, name=name(n)))
    assert len({row['title'] for row in rows}) == 100
    return rows


def image_data(image, fmt="WEBP", **args):
    stream = BytesIO()
    image.save(stream, format=fmt, **args)
    return "data:image/"+fmt.lower()+";base64,"+base64.b64encode(stream.getvalue()).decode()


def atlas(rows):
    packed = []
    for row in rows:
        with Image.open(ART / f"{row['number']:03d}.png") as im:
            im.thumbnail((576,576), Image.Resampling.LANCZOS)
            packed.append(dict(row, image=image_data(im, quality=92, method=5)))
    html = (HERE/"atlas.html").read_text()
    backdrop = Image.open(ROOT/"docs/design/concept/terminal.jpg")
    backdrop.thumbnail((1150,700), Image.Resampling.LANCZOS)
    html = html.replace(":root{--ink", ":root{--harbor:url("+image_data(backdrop,quality=79)+");--ink", 1)
    html = html.replace("__CAST_DATA__", json.dumps(packed, ensure_ascii=False, separators=(",", ":")).replace("<","\\u003c"))
    html = html.replace("/* MOTION_JS */", (HERE/"motion.js").read_text())
    motion_css = HERE/"motion.css"
    html = html.replace("/* MOTION_CSS */", motion_css.read_text() if motion_css.is_file() else "")
    (OUT/"index.html").write_text(html)
    with ZipFile(OUT/"offline-atlas.zip","w") as archive:
        entry=ZipInfo("Lore Coast Cast Atlas.html",date_time=(2026,12,6,0,0,0))
        entry.compress_type=ZIP_DEFLATED
        archive.writestr(entry,html.encode("utf-8"))


def font_path(family, filename):
    candidates = [
        Path("/usr/share/fonts/truetype") / family / filename,
        Path("/usr/share/fonts/truetype/liberation2") / filename,
        Path.home() / "Library/Fonts" / filename,
        Path("/Library/Fonts") / filename,
    ]
    for path in candidates:
        if path.is_file():
            return str(path)
    alternatives = {"LiberationSerif-Regular.ttf":"/System/Library/Fonts/Supplemental/Georgia.ttf",
                    "LiberationSerif-Bold.ttf":"/System/Library/Fonts/Supplemental/Georgia Bold.ttf",
                    "DejaVuSans.ttf":"/System/Library/Fonts/Supplemental/Arial.ttf",
                    "DejaVuSans-Bold.ttf":"/System/Library/Fonts/Supplemental/Arial Bold.ttf"}
    return alternatives[filename]


def wall(rows):
    width, height = 2840, 3240
    sheet = Image.new("RGB",(width,height),"#f7f7ee")
    d = ImageDraw.Draw(sheet)
    def sans(size,bold=False):
        return ImageFont.truetype(font_path("dejavu","DejaVuSans-Bold.ttf" if bold else "DejaVuSans.ttf"),size)
    serif=ImageFont.truetype(font_path("liberation","LiberationSerif-Regular.ttf"),112)
    index, label, small = sans(33,True), sans(22), sans(28)
    d.rectangle((0,0,width,207),fill="#103f48")
    d.text((57,25),"Lore Coast    /    Cast atlas",font=serif,fill="#faf7e8")
    d.text((63,155),"ONE THROUGH ONE HUNDRED     •     CHARACTER RENDER STUDIES",font=small,fill="#b7e8d8")
    cellw,cellh=272,292
    for row in rows:
        n=row["number"]
        x,y=(n-1)%10*cellw+60,(n-1)//10*cellh+239
        d.rounded_rectangle((x+3,y+3,x+cellw-5,y+cellh-4), radius=12, fill="#e6eee3" if (n-1)//10%2==0 else "#eceee5")
        im=Image.open(ART/f"{n:03}.png").convert("RGBA")
        trimmed=im.getbbox()
        if trimmed: im=im.crop(trimmed)
        im.thumbnail((220,196),Image.Resampling.LANCZOS)
        sheet.paste(im, (x+(cellw-im.width)//2,y+12+(196-im.height)//2), im)
        d.text((x+cellw//2,y+226),str(n),font=index,anchor="mm",fill="#173b40")
        d.text((x+cellw//2,y+262),row["name"],font=label,anchor="mm",fill="#335550")
    d.line((62,3181,width-62,3181),fill="#bac8b9",width=2)
    d.text((62,3192),"Studio models 1, 2, 3 and 5   /   Character and formation studies for the remaining cast",font=small,fill="#334e4c")
    sheet.save(OUT/"cast-wall.jpg",quality=93,subsampling=0,optimize=True)


def lines(s, font, size, max_width):
    result, line = [], ""
    for word in s.split():
        test = (line+" "+word).strip()
        if line and stringWidth(test,font,size)>max_width:
            result.append(line)
            line = word
        else:
            line = test
    if line:
        result.append(line)
    return result


def book(rows):
    for alias, family, filename in [
        ("AtlasSans","dejavu","DejaVuSans.ttf"),
        ("AtlasSansBold","dejavu","DejaVuSans-Bold.ttf"),
        ("AtlasSerif","liberation","LiberationSerif-Regular.ttf"),
        ("AtlasSerifBold","liberation","LiberationSerif-Bold.ttf"),
    ]:
        registerFont(TTFont(alias,font_path(family,filename)))
    w,h=1000,830
    pdf=canvas.Canvas(str(OUT/"cast-and-missions.pdf"),pagesize=(w,h),pageCompression=1,invariant=1)
    pdf.setTitle("Lore Coast — One through One Hundred")
    pdf.setAuthor("Lore Coast")
    ink, sea, muted = map(colors.HexColor,["#17363b","#074b50","#47625f"])
    def block(txt,x,y,face,size,color,limit,leading):
        pdf.setFont(face,size);pdf.setFillColor(color)
        for line in lines(txt,face,size,limit):
            pdf.drawString(x,y,line)
            y-=leading
        return y
    for start in range(0,100,4):
        pdf.setFillColor(colors.HexColor("#faf9f2"));pdf.rect(0,0,w,h,fill=1,stroke=0)
        pdf.setFillColor(sea);pdf.rect(0,h-71,w,71,fill=1,stroke=0)
        pdf.setFont("AtlasSerif",35);pdf.setFillColor(colors.white);pdf.drawString(28,h-45,"Lore Coast  /  Cast atlas")
        pdf.setFont("AtlasSans",13);pdf.drawRightString(w-28,h-38,f"ONE THROUGH ONE HUNDRED     /     {start+1:03} – {start+4:03}")
        for j, row in enumerate(rows[start:start+4]):
            n=row["number"]; x=27+(j%2)*478; y=h-90-(j//2)*351
            pdf.setFillColor(colors.HexColor("#dcebe0"));pdf.roundRect(x,y-127,123,127,7,fill=1,stroke=0)
            im=Image.open(ART/f"{n:03}.png").convert("RGBA")
            if im.getbbox(): im=im.crop(im.getbbox())
            pdf.drawImage(ImageReader(im),x+5,y-122,113,117,preserveAspectRatio=True,anchor="c",mask="auto")
            tx=x+136
            pdf.setFillColor(sea);pdf.setFont("AtlasSansBold",10)
            pdf.drawString(tx,y-15,f"{n:03}    /    {row['role'].upper()} MISSION")
            ty=block(row["name"],tx,y-44,"AtlasSerifBold",25,ink,310,26)
            ty=block(row["title"],tx,ty-1,"AtlasSerif",17,ink,307,20)
            ty=block(row["chapter"],tx,ty-2,"AtlasSans",10,muted,305,12)
            first=row['left'];second=row['right'];total=first+second
            q=block(f"{first} + {second} = {total}     /     {total} - {second} = {first}",tx,ty-3,"AtlasSansBold",12,sea,306,13)
            y_text=min(y-145,q-8)
            y_text=block(row["action"],x,y_text,"AtlasSans",11.5,ink,450,14)
            y_text=block("WHEN YOU RETURN",x,y_text-9,"AtlasSansBold",9,sea,450,12)
            end=block(row["payoff"],x,y_text,"AtlasSans",11.5,muted,448,14)
            assert end>y-338,(n,end,y)
            pdf.setStrokeColor(colors.HexColor("#c5d3c8"));pdf.line(x,y-337,x+450,y-337)
        pdf.setFont("AtlasSans",10);pdf.setFillColor(muted);pdf.drawString(28,16,"Art and story proposals   /   Open the offline cast atlas to play each addition and subtraction.")
        pdf.drawRightString(w-28,16,f"{start//4+1:02}  /  25");pdf.showPage()
    pdf.save()


if __name__ == "__main__":
    roster=load_rows()
    atlas(roster)
    wall(roster)
    book(roster)
    print(f"Published {len(roster)} portraits, missions and motion entries.")
