#!/usr/bin/env python3
"""Simulated touch/control test; does not establish physical-iPad support."""
from pathlib import Path
import shutil
from playwright.sync_api import sync_playwright
import json
ROOT=Path(__file__).resolve().parents[2]
source=(ROOT/'tools/cast_review/motion.js').read_text()
html='<meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><style>body{margin:0;padding:16px;background:#edf0e7}#motion{max-width:960px;margin:auto}</style><div id="motion"></div><script>'+source+'</script>'
with sync_playwright() as p:
 browser=p.chromium.launch(executable_path=shutil.which('chromium'),headless=True,args=['--no-sandbox'])
 page=browser.new_page(viewport={'width':1024,'height':768},has_touch=True,is_mobile=True)
 page.set_content(html)
 page.evaluate("window.anim=initCastMotion(document.querySelector('#motion'),12,7,5,{duration:150,reducedMotion:false})")
 page.locator('.cm-join').tap();page.wait_for_timeout(250)
 assert page.evaluate('anim.getState().progress')==1
 assert page.locator('.cm-equation').inner_text()=='7 + 5 = 12'
 page.locator('.cm-split').tap();page.wait_for_timeout(250)
 assert page.evaluate('anim.getState().progress')==0
 assert page.locator('.cm-equation').inner_text()=='12 − 5 = 7'
 page.get_by_label('Reduce motion').tap()
 page.locator('.cm-join').tap()
 assert page.evaluate('anim.getState().progress')==1
 page.locator('.cm-split').tap()
 assert page.evaluate('anim.getState().progress')==0
 page.get_by_label('Show each unit’s ID').tap()
 assert page.locator('[data-role="unit-ID-overlay"] text').count()==12
 buttons=page.locator('.cm-actions button').evaluate_all('(buttons)=>buttons.map(b=>({height:b.getBoundingClientRect().height,width:b.getBoundingClientRect().width}))')
 assert all(b['height']>=44 and b['width']>=44 for b in buttons)
 for width,height in [(1024,768),(1366,1024),(820,1180)]:
  page.set_viewport_size({'width':width,'height':height})
  assert page.evaluate('document.documentElement.scrollWidth<=innerWidth')
 print('PASS: touch join/subtract, reduced-motion actions, unit labels, >=44px targets, three responsive browser sizes. Not a physical-device test.')
 browser.close()
