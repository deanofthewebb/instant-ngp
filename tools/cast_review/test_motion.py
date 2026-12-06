#!/usr/bin/env python3
"""Browser validation for all100 offline vector motion studies; requires Playwright/Chromium."""
from pathlib import Path
import shutil
from playwright.sync_api import sync_playwright
import json
ROOT=Path(__file__).resolve().parents[2]
source=(ROOT/'tools/cast_review/motion.js').read_text()
fixture=Path('/tmp/cast-motion-review.html')
fixture.write_text('<!doctype html><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><style>body{margin:0;padding:20px;background:#edf0e7}#motion{max-width:960px;margin:auto}</style><div id="motion"></div><script>'+source+'</script>')
with sync_playwright() as p:
 browser=p.chromium.launch(executable_path=shutil.which('chromium'),headless=True,args=['--no-sandbox'])
 page=browser.new_page(viewport={'width':1040,'height':1000},device_scale_factor=1)
 errors=[];page.on('pageerror',lambda e:errors.append(str(e)))
 page.set_content(fixture.read_text())
 result=page.evaluate('''() => {
 const failures=[],overlaps=[];let checks=0;
 for(let n=1;n<=100;n++){
  const left=n===1?1:Math.floor(n/2),right=n===1?1:n-left;
  window.anim=initCastMotion(document.querySelector('#motion'),n,left,right,{reducedMotion:false});
  const nodes=[...document.querySelectorAll('[data-unit-id]')],expected=n===1?2:n;
  for(const t of [0,.1,.25,.5,.75,.9,1,.5,0]){
   anim.setProgress(t);const s=anim.getState();checks++;
   if(s.cellCount!==expected||new Set(s.unitIds).size!==expected)failures.push([n,t,'count']);
   if([...document.querySelectorAll('[data-unit-id]')].some((node,i)=>node!==nodes[i]||node.getAttribute('opacity')!=='1'))failures.push([n,t,'identity']);
   if(s.positions.some(q=>!Number.isFinite(q.x)||!Number.isFinite(q.y)||q.x<0||q.x>960||q.y<35||q.y>430))failures.push([n,t,'bounds']);
   let worst=0;
   for(let i=0;i<s.positions.length;i++)for(let j=i+1;j<s.positions.length;j++){
    const a=s.positions[i],b=s.positions[j],ox=s.cellSize-Math.abs(a.x-b.x),oy=s.cellSize-Math.abs(a.y-b.y);if(ox>0&&oy>0)worst=Math.max(worst,Math.min(ox,oy));
   }
   if(worst>.6)overlaps.push([n,t,Math.round(worst*100)/100]);
  }
  if(document.querySelector('.cm-equation').textContent!==`${expected} − ${right} = ${left}`)failures.push([n,'split-equation']);
 }
 // Direct controls, explicit endpoint taps, and preference retention across instances.
 anim=initCastMotion(document.querySelector('#motion'),1,1,1,{reducedMotion:true});anim.join();
 if(anim.getState().progress!==1||document.querySelector('.cm-equation').textContent!=='1 + 1 = 2')failures.push(['One join']);
 anim.split();anim.split();if(document.querySelector('.cm-equation').textContent!=='2 − 1 = 1')failures.push(['One split']);
 anim.setReducedMotion(true);anim=initCastMotion(document.querySelector('#motion'),100,90,10);
 if(!anim.getState().reducedMotion)failures.push(['preference persistence']);
 anim.join();if(anim.getState().progress!==1)failures.push(['reduced motion endpoint']);
 let invalid=0;for(const args of [[0,1,1],[2,0,2],[3,2,2],[101,50,51]])try{initCastMotion(document.createElement('div'),...args);}catch(e){invalid++;}
 if(invalid!==4)failures.push(['invalid inputs']);
 return {checks,failures,overlapFrames:overlaps.length,worstOverlaps:overlaps.sort((a,b)=>b[2]-a[2]).slice(0,12)};
}''')
 print(json.dumps(result));print('browserErrors',errors)
 assert not result['failures'], result['failures']
 assert not errors, errors
 assert result['overlapFrames']==0, result['worstOverlaps']
 for n,l,r in [(3,2,1),(15,10,5),(27,20,7),(88,80,8),(100,90,10)]:
  page.evaluate('''([n,l,r])=>{window.anim=initCastMotion(document.querySelector('#motion'),n,l,r,{reducedMotion:false,showUnitLabels:false});anim.setProgress(1)}''',[n,l,r])
  page.locator('.cast-motion').screenshot(path=f'/tmp/cast-motion-{n}.png')
 Path('/tmp/cast-motion-test-results.json').write_text(json.dumps({'tests':result,'browser_errors':errors},indent=2))
 browser.close()
