"""Render every atlas equation into a chaptered H.264 film with the offline SVG animator."""
import argparse
import base64
import json
from io import BytesIO
from pathlib import Path
import shutil
import subprocess
from tempfile import TemporaryDirectory

from PIL import Image, ImageDraw, ImageFont
from playwright.sync_api import sync_playwright

from build import ART, HERE, OUT, font_path, load_rows

WIDTH, HEIGHT = 1024, 640
FPS, STEPS = 18, 21
HOLD = 10
# Hold separated partners, join, hold, split, hold separated partners.
DURATION = (3*HOLD+2*STEPS)/FPS


def capture_states(page, row):
    return page.evaluate("""async ({n,l,r,steps})=>{
      if(window.demo) window.demo.destroy();
      window.demo=initCastMotion(document.querySelector('main'),n,l,r);
      const svg=document.querySelector('.cm-stage');
      const css=[...document.querySelectorAll('style')].map(s=>s.textContent)
        .join('').replaceAll('.cast-motion ','');
      const style=document.createElementNS(svg.namespaceURI,'style');style.textContent=css;
      const surface=document.createElement('canvas');surface.width=690;surface.height=338;
      const ctx=surface.getContext('2d');
      const images=[];
      for(let i=0;i<=steps;i++){
        window.demo.setProgress(i/steps);
        const current=svg.cloneNode(true);
        current.prepend(style.cloneNode(true));
        current.setAttribute('width','960');current.setAttribute('height','470');
        const data=new XMLSerializer().serializeToString(current);
        const im=new Image();im.src='data:image/svg+xml;charset=utf-8,'+encodeURIComponent(data);
        await im.decode();ctx.drawImage(im,0,0,690,338);
        images.push(surface.toDataURL('image/png').split(',')[1]);
      }
      return images;
    }""", {"n":row['number'],"l":row['left'],"r":row['right'],"steps":STEPS})


def wrapped(draw, text, pos, font, color, max_width, leading):
    x,y=pos;line=""
    for word in text.split():
        trial=(line+" "+word).strip()
        if line and draw.textlength(trial,font=font)>max_width:
            draw.text((x,y),line,font=font,fill=color)
            y+=leading
            line=word
        else: line=trial
    if line:
        draw.text((x,y),line,font=font,fill=color)
        y+=leading
    return y


def layout(row,fonts):
    im=Image.new('RGB',(WIDTH,HEIGHT),'#faf9f2')
    d=ImageDraw.Draw(im);ink='#17373c';sea='#0c4a50'
    d.rectangle((0,0,WIDTH,73),fill=sea)
    d.text((22,9),'Lore Coast',font=fonts['brand'],fill='#fff9e8')
    d.text((217,28),'CAST IN MOTION',font=fonts['small'],fill='#b7e1ca')
    d.text((1000,28),f"{row['number']:03} / 100",font=fonts['small'],fill='#e7f1df',anchor='ra')
    d.rounded_rectangle((21,96,294,423),radius=10,fill='#dcebdd')
    portrait=Image.open(ART/f"{row['number']:03}.png").convert('RGBA')
    if portrait.getbbox():portrait=portrait.crop(portrait.getbbox())
    portrait.thumbnail((248,295),Image.Resampling.LANCZOS)
    im.paste(portrait,(158-portrait.width//2,258-portrait.height//2),portrait)
    d.text((22,442),row['role'].upper()+' MISSION',font=fonts['small'],fill=sea)
    name_end=wrapped(d,row['name'],(20,466),fonts['name'],ink,285,39)
    wrapped(d,row['title'],(22,name_end+2),fonts['body'],ink,275,24)
    d.line((313,97,313,597),fill='#c8d4c7',width=1)
    d.line((24,605,1000,605),fill='#c8d4c7',width=1)
    d.text((23,613),row['chapter'],font=fonts['caption'],fill='#3b5953')
    d.text((1000,613),'ARITHMETIC MOVEMENT STUDY',font=fonts['caption'],fill='#3b5953',anchor='ra')
    return im


def film_rows(rows, output, start, stop):
    selected=rows[start-1:stop]
    for row in selected:
        path=ART/f"{row['number']:03}.png"
        if not path.is_file():
            raise FileNotFoundError(path)
    def font(filename,size):
        family="liberation" if filename.startswith("Liberation") else "dejavu"
        return ImageFont.truetype(font_path(family,filename),size)
    fonts={k:font(f,s) for k,(f,s) in {
        'small':('DejaVuSans-Bold.ttf',14),'brand':('LiberationSerif-Regular.ttf',39),
        'name':('LiberationSerif-Regular.ttf',41),'equation':('DejaVuSans-Bold.ttf',40),
        'caption':('DejaVuSans.ttf',13),'beat':('DejaVuSans.ttf',15),'body':('DejaVuSans.ttf',19)}.items()}
    with TemporaryDirectory() as temp, sync_playwright() as pw:
        metadata=Path(temp)/'chapters.ffmetadata'
        content=[';FFMETADATA1','title=Lore Coast — Cast in motion']
        for i,row in enumerate(selected):
            content.extend(['[CHAPTER]','TIMEBASE=1/1000',f'START={round(i*DURATION*1000)}',f'END={round((i+1)*DURATION*1000)}',f"title={row['number']}. {row['name']}"])
        metadata.write_text('\n'.join(content)+'\n')
        cmd=['ffmpeg','-loglevel','error','-nostdin','-y','-f','rawvideo','-pixel_format','rgb24','-video_size',f'{WIDTH}x{HEIGHT}','-framerate',str(FPS),'-i','pipe:0','-f','ffmetadata','-i',str(metadata),'-map','0:v','-map_metadata','1','-map_chapters','1','-c:v','libx264','-preset','veryfast','-crf','23','-pix_fmt','yuv420p','-movflags','+faststart',str(output)]
        browser=pw.chromium.launch(headless=True,executable_path=shutil.which('chromium'),args=['--no-sandbox'])
        page=browser.new_page();page.set_content('<main></main>')
        page.add_script_tag(path=str(HERE/'motion.js'))
        with subprocess.Popen(cmd,stdin=subprocess.PIPE) as writer:
            for row in selected:
                states=[Image.open(BytesIO(base64.b64decode(s))).convert('RGB') for s in capture_states(page,row)]
                base=layout(row,fonts);l,r=row['left'],row['right'];n=l+r
                for direction in ('Addition','Subtraction'):
                    panel=base.copy();d=ImageDraw.Draw(panel)
                    d.text((332,105),direction.upper(),font=fonts['small'],fill='#47645f')
                    equation=f'{l} + {r} = {n}' if direction=='Addition' else f'{n} − {r} = {l}'
                    d.text((328,125),equation,font=fonts['equation'],fill='#17373c')
                    bottom=wrapped(d,row['payoff'],(332,525),fonts['beat'],'#2f504b',663,18)
                    if bottom>606:
                        raise ValueError('Payoff exceeds frame for '+row['name'])
                    order=([0]*HOLD+list(range(1,STEPS+1))+[STEPS]*(HOLD//2)
                           if direction=='Addition' else [STEPS]*(HOLD-HOLD//2)+list(range(STEPS-1,-1,-1))+[0]*HOLD)
                    for frame in order:
                        panel.paste(states[frame],(325,185))
                        writer.stdin.write(panel.tobytes())
                if row['number']%10==0: print(f"Filmed through {row['number']}",flush=True)
            writer.stdin.close()
            if writer.wait():raise RuntimeError('film encoder failed')
        browser.close()


if __name__=='__main__':
    parser=argparse.ArgumentParser()
    parser.add_argument('--start',type=int,default=1);parser.add_argument('--stop',type=int,default=100)
    parser.add_argument('--out',type=Path,default=OUT/'cast-in-motion.mp4')
    args=parser.parse_args()
    if not 1<=args.start<=args.stop<=100:parser.error('choose characters 1–100')
    with TemporaryDirectory(dir=args.out.parent) as temp_output:
        finished=Path(temp_output)/args.out.name
        film_rows(load_rows(verify_portraits=False),finished,args.start,args.stop)
        finished.replace(args.out)
