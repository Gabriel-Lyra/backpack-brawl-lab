# Screenshot in, better board out, on a phone-size page. usage: test_page_coach.py <folder with shop_full.jpg, shop_empty.jpg, fight2.jpg>
import sys,time,json
from playwright.sync_api import sync_playwright
D=sys.argv[1]; bad=0
def ck(n,ok,x=''):
    global bad; bad+=not ok; print('PASS' if ok else 'FAIL',n,x)
with sync_playwright() as p:
    b=p.chromium.launch(executable_path='/usr/bin/google-chrome',args=['--no-sandbox']); pg=b.new_page(viewport={'width':390,'height':844},has_touch=True,device_scale_factor=2); err=[]
    pg.on('pageerror',lambda e:err.append(str(e))); pg.on('console',lambda m:err.append(m.text) if m.type=='error' and 'fonts' not in m.text and 'ERR_' not in m.text else None)
    pg.goto('http://localhost:8123/index.html'); pg.wait_for_function("document.getElementById('len').textContent.includes('seconds')",timeout=60000)
    cm=lambda:pg.inner_text('#cm'); idle=lambda t:pg.wait_for_function("!document.getElementById('bs').disabled",timeout=t*1000)
    pg.screenshot(path='/tmp/c0.png')
    pg.set_input_files('#f0',D+'/shop_full.jpg'); time.sleep(1); idle(120); print('    ',cm()); ck('the shop screenshot is read','Read 26 items, 16 bags and 10 in storage' in cm()); ck('levels come from your saved board',[pg.input_value('#'+k) for k in('lv0','lx0','hl0')]==['8','3','5']); pg.wait_for_timeout(1); ck('it asks about the glowing orb','Rock' in pg.inner_text('#chk'),pg.inner_text('#chk').replace(chr(10),' '))
    pg.locator('#coach').screenshot(path='/tmp/c1.png'); pg.locator('#boards').screenshot(path='/tmp/c1b.png')
    pg.select_option('#rd','16'); time.sleep(3); pg.click('#bs'); t=time.time(); time.sleep(1); idle(240); print('     swaps took %.0fs:'%(time.time()-t),pg.inner_text('#ch'),'|',pg.inner_text('#sw').replace(chr(10),' ')); 
    import re; n=[int(x) for x in re.findall(r'(\d+)%',pg.inner_text('#ch'))]; ck('swaps add 8 points or more',len(n)==2 and n[1]-n[0]>=8,n); ck('the reasons are listed',pg.locator('#why tbody tr').count()>=6); ck('no sideways scroll',pg.evaluate('document.documentElement.scrollWidth')<=390)
    pg.locator('#coach').screenshot(path='/tmp/c2.png'); pg.click('#un'); time.sleep(1); ck('my board comes back','back' in cm())
    pg.click('#rb'); t=time.time(); time.sleep(1); idle(240); print('     rebuild took %.0fs:'%(time.time()-t),pg.inner_text('#ch')); n=[int(x) for x in re.findall(r'(\d+)%',pg.inner_text('#ch'))]; ck('rebuild adds 8 points or more in under 100s',len(n)==2 and n[1]-n[0]>=8 and time.time()-t<100,n); pg.locator('#coach').screenshot(path='/tmp/c3.png')
    pg.set_input_files('#f0',D+'/fight2.jpg'); time.sleep(1); idle(120); print('    ',cm()); ck('a finished fight loads both boards',"opponent's board" in cm())
    pg.click('#cp'); time.sleep(1); idle(120); ck('compare works',pg.locator('#why tbody tr').count()>=6,pg.inner_text('#why').replace(chr(10),' ')[:140])
    pg.set_input_files('#f0',D+'/shop_empty.jpg'); time.sleep(1); idle(120); print('    ',cm()); ck('empty bags and a full storage are read','Read 0 items, 16 bags' in cm()); pg.click('#rb'); time.sleep(1); idle(240); print('    ',cm(),pg.inner_text('#ch')); ck('a board is built from storage alone','new board' in pg.inner_text('#ch'),pg.inner_text('#ch'))
    pg.reload(); pg.wait_for_function("document.getElementById('len').textContent.includes('seconds')",timeout=60000); ck('storage survives a reload','tap one' in pg.inner_text('#pn'),pg.inner_text('#pn'))
    ck('no script errors',not err,err[:3])
print('FAILED' if bad else 'all coach checks passed',bad)
