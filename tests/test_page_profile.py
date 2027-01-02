# Strengths and weak spots on a phone-size page: the browser must agree with the numbers the native build wrote to data/pool_15.json.
import time,json
from playwright.sync_api import sync_playwright
bad=0
def ck(n,ok,x=''):
    global bad; bad+=not ok; print('PASS' if ok else 'FAIL',n,x)
L=json.load(open('data/pool_15.json'))
with sync_playwright() as p:
    b=p.chromium.launch(executable_path='/usr/bin/google-chrome',args=['--no-sandbox']); pg=b.new_page(viewport={'width':390,'height':844},has_touch=True,device_scale_factor=2); err=[]
    pg.on('pageerror',lambda e:err.append(str(e))); pg.on('console',lambda m:err.append(m.text) if m.type=='error' and 'fonts' not in m.text and 'ERR_' not in m.text else None)
    pg.goto('http://localhost:8123/index.html'); pg.wait_for_function("document.getElementById('len').textContent.includes('seconds')",timeout=60000); pg.select_option('#rd','15')
    ck('the pool is listed by hero',pg.locator('#ps optgroup').count()==9 and pg.locator('#ps option').count()==len(L)+1); ck('all six heroes side by side',pg.locator('.hg').count()==6); pg.locator('#prof').screenshot(path='/tmp/p0.png')
    i=next(i for i,m in enumerate(L) if m['n']=='real:crow5'); pg.select_option('#ps',str(i)); t=pg.inner_text('#po'); ck('a pool build opens at once',f"stronger than {round(L[i]['p'])}%" in t,t[:70]); pg.locator('#prof').screenshot(path='/tmp/p1.png')
    pg.click('#pl0'); ck('it can go on my board','on your board' in pg.inner_text('#pm')); s=time.time(); pg.click('#pf'); time.sleep(.5); pg.wait_for_function("!document.getElementById('pf').disabled",timeout=240000); t2=pg.inner_text('#po'); print('     ',pg.inner_text('#pm')); ck('checked in under a minute',time.time()-s<60)
    import re; n=int(re.search(r'stronger than (\d+)%',t2)[1]); ck('same strength as the native build',abs(n-L[i]['p'])<=5,n)
    def part(t,a): t=t.split(a)[1]; return [x for x in t.split('\n')[1:9] if x and not re.match(r'[+−\d]',x)]
    a,b2=part(t,'What breaks it')[:2],part(t2,'What breaks it')[:4]; ck('and the same weakest point',a[0] in b2,(a,b2)); pg.locator('#prof').screenshot(path='/tmp/p2.png')
    ck('no sideways scroll',pg.evaluate('document.documentElement.scrollWidth')<=390); ck('no script errors',not err,err[:3])
print('FAILED' if bad else 'all profile checks passed',bad)
