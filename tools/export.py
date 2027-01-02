import sys,json,os
sys.path.insert(0,os.path.dirname(__file__))
import effects as C
from effects import *
stage=2; C.STAGE=2
BAG={'medium-bag':1,'stamina-sack':2,'armor-pack':3,'bolstering-bag':4,'fanny-pack':5,'critical-sack':6,'cast-net':7,'drift-net':8,'bottom-trawl':9,'radiance-satchel':11,'shadow-satchel':12,'toolbox':13}
HEROES=['Nymphedora','Chana','Mycella','Pepper','Ronan','Morrow','Sage','Harkon','Dorf','Tink','Zahir']
FILL={'Mycella':['mindcap','fleshcap','mindcap','rotcap'],'Pepper':['butter','spicy-sausage','butter','loaf-of-bread'],'Zahir':['diamond-dust','golden-gravel'],'x':['butter-like']}
CH=['stinkbug','frost-emblem','stinkbug','frost-emblem','stinkbug']
SLOTS={'walkermelon':2,'fleshcap-cluster':1,'armed-walkermelon':3,'fleshcap-colony':2,'apple-fritter-critter':2,'inkblood-infestor':3,'sentient-walkermelon':4,'blind-bake-pie':2,'perpetual-stew':[1,2,4][stage],'charcuterie-shield':2,'head-chef-s-skewer':3,'mystery-stew':3,'foul-brew':3,'hag-s-cauldron':5,'engraved-was':1,'sand-sprite':1,'glass-sprite':1,'runed-scimitar':2,'sand-golem':2,'apophian-saif':2,'god-king-khopesh':2,'canopic-jar':4}
LV=json.load(open('data/leaves.json'))
LV_FRAC={'mid':.5,'max':1.}.get(sys.argv[1] if len(sys.argv)>1 else '',0.); MAXL=LV_FRAC>0; stats={'lvl':0,'miss':[]}
def insert(t,i,new):
    # put `new` after action i, widening any chance/cost gate that covers i so the new actions stay behind it
    for j,x in enumerate(t['a'][:i+1]):
        if x[0] in(0,1) and j+x[8]>=i: x[8]+=len(new)
    t['a'][i+1:i+1]=new
def leveled(k,tr):
    """Add the item's level ability with every 'a -> b' range at its top value."""
    t=D[k].get('lvl','')
    if not t: return tr
    stats['lvl']+=1
    def mid(m):
        a,b=float(m[1]),float(m[3]); v=a+(b-a)*LV_FRAC; return f'{round(v)}%' if m[2] else f'{round(v,1):g}'
    t=re.sub(r'\+?([\d.]+)(%?) → \+?([\d.]+)%?',mid,t)
    t=re.sub(r'(\[Star\][^\n]*?) to gain ',r'\1 gains ',t)
    t=re.sub(r'100% chance (?:to:? ?|for )?','',t).replace('to skip','skip').replace('explode a second time','activate again').replace('be invulnerable for 1.5 seconds instead','Become invulnerable for 1.5 seconds').replace('cleanse 1 of each [Debuff]','cleanse 6 [Debuff]')
    L=[x.strip() for x in t.split('\n') if x.strip()]; H=L[0].lower(); body=[x for x in L[1:]]
    import copy
    main=[x for x in tr if x['t'] not in(0,22,27)] or tr
    again=[re.match(r'(?:(\d+)% chance to )?activate again$',x.lower().rstrip('.')) for x in body]
    if any(again):
        p=next(m for m in again if m)[1]
        want=[x for x in tr if x['t']==(0 if 'start of' in H or 'time of day' in H else 1)] or main
        for x in want:
            c=copy.deepcopy(x['a']); g=[]
            if p: g=[a[:] for a in compile_item(k,'On hit:\n'+p+'% chance to gain 1 [Luck]')[0]['a'][:1]]; g[0][8]=len(c)
            x['a']=x['a']+g+c
        return tr
    if re.match(r'when (this|this item|blocking|using)\b',H) and not H.startswith('when this gains'):
        n=len(C.bad); r=compile_item(k,'On hit:\n'+'\n'.join(body)); new=r[0]['a'] if r else []
        if len(C.bad)>n or not new: stats['miss'].append(k); del C.bad[n:]; return tr
        ops=[11] if 'blocking' in H else [1] if 'mana' in H else [3] if 'inflicts' in H else None
        for x in main:
            ix=[i for i,a in enumerate(x['a']) if ops is None or a[0] in ops]
            if ix: insert(x,ix[-1] if ops!=[1] else len(x['a'])-1,copy.deepcopy(new)); 
            if ix and ops: break
        else:
            if ops: stats['miss'].append(k)
        return tr
    n=len(C.bad); r=compile_item(k,'\n'.join(L))
    if len(C.bad)>n: stats['miss'].append(k); del C.bad[n:]
    return tr+r
out=[];meta=[]
for k,d in D.items():
    if k=='jetsam': continue
    if d['pool']=='Boon': continue
    if False: continue
    isf=any(x in d['tyraw'].split(' · ') for x in('Shallow','Deep','Abyssal')) and not d['recipe']
    ty=d['tyraw']; tm=0
    parts=ty.split(' · ')[1:]
    for t in parts:
        t=t.strip(); tm|=B.get({'Melee Weapon':'M','Ranged Weapon':'R'}.get(t,'P' if t=='Pet' else t),0)
    bag=(BAG.get(k,10) if 'Bag' in ty.split(' · ')[1:] else 0)
    if not d['cells']: continue
    n=d['name']; cnt={}
    for w in('Dragonleaf','Cactus','Starbloom'):
        m=re.search(r'This counts as (?:(\d+)|a) '+w,d['eff']); 
        if n==w: cnt[w]=1
        elif m: cnt[w]=int(m[1] or 1)
        if w in cnt: tm|=B[w]
    if n in('Rock','Lava Rock'): tm|=B['Rock']
    if 'Golem' in n: tm|=B['Golem']
    mult=max(cnt.values()) if cnt else 1
    S=d['stats']; f=lambda s:float(re.match(r'[\d.]+',s.replace(',',''))[0]) if s else 0
    dm=S.get('Damage','0–0').replace('-','–').split('–'); lo,hi=float(dm[0]),float(dm[-1])
    tr=[] if bag else compile_item(k)
    if MAXL and not bag:
        tr=leveled(k,tr); add=d.get('lvladd','')
        g=lambda n:LV_FRAC*float((re.search(r'\+([\d.]+)%? \['+n+r'\]',add) or [0,0])[1])
        if hi: lo+=g('Damage');hi+=g('Damage')
    cd=f(S.get('Cooldown',''))
    ev=[t['p'][0] for t in tr if t['t']==1]
    if ev and hi==0: cd=ev[0]
    uses=int(f(S.get('Uses','0'))) if ('Potion' in ty or 'thrown once' in d['eff'] or n=='Snake Oil' or 'Bolt' in ty.split(' · ') and 'Uses' in S) else 0
    gold=d['gold'] or 0
    ab=[]
    if k in SLOTS:
        fill=CH if k in('foul-brew','hag-s-cauldron') else FILL.get(d['pool'],['coconut','mana-x']) 
        if k=='mystery-stew': fill=['coconut','carp','coconut']
        for i in range(SLOTS[k]):
            q=fill[i%len(fill)]; ab.append(q); gold+=D[q]['gold'] if d['pool']!='Mycella' else 3
        C.D['_ab']={'name':'ab','eff':'Every 1 seconds:\n'+'\n'.join(D[q]['absorb'] for q in ab),'tyraw':'','pool':''}
        abp=compile_item('_ab')[0]['a']; del C.D['_ab']
    else: abp=[]
    ing=[]   # what this ingredient does once something absorbs it
    if d.get('absorb'):
        C.D['_in']={'name':'in','eff':'Every 1 seconds:\n'+d['absorb'],'tyraw':'','pool':''}; n0=len(C.bad); r=compile_item('_in'); ing=r[0]['a'] if r else []; del C.D['_in'],C.bad[n0:]
    foods=1 if 'for every [Star] [Type Food] of another type' in d['eff'] else 0
    imm=1 if 'not affected by [Slow]' in d['eff'] and k!='fur-boots' else 0
    cells=d['cells'];stars=d['stars']
    pool=HEROES.index(d['pool'])+1 if d['pool'] in HEROES else 0
    rar=['Common','Rare','Epic','Legendary','Mythic','Unique','Relic','Special'].index(d['rar'])
    if rar in(5,6): gold=0
    L=[k,pool,rar,int(gold),len(LV.get(k,[k])),tm,mult,lo,hi,cd,f(S.get('Accuracy','0'))+(g('Accuracy') if MAXL and not bag else 0),f(S.get('Stamina cost','0')),f(S.get('Crit chance','0'))+(g('Crit Chance') if MAXL and not bag else 0),f(S.get('Crit damage','0'))+(g('Crit Damage') if MAXL and not bag else 0),uses,foods,imm,bag]
    s=' '.join(map(str,L))+f"\n{len(cells)} "+' '.join(f'{a} {b}' for a,b in cells)+f"\n{len(stars)} "+' '.join(f'{a} {b}' for a,b in stars)
    allt=[(t['t'],(t['p']+[0,0,0,0])[:4],t['a']) for t in tr]+([(50,[0,0,0,0],abp)] if abp else [])+([(51,[0,0,0,0],ing)] if ing else [])
    s+=f"\n{len(allt)}\n"
    for t,p,a in allt:
        s+=f"{t} {' '.join(str(float(x)) for x in p)} {len(a)}\n"+''.join(' '.join(repr(float(x)) for x in y)+'\n' for y in a)
    out.append(s); meta.append({'k':k,'gold':gold,'ab':ab})
open(f'data/items_{sys.argv[1]}.txt' if MAXL else 'data/items.txt','w').write(f"{len(out)}\n"+'\n'.join(out))
json.dump(meta,open('data/meta.json','w'))
print(stage,len(out))

for b in C.bad: print('UNPARSED',b)

if MAXL: print('level abilities',stats['lvl'],'not understood',len(stats['miss']),[k for k in stats['miss'] if D[k]['pool'] in('Shared','SharedCraft','Relic','Nymphedora','Chana','Morrow')])
