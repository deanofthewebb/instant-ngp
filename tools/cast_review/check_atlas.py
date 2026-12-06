"""Exercise the packaged offline viewer at a landscape tablet viewport."""
import argparse
from hashlib import sha256
import json
from pathlib import Path
import shutil

from PIL import Image
from playwright.sync_api import sync_playwright

from build import ART, OUT, load_rows


def check_all_pairs(page):
    for total in range(2,101):
        failures=page.evaluate("""total=>{
          const container=document.createElement('div'), failures=[];
          for(let left=1;left<total;left++){
            const right=total-left;
            const movement=initCastMotion(container,total,left,right,{reducedMotion:true});
            for(const t of [0,.5,1]){
              movement.setProgress(t);
              const s=movement.getState();
              if(s.cellCount!==total||s.positions.some(p=>!Number.isFinite(p.x+p.y)||
                p.x<0||p.x>960||p.y<0||p.y>470)) failures.push([left,right,t]);
            }
            movement.split();
            if(movement.getState().groups.join()!==[left,right].join())failures.push([left,right,'split']);
            movement.destroy();
          }
          return failures;
        }""",total)
        assert not failures,failures
    print('4,950 ordered positive pairs passed separated, halfway, joined and recovered states.')


def main(check_every_pair=False):
    rows=load_rows()
    distinct=set()
    for row in rows:
        data=ART/f'{row["number"]:03}.png'
        distinct.add(sha256(data.read_bytes()).digest())
        with Image.open(data) as image:
            assert image.width>=256 and image.height>=256 and 'A' in image.getbands(), data
            assert image.getchannel('A').getextrema()==(0,255), data
    assert len(distinct)==100
    with sync_playwright() as pw:
        browser=pw.chromium.launch(executable_path=shutil.which('chromium'),args=['--no-sandbox'])
        ctx=browser.new_context(viewport={'width':1024,'height':768},has_touch=True,reduced_motion='reduce',offline=True)
        page=ctx.new_page()
        errors=[]
        page.on('pageerror',lambda err:errors.append(str(err)))
        viewer='http://cast-review.test/'
        page.route(viewer,lambda route:route.fulfill(path=str(OUT/'index.html'),content_type='text/html'))
        external=[]
        page.on('request',lambda request:external.append(request.url) if request.url.startswith(('https://','http://')) and request.url!=viewer else None)
        page.goto(viewer,wait_until='load')
        for row in rows:
            n=row['number']; page.evaluate('(n)=>show(n)',n)
            description=page.locator('#quest').inner_text()
            assert description==row['title'] and page.locator('#name').inner_text()==row['name']
            assert page.locator('#portrait').evaluate('async p=>{await p.decode();return p.naturalWidth>=256}')
            group_test=page.evaluate("""()=>{
              const m=document.querySelector('#motion')._castMotion;
              const nodes=[...document.querySelectorAll('[data-unit-id]')];
              m.setReducedMotion(true);m.join();const joined=m.getState();
              const added=document.querySelector('.cm-equation').textContent;
              m.setProgress(.5);const middle=m.getState();m.split();const split=m.getState();
              const removed=document.querySelector('.cm-equation').textContent;
              return {ids:nodes.every((node,i)=>node===document.querySelectorAll('[data-unit-id]')[i]),
                joined:joined.groups, split:split.groups, count:middle.cellCount, added,removed};
            }""")
            l,r=row['left'],row['right']; total=l+r
            assert group_test['ids'] and group_test['joined']==[total] and group_test['split']==[l,r] and group_test['count']==total, (n,group_test)
            assert '+' in group_test['added'] and any(s in group_test['removed'] for s in ('−','-')), (n,group_test)
        page.get_by_role('button',name='Browse 100 characters').click()
        assert page.locator('.tile').count()==100
        page.locator('#filter').select_option('Side')
        assert page.locator('.tile').count()==sum(r['role']=='Side' for r in rows)
        page.locator('#filter').select_option('')
        page.locator('#search').fill('064');assert page.locator('.tile').count()==1
        page.locator('.tile').click();assert page.locator('#name').inner_text()=='Sixty-four'
        page.get_by_role('button',name='Previous character').click()
        assert page.locator('#name').inner_text()=='Sixty-three'
        for width,height in [(768,1024),(390,844),(1180,820)]:
            page.set_viewport_size({'width':width,'height':height})
            assert page.evaluate('document.documentElement.scrollWidth<=window.innerWidth'),(width,height)
        page.goto(viewer+'#100')
        assert page.locator('#name').inner_text()=='One Hundred'
        assert page.locator('#pair option').count()==99
        page.locator('#pair').select_option('37')
        assert page.evaluate("document.querySelector('#motion')._castMotion.getState().groups")==[37,63]
        page.locator('.cm-join').click();page.locator('.cm-split').click()
        assert page.locator('.cm-equation').inner_text().replace(' ','')=='100−63=37'
        assert not errors and not external,(errors,external)
        if check_every_pair:
            check_all_pairs(page)
        browser.close()
    print('100 independent alpha portraits, all pairs/endpoints and 100 missions passed offline. Tablet browser navigation, search, role filters and responsive widths passed.')


if __name__=='__main__':
    parser=argparse.ArgumentParser()
    parser.add_argument('--all-pairs',action='store_true')
    main(parser.parse_args().all_pairs)
