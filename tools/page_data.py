"""Collect items, boards, plans and the honesty notes for the page."""
import json,re,base64,os,sys
D=json.load(open('data/items.json')); L=[l for l in open('data/items.txt').read().split('\n')]
have=set(); i=1
for l in L[1:]:
    p=l.split(' ')
    if len(p)>=17 and p[0] in D: have.add(p[0])
H=['Nymphedora','Chana','Mycella','Pepper','Ronan','Morrow','Sage','Harkon','Dorf','Tink','Zahir'];R=['Common','Rare','Epic','Legendary','Mythic','Unique','Relic','Special']
items=[]
for k in sorted(have,key=lambda k:D[k]['name']):
    d=D[k]; e=re.sub(r'\[(?:Type )?([A-Za-z ]+)\]',r'\1',d['eff']); s=', '.join(f'{a} {b}' for a,b in d['stats'].items() if a!='Uses')
    items.append(dict(k=k,n=d['name'],p=H.index(d['pool'])+1 if d['pool'] in H else 0,r=R.index(d['rar']),g=d['gold'] or 0,c=d['cells'],s=d['stars'],e=e,st=s,bag=1 if 'Bag' in d['tyraw'].split(' · ') else 0))
N={re.sub(r'[^a-z0-9]','',k):k for k in have}
def real():
    o=[];cur=None
    nice={'nym_15wins':'Nymphedora, "15 wins"','nym_19':'Nymphedora, Evergreen Arc','nym_attz':'Nymphedora, Infinity Sight (8.0.1)','nym_lowlevel':'Nymphedora, low level','chana_firelord':"Chana, Fire Lord 15+",'chana_s7':'Chana, season 7','chana_basic':'Chana, basic','morrow_wicked':'Morrow, August','pepper_1644':'Pepper, rank 1644','ronan_ohhnose':'Ronan, 7.1.1'}
    for l in open('data/boards.txt'):
        if l[0]=='@': cur=l.split()
        elif l[0]!='#' and l.strip():
            t=str(H.index(cur[2])+1)
            for x in l.split():
                k,p=x.split('@');k=N.get(re.sub(r'[^a-z0-9]','',k)); p=[int(z) for z in p.split(',')]+[0]
                if not k: continue
                if cur[-1]=='transposed': p[0],p[1]=p[1],p[0]
                t+=f' {k}@{p[0]},{p[1]},{p[2]}'
            o.append(dict(g='Real player boards',n=nice[cur[0][1:]],t=t,rd=15))
    return o
boards=[];plans=[]
for h in(6,2,1,3,4,5):
    f=f'data/plans_{h}.txt'
    if not os.path.exists(f): continue
    P=[l.rstrip('\n').split('|') for l in open(f)]
    sh=json.load(open('data/show.json'))[str(h)]; mine=[next(p for p in P if p[0]==x) for x in sh]
    names=json.load(open('data/names.json'))[str(h)]
    LL=[]
    for i,p in enumerate(mine[:3]):
        nm=names[i]; LL.append(dict(name=nm,wins=float(p[1]),r=[float(x) for x in p[3:6]],b=p[6:9]))
        for k,rd in enumerate((4,9,15)): boards.append(dict(g=f'{H[h-1]} plans',n=f'{nm}, round {rd}',t=p[8 if k==2 else 6+k],rd=rd))
    plans.append(dict(h=h,L=LL,note=json.load(open('data/notes.json')).get(str(h),'') if os.path.exists('data/notes.json') else ''))
foes=[]
for rd in(4,9,15):
    f=f'data/field_{rd}.txt'
    if os.path.exists(f):
        seen=set()
        for l in open(f):
            h=int(l.split()[0])
            if h in seen or h in(0,): continue
            seen.add(h); foes.append(dict(g=f'Round {rd} opponents',n=f'{H[h-1]}, round {rd}',t=l.strip(),rd=rd,foe=1))
B=[b for b in boards if b['rd']==15][:1]+real()[5:6]
late=[dict(g='Late game, about 330 gold',n=f'{H[int(l.split()[0])-1]}, late',t=l.strip(),rd=22) for l in open('data/late.txt') if l[0]!='#']
def fights():
    o=[];cur=None
    for l in open('data/fights.txt'):
        if l[0]=='@': cur=l.split()
        elif l[0]!='#' and l.strip():
            t=str(H.index(cur[2])+1)
            for x in l.split():
                if '@' not in x: t+=' '+x; continue
                a,p=x.split('@'); k,*ab=a.split('+'); k,*gr=k.split('*'); t+=' '+'+'.join(['*'.join([N[re.sub(r'[^a-z0-9]','',k)]]+gr)]+ab)+'@'+p+(',0' if p.count(',')==1 else '')
            o.append(dict(g='Real fights from screenshots',n={'crow':'Fight 1: Crow, Morrow (lost)','olden':'Fight 1: OldenGloss96, Pepper (won)','crow2':'Fight 2: Crow, Morrow (lost)','gad':'Fight 2: G.A.D, Nymphedora (won)','crow4':'Fight 3: Crow, Morrow (lost, round 11)','maks':'Fight 3: maks1828, Nymphedora (won, round 11)','crow5':'Fight 4: Crow, Morrow (won with the oarfish)','john':'Fight 4: Big_John, Ronan (lost)','crow6':'Fight 5: Crow, Morrow (lost)','rekatha':'Fight 5: rekatha, Mycella (won)','gaebel':'Fight 6: Gaebel, Dorf (won)','avras':'Fight 6: Avras Chismar, Chana (lost)','crow8':'Fight 7: Crow, Mycella (lost, round 20)','father':'Fight 7: I Am Your Father, Tink (won, round 20)','crow9':'Fight 8: Crow, Mycella (lost, round 21)','papujin':'Fight 8: Papujin, Mycella (won, round 21)','crow10':'Fight 9: Crow, Mycella (lost, round 22)','mozzi':'Fight 9: Mozzi, Zahir (won, round 22)'}[cur[0][1:]],t=t,rd=22))
    return o
RF=fights(); B=RF[3:1:-1]; boards+=RF[:2]+RF[4:]+late
boards+=[dict(g='Your boards',n=l.split('|')[0],t=l.strip().split('|')[1],rd=16) for l in open('data/yours.txt') if l.strip()]
rest=[b for b in boards+real()+foes if b not in B]
def glance(M,pr,kd):
    """What the builds of one hero have in common. Only what stands out from zero by two standard errors across her builds."""
    import statistics as st
    ix=[[j for j,p in enumerate(pr) if p[1]==g] for g in(0,1)]; b=[st.median(pr[j][2] for j in q) for q in ix]; o=[]
    def cen(m): return {j:(m['pr'][j]-st.median(m['pr'][i] for i in ix[g])-pr[j][2]+b[g])/pr[j][3] for g in(0,1) for j in ix[g]}
    def far(v,least): mu=st.mean(v); return abs(mu)>=least and abs(mu)>2*st.stdev(v)/len(v)**.5
    for h in range(1,7):
        X=[m for m in M if m['h']==h]
        if len(X)<4: continue
        k={}; [k.setdefault(int(a),[]).append(v) for m in X for a,v,_ in m['vs']]; V=sorted((st.mean(v),kd[a]) for a,v in k.items() if far(v,.1)); C=[cen(m) for m in X]; Z=sorted((st.mean(c[j] for c in C),j) for j in ix[0]+ix[1] if far([c[j] for c in C],.4))
        o.append(dict(h=h,n=len(X),med=st.median(m['p'] for m in X),best=max(m['p'] for m in X),good=[a for v,a in V[::-1] if v>0][:3],bad=[a for v,a in V if v<0][:3],fear=[pr[j][0] for z,j in Z if z<0 and not pr[j][1]][:2],want=[pr[j][0] for z,j in Z[::-1] if z>0 and pr[j][1]][:2]))
    return o
def pools():
    """Strengths and weak spots: the text the browser build reads, plus the ready-made profiles. Names come from src/profile.hpp."""
    src=open('src/profile.hpp').read(); names=lambda b:re.findall(r'"([^"]*)"',b)
    trn=names(src[src.index('TRN[NTR]={'):].split('};')[0]); kd=names(src[src.index('KINDS={'):].split('};')[0])[1::2]
    pn=dict(re.findall(r'\{"([\w-]+)","([^"]+)",(?:true|false),\d+\}',src)); o={}
    for r in(9,15):
        f=f'data/pool_{r}.txt'
        if not os.path.exists(f): continue
        t=open(f).read(); L=t.split('\n'); n=int(L[0].split()[2]); pr=[]
        for l in L[2:2+n]: k,amt,m,sd=l.split(); pr.append([pn[k],int(k.startswith('g-')),float(m),float(sd)])
        M=json.load(open(f'data/pool_{r}.json')); o[str(r)]=dict(text=t,list=M,probes=pr,kinds=kd,trn=trn,heroes=glance(M,pr,kd))
    return o
trust=json.load(open('data/trust.json')) if os.path.exists('data/trust.json') else []
os.makedirs('page',exist_ok=True)
json.dump(dict(items=items,boards=B+rest,plans=plans,trust=trust,foes=open('data/foes.txt').read(),pools=pools()),open('page/data.json','w'),ensure_ascii=False,separators=(',',':'))
for a,b in(('data/items.txt','page/items1.txt'),('data/items_mid.txt','page/itemsm.txt'),('data/items_max.txt','page/items2.txt')): open(b,'w').write(re.sub(r'\b(\d+)\.0\b',r'\1',open(a).read()))
open('page/engine.js','w').write('self.BB_WASM="'+base64.b64encode(open('data/bb.wasm','rb').read()).decode()+'";\n')
print(len(items),'items',len(B+rest),'boards',[ (f,os.path.getsize('page/'+f)//1024) for f in os.listdir('page')])

import gzip
open('page/icons.js','w').write('self.BB_ICONS="'+base64.b64encode(gzip.compress(open('data/icons.bin','rb').read(),9)).decode()+'";\n')
