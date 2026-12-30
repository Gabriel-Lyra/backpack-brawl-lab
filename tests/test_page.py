import sys,time
from playwright.sync_api import sync_playwright
bad=0
def ck(n,ok,x=''):
    global bad; bad+=not ok; print('PASS' if ok else 'FAIL',n,x)
with sync_playwright() as p:
    b=p.chromium.launch(executable_path='/usr/bin/google-chrome',args=['--no-sandbox'])
    pg=b.new_page(viewport={'width':390,'height':844},has_touch=True); err=[]
    pg.on('pageerror',lambda e:err.append(str(e))); pg.on('console',lambda m:err.append(m.text) if m.type=='error' and 'fonts' not in m.text and 'ERR_' not in m.text else None)
    pg.goto('http://localhost:8123/index.html')
    pg.wait_for_function("document.getElementById('len').textContent.includes('seconds')",timeout=60000)
    ck('first fight runs by itself',True,pg.inner_text('#wa')+' vs '+pg.inner_text('#wb')+', '+pg.inner_text('#len'))
    ck('no sideways scroll on a phone',pg.evaluate('document.documentElement.scrollWidth')<=390,pg.evaluate('document.documentElement.scrollWidth'))
    w=int(pg.inner_text('#wa')[:-1]); ck('opens on the real fight and the real winner wins it',w>=90,w)
    ck('hero and item levels of the real fight are shown',[pg.input_value('#'+k) for k in('lv0','lx0','hl0','lv1','lx1','hl1')]==['15','8','20','8','3','4'],[pg.input_value('#'+k) for k in('lv0','lx0','hl0','lv1','lx1','hl1')])
    pg.screenshot(path='/tmp/p7.png'); pg.click('#vs'); time.sleep(.3); fx=pg.inner_text('#fx'); import re; h=[int(x) for x in re.findall(r'(\d+) at 15s',fx)]; ck('haste view: about 80 at 15s, as in the real fight',h and 65<=h[0]<=100,fx[:90]); pg.locator('#res').screenshot(path='/tmp/p5.png'); pg.click('#vh')
    pg.select_option('#pre0',label='Fight 1: Crow, Morrow (lost)'); time.sleep(2); pg.select_option('#pre1',label='Fight 1: OldenGloss96, Pepper (won)'); time.sleep(2.5); ck('first real fight loads with its boon','folded steel 246' in pg.inner_text('#in0').lower() and 'blocked' in pg.inner_text('#dmg'),pg.inner_text('#in1')[:120].replace('\n',' ')); pg.locator('.side').nth(1).screenshot(path='/tmp/p6.png')
    pg.select_option('#pre0',label='Round 16, full board from your storage'); time.sleep(2); ck('the storage board loads with 35 items','35 items' in pg.inner_text('#in0'),pg.inner_text('#in0')[:80].replace('\n',' '))
    pg.select_option('#pre0',label='Round 16, your board with 5 swaps'); time.sleep(2); ck('the 5-swap board loads with 26 items','26 items' in pg.inner_text('#in0'),pg.inner_text('#in0')[:80].replace('\n',' '))
    n=pg.locator('#pre0 option').count(); ck('boards to load',n>20,n)
    # human Ronan board vs human morrow board: native engine says ~100%
    pg.select_option('#pre0',label='Ronan, 7.1.1'); time.sleep(1.5); pg.select_option('#pre1',label='Morrow, August'); time.sleep(2.5); w=pg.inner_text('#wa'); ck('page agrees with the native engine (Ronan beats Morrow ~100%)',int(w[:-1])>=97,w)
    # tap an item
    pg.locator('#b0').scroll_into_view_if_needed(); bx=pg.locator('#b0').bounding_box(); c=bx['width']/9; pg.mouse.click(bx['x']+2.5*c,bx['y']+.5*c); ck('tapping an item shows its text','Tap an item' not in pg.inner_text('#in0') and len(pg.inner_text('#in0'))>40,pg.inner_text('#in0')[:60].replace('\n',' '))
    pg.locator('.side').nth(0).locator('[data-a=del]').click(); t=pg.inner_text('#in0'); ck('remove works','17 items' in t,t[:30]); pg.locator('.side').nth(0).locator('[data-a=undo]').click(); ck('undo works','18 items' in pg.inner_text('#in0'))
    pg.locator('.side').nth(0).locator('[data-a=del]')
    # drag Morrow's Golden Skull is at row1,col0 -> free cell check via arrange
    pg.select_option('#pre0',label='Morrow, August'); time.sleep(1.5); pg.select_option('#pre1',label='Nymphedora, low level'); time.sleep(2); a=int(pg.inner_text('#wa')[:-1]); pg.locator('.side').nth(0).locator('[data-a=arr]').click(); pg.wait_for_function("!document.querySelector('#run').disabled&&document.getElementById('len').textContent.includes('seconds')",timeout=90000); z=int(pg.inner_text('#wa')[:-1]); ck('Arrange for me never makes it worse',z>=a-3,f'{a}% -> {z}%')
    pg.fill('#q0','dagger'); time.sleep(.3); ck('item search finds Dagger',pg.locator('#h0 button').count()>0)
    pg.keyboard.press('Escape'); pg.mouse.click(10,5)
    pg.select_option('#lv0','20'); time.sleep(3); ck('item level per side works','seconds' in pg.inner_text('#len') or 'layout' in pg.inner_text('#len'),pg.inner_text('#wa'))
    pg.reload(); pg.wait_for_function("document.getElementById('len').textContent.includes('seconds')",timeout=60000); ck('boards survive a reload',pg.input_value('#lv0')=='20' and pg.input_value('#lv1')=='1')
    pg.locator('#pl button').first.click(); time.sleep(3); ck('loading a plan puts it on the board',pg.input_value('#rd')=='4'); 
    ck('no script errors',not err,err[:3])
    pg.screenshot(path='/tmp/p1.png'); pg.evaluate("document.querySelector('#res').scrollIntoView()"); time.sleep(.5); pg.screenshot(path='/tmp/p2.png'); pg.evaluate("document.querySelector('#plans').scrollIntoView()"); time.sleep(.3); pg.screenshot(path='/tmp/p3.png')
    d=b.new_page(viewport={'width':1200,'height':900},color_scheme='dark'); d.goto('http://localhost:8123/index.html'); d.wait_for_function("document.getElementById('len').textContent.includes('seconds')",timeout=60000); time.sleep(1); d.screenshot(path='/tmp/p4.png'); b.close()
print('FAILED' if bad else 'all page checks passed',bad)
