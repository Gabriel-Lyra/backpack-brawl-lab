"""Shop pools, recipes, free items and fish pools -> data/econ.txt for the C++ modules."""
import json,re,sys
D=json.load(open('data/items.json')); LV=json.load(open('data/leaves.json')); HS=json.load(open('data/hero_shops.json'))
RN=['Common','Rare','Epic','Legendary','Mythic']
H=['Nymphedora','Chana','Mycella','Pepper','Ronan','Morrow']
FREE={'Nymphedora':['dragonleaf'],'Chana':['starbloom'],'Mycella':['spore','fleshcap','mindcap','rotcap'],'Pepper':[],'Ronan':['cactus'],'Morrow':['length-of-rope','guppy']}
START={'Nymphedora':['medium-bag','ranger-s-satchel','dragonleaf','light-bow'],'Chana':['medium-bag','wizard-s-pouch','searing-wand','starbloom'],'Morrow':['briny-fish-basket','medium-bag','cast-net','coldfin-cod','broken-oar'],'Mycella':['medium-bag','sporeweaver-s-sac'],'Pepper':['medium-bag','cutting-board-bag'],'Ronan':['medium-bag','warrior-backpack']}
import os
out=[]
shared=[k for k,d in D.items() if d['pool']=='Shared' and d['rar'] in RN]
for h in H:
    own=HS[h]['shop']
    if h in('Mycella','Pepper','Ronan'): START[h]=HS[h]['start']
    out+=[f"SHOP {h} "+' '.join(own+shared),f"FREE {h} "+' '.join(FREE[h]),f"START {h} "+' '.join(START[h]),f"UNIQ {h} "+' '.join(k for k,d in D.items() if d['pool']==h and d['rar']=='Unique')]
out.append('RELIC '+' '.join(k for k,d in D.items() if d['pool']=='Relic'))
for w in('Shallow','Deep','Abyssal'): 
    F=[k for k,d in D.items() if w in d['tyraw'].split(' · ')]; out.append(f'FISH {w} '+' '.join(F)); print(w,len(F),F)
AB={m['k']:m['ab'] for m in json.load(open('data/meta.json')) if m['ab']}
AB.update({'cast-iron-anchor':['reef-knot'],'admiralty-anchor':['reef-knot']*2,'everdrift-anchor':['reef-knot']*3})  # what the engine assumes was absorbed
from collections import Counter
def extra(k,parts):
    c=Counter(AB.get(k,[]))
    for p in parts: c-=Counter(AB.get(p,[]))
    return list(c.elements())
def allab(k): return AB.get(k,[])
norm=lambda s:re.sub(r'[^a-z0-9]','',s.lower()); N={norm(d['name']):k for k,d in D.items()}
bad=0
for k,d in D.items():
    if d['recipe']:
        r=[N.get(norm(x)) for x in d['recipe']]
        if None in r: bad+=1; print('unknown part',k,d['recipe']); continue
        out.append(f"CRAFT {k} "+' '.join(r+(extra(k,r) if k.endswith('anchor') or d['pool'] not in H else [])))  # anchors: knots are counted as parts
    out.append(f"LEAF {k} "+' '.join(([] if d['rar']=='Unique' else LV.get(k,[k]))+[l for a in AB.get(k,[]) for l in LV.get(a,[a])]))
# health: patch 8.0.0 gives rounds 8, 11, 14, 17, 21 and 22+; round 9 (280) is confirmed by a real fight; the other rounds between are interpolated. Fights multiply this by 1.5 (HPX in engine.hpp)
R=[(50,12,90,10,0,0,0),(70,9,84,15,1,0,0),(90,9,78,20,2,0,0),(110,9,73,23,3,1,0),(140,10,64,30,4,2,0),(170,10,57,34,5,3,1),(200,11,51,38,6,4,1),(240,11,44,42,7,5,2),(280,12,39,45,8,6,2),(325,12,33,48,9,7,3),(370,13,33,46,10,8,3),(420,13,33,43,11,9,4),(475,14,32,42,12,10,4),(530,14,31,40,13,11,5),(590,15,31,38,14,12,5),(655,15,29,36,16,13,6),(720,15,27,34,18,14,7),(795,15,27,30,20,15,8),(870,16,26,27,22,16,9),(945,16,25,23,24,18,10),(1020,16,25,23,24,18,10),(1100,16,25,23,24,18,10)]
for i,r in enumerate(R): out.append(f"ROUND {i+1} "+' '.join(map(str,r)))
for k,ab in AB.items():
    if D[k]['pool'] in H and not k.endswith('anchor'): out.append(f'ABSORB {k} '+' '.join(ab)) # takes one ingredient a shop
open('data/econ.txt','w').write('\n'.join(out)+'\n'); print({h:START[h] for h in H}, 'bad recipes',bad); print('cum gold',[sum(x[1] for x in R[:i]) for i in range(1,16)])
