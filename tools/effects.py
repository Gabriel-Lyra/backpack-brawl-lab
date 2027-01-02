"""Compile official item text into a compact rule program for the C++ engine."""
import json,re,sys
D=json.load(open('data/items.json'))
RES=['HP','MHP','ARMOR','STAM','MANA','EMP','HASTE','LS','LUCK','REGEN','THORN','DODGE','RESIST','POISON','BLEED','BURN','SLOW','BLIND','CURSE','INSAN','BUFF','DEBUFF','SOUL','STUN','DISABLE']
R={n:i for i,n in enumerate(RES)}
NM={'Health':'HP','Max Health':'MHP','Armor':'ARMOR','Stamina':'STAM','Mana':'MANA','Empower':'EMP','Haste':'HASTE','Lifesteal':'LS','Luck':'LUCK','Regeneration':'REGEN','Thorns':'THORN','Dodge':'DODGE','Resist':'RESIST','Poison':'POISON','Bleed':'BLEED','Burn':'BURN','Slow':'SLOW','Chill':'SLOW','Blind':'BLIND','Curse':'CURSE','Insanity':'INSAN','Buff':'BUFF','Debuff':'DEBUFF','Soul':'SOUL','Stun':'STUN','Disable':'DISABLE'}
T=['M','R','P','Armor','Food','Ingredient','Plant','Potion','Accessory','Charm','Skull','Fungus','Fish','Mineral','Tool','Rat','Dragonleaf','Cactus','Starbloom','Rock','Bag','Golem','Scroll','Cheese','Bolt','Katana']
B={n:1<<i for i,n in enumerate(T)}; B['Part']=-(1<<31); B['Bomb']=B['Cheese']   # the last free bit; Bomb shares a bit with Cheese (rats and Tink never ask about both)
ANY=1<<30; EMPTY=1<<29; DIFF=1<<28; HERO=1<<27; OTHER=1<<26
def typemask(s):
    m=0
    for t in re.findall(r'\[(Melee|Ranged|Pet|Type [A-Za-z]+)\]',s):
        m|=B.get({'Melee':'M','Ranged':'R','Pet':'P'}.get(t,t.replace('Type ','')),0)
    for w in ('Bolt','Katana','Dragonleaf','Cactus','Starbloom','Rock','Golem','Cheese','Part','Bomb'):
        if re.search(r'\b'+w+(r's?\b' if w in('Part','Bomb') else ''),re.sub(r'\[Type[^\]]*\]','',s)): m|=B[w]
    if 'Grapes' in s or 'Bag of Flour' in s: m|=B['Ingredient']
    if 'empty bag slot' in s: m|=EMPTY
    if 'different' in s: m|=DIFF
    if 'from your hero' in s: return HERO
    if 'another hero' in s: return OTHER
    return m or ANY
Q=r'(\d+(?:\.\d+)?)(?:-(\d+(?:\.\d+)?))?'
bad=[]
def scale(per):
    """('star',mask,div,_) or ('res',res,div,who)"""
    if not per: return (0,0,1,0)
    m=re.match(r'per (?:('+Q+r') )?(.*)',per); n=float(m.group(1).split('-')[0]) if m.group(1) else 1; rest=m.group(4)
    if '[Star]' in rest or 'inside' in rest: return (1,typemask(rest),n,0)
    if rest.startswith('absorbed'): return (0,0,1,0)
    k=re.search(r'\[([A-Za-z ]+)\]',rest)
    if k and k.group(1) in NM:
        r=NM[k.group(1)]; who=1 if 'opponent' in rest else 0
        if 'inflicted' in rest: return (3,R[r],n,1)
        if 'gained' in rest: return (4,R[r],n,0)
        return (2,R[r],n,who)
    if 'Dragonleaf' in rest or 'Cactus' in rest: return (1,typemask(rest),n,0)
    return (1,typemask(rest),n,0)
def act(op,res=0,lo=0,hi=None,sc=(0,0,1,0),a=0,b=0):
    return [op,res,float(lo),float(lo if hi is None else hi),*map(float,sc),float(a),float(b)]
STAT={'Damage':0,'Crit Chance':1,'Crit Damage':2,'Accuracy':3}
def clause(c,item):
    """one clause -> list of actions or None"""
    c=c.strip().rstrip(':').rstrip('.').strip(); 
    if not c: return []
    per=''; m=re.search(r'\bper (?!second|battle)(.*)$',c); base=c
    persec=0; ms=re.search(r'per second for (\d+(?:\.\d+)?) ?s',c)
    if ms: persec=float(ms.group(1)); c=(c[:ms.start()]+c[ms.end():]).strip()
    m=re.search(r'\bper (.*)$',c)
    if m: per=m.group(0); c=c[:m.start()].strip()
    sc=scale(per); dur=0
    md=re.search(r' for (\d+(?:\.\d+)?) ?s(?:econds?)?$',c)
    if md: dur=float(md.group(1)); c=c[:md.start()].strip()
    out=[]; low=c.lower()
    def qty(s): return [(a,b or None,NM[r]) for a,b,r in re.findall(Q+r'(?: of each other| max)? ?\[([A-Za-z ]+)\]',s) if r in NM]
    if re.search(r'hunter.s mark',low): return [act(2,R['LUCK'],5,5,(0,0,1,0),3)]
    if low.startswith('have a drink'): return []
    # item-stat mods
    tgt=0; mask=0
    if '[Star]' in c and re.search(r'(gains?|goes|are|is) ',c) or low.startswith('this and') or low.startswith('every [star]') or low.startswith('all [star]'):
        pre=re.split(r'\b(?:gains?|goes|are)\b',c)[0]
        mask=typemask(pre) if '[Star]' in pre else 0
        tgt=(1 if mask else 0)+(2 if (low.startswith('this and') ) else 0)
        if not mask: tgt=0
    mods=[]
    for s,p,st in re.findall(r'([+-]?)'+r'(\d+(?:\.\d+)?)%? \[(Damage|Crit Chance|Crit Damage|Accuracy)\]',c):
        if s and st!='x': mods.append((STAT[st],float(p)*(-1 if s=='-' else 1)))
    mm=re.search(r'\+(\d+(?:\.\d+)?)% (?:faster|attack speed)',c) or re.search(r'(\d+(?:\.\d+)?)% faster',c)
    if mm: mods.append((4,float(mm.group(1))))
    mm=re.search(r'\+(\d+) max \[Damage\]',c)
    if mm: mods.append((0,float(mm.group(1))/2))
    if mods and not low.startswith(('weaken','remove -')):
        for st,v in mods: out.append(act(9,st,v,v,sc,(tgt if tgt else 0)+dur*10,mask))
        rest=re.sub(r'[+-]?\d+(?:\.\d+)?%? \[(Damage|Crit Chance|Crit Damage|Accuracy)\]','',c)
        q=qty(rest)
        for a,b,r in q: out.append(act(2,R[r],a,b,sc,dur))
        return out
    if low.startswith('lose 1% [accuracy]'): return [act(9,3,-1,-1,sc,0,0)]
    if re.match(r'reduce \[damage\] taken by (\d+)%',low): return [act(16,0,float(re.search(r'(\d+)%',c)[1]),None,sc,dur)]
    if re.match(r'reduce \[crit damage\] taken',low): return [act(17,0,float(re.search(r'(\d+)%',c)[1]))]
    if re.match(r'reduce \[(stun|disable)\]',low): return []
    m=re.match(r'reduce \[cooldown\] by ([\d.]+)',low)
    if m: return [act(20,0,m[1],None,sc)]
    m=re.match(r'(?:gain|become) (?:invulnerable)',low)
    if m: return [act(15,0,dur or 1)]
    m=re.match(r'block (?:another )?'+Q+r' \[Damage\]',c,re.I)
    if m: out.append(act(11,0,m[1],None,sc)); return out
    m=re.match(r'increase \[stamina recovery\] by ([\d.]+)',low)
    if m: return [act(22,0,m[1],None,sc,dur)]
    m=re.match(r'(?:deal|suffer) '+Q+r' \[Damage\]',c,re.I)
    if m: 
        r=[act(8,0,m[1],m[2],sc)]; rest=c[m.end():]
        if ' and ' in rest: r+=clause(rest.split(' and ',1)[1],item) or []
        return r
    m=re.match(r'activate (?:\[Star\] )?\[(Poison|Burn|Bleed|Regeneration)\](?: twice)?',c,re.I)
    if m: return [act(10,R[NM[m[1]]],2 if 'twice' in c else 1)]
    m=re.match(r'trigger \[Regeneration\]',c,re.I)
    if m: return [act(10,R['REGEN'],1)]
    m=re.match(r'skip ([\d.]+)s? ?(?:seconds?)? ?(?:of )?\[Cooldown\](.*)',c,re.I)
    if m: return [act(12,0,m[1],None,(0,0,1,0),1 if 'Star' in m[2] else 0,typemask(m[2]) if 'Star' in m[2] else 0)]
    if re.search(r'trigger (?:an extra|a free) attack for a random \[star\]',low): return [act(14,0,1,None,(0,0,1,0),0,typemask(c))]
    if re.search(r'trigger (?:an extra|a free) attack|triggers a free attack',low):
        return [act(14,0,1,None,(0,0,1,0),0,typemask(c))] if '[star]' in low else [act(13)]
    m=re.match(r'make (\d) random (.*) attack',c,re.I)
    if m: return [act(14,0,m[1],None,(0,0,1,0),0,typemask(m[2]))]
    m=re.match(r'(?:inflict )?\[Disable\]\s*(?:on )?(.*)',c,re.I)
    if m: 
        if '[Star]' in m[1]: return []
        return [act(25,0,dur or 1,None,sc,0,typemask(m[1]) if '[' in m[1] else ANY)]
    m=re.match(r'(?:inflict|gain) ?(?:\[)Stun\]',c,re.I)
    if m: return [act(3,R['STUN'],dur or 1,None,sc)]
    # generic verb + quantities
    m=re.match(r'(gain|inflict|heal for|heal|steal|remove|cleanse|transfer|drain|trap|lose|cleanse all)\b',low)
    if m:
        v=m[1]; q=qty(c)
        if low.startswith('cleanse all'): return [act(6,R['DEBUFF'],200)]
        if v=='remove' and re.search(r'(\d+)% \[Max Health\]',c): return [act(4,R['MHP'],re.search(r'(\d+)%',c)[1],None,(2,R['MHP'],100,1))]
        if re.search(r'gain \[armor\] equal to your current \[health\]',low): return [act(2,R['ARMOR'],1,None,(2,R['HP'],1,0))]
        op={'gain':2,'heal for':2,'heal':2,'trap':2,'inflict':3,'steal':5,'remove':4,'cleanse':6,'transfer':7,'drain':4,'lose':4}[v]
        if not q: return None
        for a,b,r in q:
            o=op
            if v=='inflict' and 'yourself' in c: o=26
            if r in('DISABLE',): continue
            d=dur
            out.append(act(o,R[r],a,b,sc,d))
        if persec: return [act(24,0,persec,None,(0,0,1,0),len(out))]+out
        return out
    q=qty(c)
    return None
VERB=r'(?:gain|inflict|heal|steal|remove|cleanse|transfer|drain|deal|block|activate|trigger|skip|lose|reduce)'
def line(l,item):
    if 'that [Star]' in l:   # only the item that triggered this
        a=line(l.replace('that [Star]','[Star]'),item)
        for x in a or []:
            if x[0]==9 and int(x[8])%10==1: x[8]+=3
        return a
    l=re.sub(r'\s+',' ',l).strip().lstrip('* ').strip()
    l=l.replace(' of [Cooldown]',' [Cooldown]').replace('chance for that [Star]','chance [Star]').replace('chance for [Star]','chance [Star]').replace('chance for this','chance this').replace('chance for all','chance all').replace('hits steal','steal')
    m=re.match(r'(?i)(shorten|extend) \[(Dawn|Day)\](?: (and \[Day\]))? by ([\d.]+) seconds?(?: (per .*))?$',l)   # the clock of the day
    if m: return [act(66,0,m[4],None,scale(m[5]),2 if m[1].lower()=='extend' else 1 if m[3] else 3)]
    IGN=r'(?i)^(this counts as|\+\d+% faster for every|this is not affected|no longer|can only be thrown|.*can now be thrown|on shop entered|while equipped|weaken|remove -|items? in this bag|next activation|this is \d|when absorbed|no \[type|no fleshcap|this benefits|both players|suffer|shorten|call of|inflict call|opponent \[fatigue\]|\[star\] items are not|this becomes|\[bleed\] on your opponent|\[burn\] on you triggers|reduces? \[disable\]|increase \[?damage\]? blocking|increase block|on 3 shops|turn into|increase your max|heal another|weaken)'
    if re.match(IGN,l): return []
    pre=[]; 
    if re.match(r'\d+% chance to:?$|\d+% chance:?$|\d+%:?$',l): return [act(0,0,re.match(r'\d+',l)[0],None,(0,0,1,0),-1)]
    if re.search(r'gains? \+1 more use',l): return [act(27,0,1,None,(0,0,1,0),1,typemask(l))]
    m=re.match(r'(?i)increase block by '+Q+r' \[Damage\](?: (per .*))?',l)
    if m: return [act(9,6,m[1],None,scale(m[3]),0,0)]
    if re.match(r'(?i)(?:\d+% chance to )?activate absorbed items',l): 
        p=re.match(r'(\d+)%',l); a=[act(30)]
        return ([act(0,0,p[1],None,(0,0,1,0),1)] if p else [])+a
    if re.match(r'(?i)activate all absorbed',l): return [act(30,0,1,None,(0,0,1,0),1)]
    m=re.match(r'SPECIAL (\d+) (\w+) ([\d.]+)(?: (\d+))?(?: (\d+))?',l)
    if m: return [act(int(m[1]),R.get(m[2],0),m[3],None,(0,0,1,0),float(m[4] or 0),int(m[5] or 0))]
    m=re.match(r'(\d+(?:\.\d+)?)% (?:chance)?\s*(?:to )?:?\s*(.*)$',l)
    if m and not re.match(r'\d+(\.\d+)?% \[',l) and not re.match(r'\d+(\.\d+)?% faster',l):
        body=m[2].strip()
        if body=='' : return [act(0,0,m[1],None,(0,0,1,0),-1)]
        a=line(body,item)
        if a is None: return None
        return [act(0,0,m[1],None,(0,0,1,0),len(a))]+a if a else []
    m=re.match(r'(?i)use '+Q+r' \[([A-Za-z ]+)\]( from opponent)?(?: \(once\))?(?: (?:to|and))?:?\s*(.*)$',l)
    if m:
        res,who=R[NM[m[3]]],1 if m[4] else 0; body=m[5].strip()
        g=lambda k:[act(1,res,m[1],None,(0,0,1,0),k,who+(2 if '(once)' in l else 0))]
        if body=='': return g(-1)
        a=line(body,item)
        if a is None: return None
        return g(len(a))+a
    if ' or ' in l and not re.search(r'(?i)health below',l) and not re.search(r'\d or \d|rock|bag of flour',l,re.I):
        parts=l.split(' or ')
        per=re.search(r'\bper .*$',parts[-1])
        ps=[]
        vb=re.match(r'(?i)'+VERB,parts[0]) or re.match(r'(?i)\[Star\].*?gains?',parts[0])
        for i,p in enumerate(parts):
            p=p.strip().strip(',')
            if i and vb and not re.match(r'(?i)'+VERB,p): p=vb[0]+' '+p
            if per and i<len(parts)-1 and ' per ' not in p: p+=' '+per[0]
            a=line(p,item)
            if a is None: return None
            ps.append(a)
        if len(ps)==2: return [act(19,0,50,None,(0,0,1,0),len(ps[0]),len(ps[1]))]+ps[0]+ps[1]
        return None
    # split on ' and ' / ', ' followed by verb
    parts=re.split(r'(?:, | and |, and )(?=(?:'+VERB+r')\b)',l,flags=re.I)
    if len(parts)>1:
        per=re.search(r'\bper (?!second).*$',parts[-1]); out=[]
        for i,p in enumerate(parts):
            if re.match(r'(?i)reduce \[cool',p): pass
            ps=re.search(r'per second for [\d.]+ ?s\w*$',l)
            if per and i<len(parts)-1 and ' per ' not in p and not ps and item in PERSHARE: p+=' '+per[0]
            if ps and 'per second' not in p: p+=' '+ps[0]
            a=clause(p,item)
            if a is None: return None
            out+=a
        return out
    return clause(l,item)
PERSHARE=set()
PH={'Dawn':1,'Day':2,'Dusk':4,'Night':8}
TR=dict(PHASE=0,EVERY=1,HIT=2,CRIT=3,ATTACK=4,WHENHIT=5,WHENCRIT=6,STARHIT=7,STARCRIT=8,STARACT=9,STARCONS=10,CONSUME=11,HPBELOW=12,COUNTER=13,AFTER=14,AFTERHITS=15,ONSTUN=16,OPPHEAL=17,REGENACT=18,BURNACT=19,FATACT=20,SELFHEAL=21,PASSIVE=22,IGNORE=99,BAGHIT=23,BAGACT=24,THROW=25,THISHITEXTRA=26,WHILE=27)
def header(l,d):
    q=l.strip().rstrip(':').strip()
    if q.startswith('HPB'): return (12,float(q.split()[1]))
    if q.startswith('KATANA'): return (28,8)
    if q.startswith('ANYCRIT'): return (11,5)
    if q.startswith('ONBURN'): return (11,6)

    """returns (code,p1..p4) or None"""
    s=re.sub(r'\s+',' ',l).strip().rstrip(':').strip(); lo=s.lower()
    if re.match(r'(?i)(on shop entered|while equipped|when chosen|on 3 shops|call of the void|weaken|hunter.s mark|on shop reroll)',s): return (99,)
    if lo.startswith('when time of day changes'): return (0,14)
    if lo.startswith('start of'): return (0,sum(v for k,v in PH.items() if f'[{k}]' in s))
    m=re.match(r'(?i)every ([\d.]+) seconds?$',s)
    if m: return (1,float(m[1]))
    if lo in('on hit',): return (2,)
    if lo=='on critical hit': return (3,)
    if lo in('on attack','after attack'): return (4,)
    if lo.startswith('when critically hit') and 'health below' in lo: return (11,7,50.)   # prickly potion: one use, either cause
    if lo.startswith('when critically hit') : return (6,typemask(s))
    if lo.startswith('when hit'): return (5,typemask(s))
    if re.match(r'(?i)on (this or )?\[star\].* critical hit',s): return (8,typemask(s),1 if 'this or' in lo else 0)
    if re.match(r'(?i)on (this or )?\[star\].* hit$',s): return (7,typemask(s),1 if 'this or' in lo else 0)
    if re.match(r'(?i)(on|when) \[star\].*(activation|activates|activating)$',s): return (9,typemask(s))
    if 'inside' in lo and 'hit' in lo: return (23,typemask(s))
    if 'inside' in lo and 'activat' in lo: return (24,typemask(s) if '[' in s else ANY)
    if 'critically hits' in lo: return (11,3)     # snake oil: star crit consumes
    if 'consumed' in lo and '[star]' in lo: return (10,typemask(s))
    if lo=='when consumed': return (11,-1)
    m=re.match(r'(?i)health below (\d+)%$',s)
    if m: return (11,1,float(m[1])) if 'Potion' in d['tyraw'] else (12,float(m[1]))
    m=re.match(r'(?i)health below (\d+)% or (\d+) \[(\w+)\] on (you|opponent)',s)
    if m: return (11,4,float(m[1]),float(m[2]),R[NM[m[3]]]+(100 if m[4]=='opponent' else 0))
    if lo.startswith('health below 50% or insufficient'): return (11,1,50.)
    if lo.startswith('stamina below'): return (11,2,35.)
    if lo=='when opponent heals': return (17,)
    if lo=='on [stun]' : return (16,)
    m=re.match(r'(?i)after (\d+) hits',s)
    if m: return (15,float(m[1]))
    m=re.match(r'(?i)after (\d+)s?(?: seconds)?$',s)
    if m: return (14,float(m[1]))
    if lo.startswith('on every [regeneration]'): return (18,)
    if lo.startswith('on every [fatigue]'): return (20,)
    if lo.startswith('on every [burn]'): return (19,)
    if lo=='when you heal': return (21,)
    m=re.match(r'(?i)(?:every|per) (\d+) \[([A-Za-z ]+)\] (.*)$',s)
    if m and m[2] in NM and re.search(r'gained|inflicted|lost|used|removed|trapped',m[3]):
        t=m[3]; src=0
        if '[Star]' in t and 'this and' in t: src=3
        elif '[Star]' in t: src=2
        elif 'by this' in t or t.strip()=='inflicted' and False: src=1
        kind=0 if 'gained' in t or 'trapped' in t else 1 if 'inflicted' in t else 2 if ('lost' in t or 'used' in t) else 3
        if 'by opponent' in t: kind=4
        return (13,R[NM[m[2]]],float(m[1]),kind,src)
    if lo.startswith('per ') : return (22,s)
    if lo.startswith('while '): 
        m=re.search(r'(\d+)\+ \[(\w+)\]',s); return (27,R[NM[m[2]]],float(m[1]),1 if 'opponent' in lo else 0)
    if lo.startswith('if you have gained'): return (27,R['MANA']+100,70.,0)
    m=re.match(r'(?i)discharge \((\d+)',s)
    if m: return (15,float(m[1]))
    return None
MRP='[Star] [Melee][Ranged][Pet]'
HK={'sledgehammer':'On hit:\nSPECIAL 53 ARMOR 1\nGain +1 [Damage]',
'bonesaw':'On hit:\nSPECIAL 54 ARMOR 1\nHeal for 4 [Health]',
'warhammer':'On hit:\nSPECIAL 53 ARMOR 1\nGain +5% [Crit Chance]',
'forest-spirit':'Every 3.2 seconds:\nGain +1 [Damage]\n[Star] [Melee][Ranged][Pet] gains +1 [Damage]\nInflict 2 [Slow]',
'ancestral-spirit':'Every 3.1 seconds:\nGain +2 [Damage]\n[Star] [Melee][Ranged][Pet] gains +2 [Damage]\nGain 2 [Regeneration]\nInflict 2 [Slow]',
'snow-pear':'Every 4.2 seconds:\n60% chance to:\nGain 1.5 [Stamina]\nInflict 2 [Slow]',
'shaman-s-talisman':'Start of [Dawn]:\nSPECIAL 55 HP 20',
'pet-rock':'On hit:\nGain 1 [Luck] per [Star] [Melee][Type Mineral]\nInflict [Disable] for 1.5 seconds',
'war-drum':'On [Star] [Melee][Ranged] hit:\n50% chance to:\n[Star] [Melee][Ranged] gains +1 [Damage]',
'stoneheart-brew':'Health below 20%:\nGain 4 [Armor] per [Empower]\nGain 14 [Armor] per [Star] [Type Mineral]\nGain 1 [Empower] per [Star] [Type Mineral]',
'stonehide-mask':'Start of [Dawn]:\nGain 55 [Armor]\nReduce [Crit Damage] taken by 35%\nStart of [Day]:\nTransfer 200 [Burn]\nTransfer 200 [Bleed]\nTransfer 200 [Poison]',
'corrupted-shroom':'Every 3.9 seconds:\nGain 1 [Regeneration]\nActivate [Regeneration]\nOn every [Regeneration] activation:\nInflict 1 [Poison] per [Star] [Type Accessory][Pet]\nInflict 1 [Slow] per [Star] [Type Accessory][Pet]',
'bloodrage-axe':'On hit:\nInflict 1 [Bleed]\nInflict 1 [Insanity]\nOn critical hit:\nHeal for 35 [Health]\nPer [Bleed] on opponent:\nThis gains +1% [Crit Chance]\nPer [Insanity] on opponent:\nThis gains +5% faster attacks',
'lost-runeword':'Start of [Dawn]:\nGain 3 [Regeneration] per [Star] [Melee][Ranged][Pet]\nEvery 4.2 seconds:\nCleanse 1 [Debuff] per [Star] [Melee][Ranged][Pet]\nUse 2 [Regeneration] to gain 4 [Empower]',
'ancient-grog':'Every 4.4 seconds:\nGain 1 [Empower] per [Star] [Type Potion]\nOn [Star] [Type Potion] consumed:\nGain 6 [Regeneration]\nActivate [Regeneration]',
'berserker-potion':'Health below 50%:\nGain 3 [Empower] for 5 seconds\nIncrease [Stamina Recovery] by 1 for 3 seconds',
'bonecrusher':'On hit:\nSPECIAL 53 ARMOR 1\nGain +1 [Damage]\nGain +7% [Crit Chance]',
'wolfstrike':'On hit:\nSPECIAL 54 ARMOR 1\nGain 2 [Lifesteal]\nInflict 1 [Bleed]',
'giant-s-belt':'Start of [Dawn]:\nGain 2 [Luck]\nGain 2 [Regeneration]\n[Star] [Type Potion] gains +1 more use\nOn [Star] [Type Potion] consumed:\nGain 1 [Empower]',
'deathbringer':'On hit:\n33% chance to inflict [Stun] for 1.3 seconds\nOn hit:\nSPECIAL 53 ARMOR 1\nGain +2 [Damage]\nGain +10% [Crit Chance]',
'doombringer':'On hit:\n50% chance to trigger a free attack\nOn hit:\nSPECIAL 54 ARMOR 1\nGain 2 [Lifesteal]\nInflict 3 [Bleed]',
'bear-visage':'Start of [Dawn]:\nGain 60 [Armor]\nReduce [Crit Damage] taken by 30%\nEvery 4.8 seconds:\nGain 4 [Regeneration]\nGain 2 [Empower]\n25% chance to trigger a free attack for a random [Star] [Melee][Ranged]\nHealth below 50%:\nReduce [Damage] taken by 25% for 5 seconds',
'ragnarok':'On hit:\nSPECIAL 57 HP 1\nGain 4 [Regeneration]\nGain 2 [Empower]\n33% chance to inflict [Stun] for 1.3 seconds\nOn hit:\nSPECIAL 53 ARMOR 1\nGain +4 [Damage]\nGain +12% [Crit Chance]\nHealth below 50%:\nInflict [Stun] for 1.5 seconds\nCleanse 28 [Debuff]',
'cataclysm':'On hit:\nSPECIAL 57 HP 1\nOn hit:\n33% chance to:\nInflict [Stun] for 1.3 seconds\nTrigger a free attack\nOn hit:\nSPECIAL 53 ARMOR 1\nGain +3 [Damage]\nGain +10% [Crit Chance]\nOn hit:\nSPECIAL 54 ARMOR 1\nGain 3 [Lifesteal]\nInflict 4 [Bleed]',
'world-s-end':'On hit:\nSPECIAL 57 HP 1\nGain 3 [Regeneration]\nGain 2 [Empower]\n50% chance to trigger a free attack\nOn hit:\nSPECIAL 54 ARMOR 1\nInflict 6 [Bleed]\nHealth below 50%:\nGain 12 [Lifesteal]\nCleanse 24 [Debuff]',
'stone-golem':'On hit:\nRemove 30 [Armor]\nStart of [Dawn]:\nSPECIAL 56 HP 1',
'lava-golem':'On hit:\nInflict 6 [Burn]\nStart of [Dawn]:\nSPECIAL 56 HP 1'}
MK={'whispering-conch':'Every 3.5 seconds:\nGain 12 [Armor]\nInflict 1 [Insanity] on yourself\nInflict 5 [Insanity] for 3 seconds\nPer [Insanity] on opponent:\nThis gains +5% faster attacks\nPer [Insanity] on you:\nThis gains +5% faster attacks',
'writhing-tentacle':'On hit:\nSteal 3 [Max Health]\nInflict 1 [Slow]\nInflict 1 [Insanity]\nPer [Insanity] on opponent:\nThis gains +1% faster attacks\nPer [Insanity] on you:\nThis gains +1% faster attacks',
'the-voidcaller':'On hit:\nSteal 18 [Max Health]\nInflict 3 [Slow]\nInflict 3 [Insanity]\nOn critical hit:\nInflict 15 [Insanity] for 3 seconds\nPer [Insanity] on opponent:\nThis gains +3% faster attacks\nPer [Insanity] on you:\nThis gains +3% faster attacks\nPer [Insanity] on opponent:\nThis gains +1% [Crit Chance]',
'faulty-compass':'Start of [Dawn][Day][Dusk][Night]:\nGain 3 [Haste] per [Star] [Type Potion]\nGain 3 [Lifesteal] per [Star] [Type Charm]\nGain 3 [Regeneration] per [Star] [Type Food]\nGain 3 [Mana] per [Star] [Type Fish]',
'blasted-gull':'Start of [Dawn]:\nSPECIAL 58 HP 10',
'feathered-first-mate':'Start of [Dawn][Day][Dusk][Night]:\nSPECIAL 58 HP 10\nOn hit:\nInflict 1 [Insanity]',
'chum-bucket':'Start of [Dawn]:\n[Star] [Pet] gains +25% faster attacks\nOn [Star] [Pet] hit:\n50% chance to inflict 2 [Bleed]\nPer 2 [Bleed] on opponent:\n[Star] [Pet] gains +1% [Crit Chance]',
'flamescale-seadrake':'On hit:\nInflict 1 [Slow]\nInflict 2 [Poison]\nInflict 3 [Burn]\nPer [Slow] on opponent:\nThis gains +1% faster attacks\nPer [Poison] on opponent:\nThis gains +2% [Crit Damage]\nPer [Burn] on opponent:\nThis gains +3% [Crit Chance]',
'impossible-bottle':'HPB 75:\nGain 3 [Haste]\nInflict 4 [Slow]\nHPB 60:\nGain 9 [Haste]\nInflict 12 [Slow]\nHPB 40:\nGain 15 [Haste]\nInflict 20 [Slow]',
'leaky-prototype':'Start of [Dawn]:\nGain 40 [Armor]\nReduce [Damage] taken by 10% per [Star] [Type Fish]\nEvery 3.5 seconds:\nInflict 1 [Insanity] on yourself\nGain 4 [Armor] per [Star] [Type Fish]',
'tiny-kraken-tooth':'On hit:\nInflict [Stun] for 1 second\nInflict 5 [Slow]\nInflict 5 [Bleed]\nPer [Bleed] on opponent:\nThis gains +1% [Crit Chance]\nPer [Slow] on opponent:\nThis gains +2% [Crit Damage]',
'worn-out-lifebuoy':'Every 3.7 seconds:\nSPECIAL 47 HP 10',
'makeshift-oar':'On hit:\nGain 1 [Haste] or inflict 2 [Slow]',
'shoddy-handline':'On hit:\nInflict 2 [Bleed]',
'sturdy-fly-gaff':'On hit:\nGain 1 [Haste] per [Star] [Type Fish]\nInflict 2 [Bleed]',
'cast-iron-anchor':'Start of [Dawn]:\nThis gains +10% faster attacks\nOn hit:\nInflict 2 [Slow]',
'admiralty-anchor':'Start of [Dawn]:\nThis gains +20% faster attacks\nOn hit:\nInflict 2 [Slow]\nInflict 2 [Bleed]',
'everdrift-anchor':'Start of [Dawn]:\nThis gains +60% faster attacks\nOn hit:\nInflict 2 [Slow]\nInflict 2 [Bleed]\nInflict 5 [Insanity] for 3 seconds',
'abyssal-embrace':'Start of [Dawn]:\nGain 40 [Max Health] per [Star] item\nReduce [Damage] taken by 12%\nEvery 4.6 seconds:\nGain 6 [Max Health] per [Star] item\nGain 3 [Resist] per [Star] item\nInflict 1 [Insanity]\nInflict 1 [Insanity] on yourself\nInflict 2 [Slow]',
'squirming-bicorne':'Start of [Dawn]:\nGain 115 [Max Health]\nEvery 3.7 seconds:\nGain 0.5 [Stamina]\nGain 2 [Haste]\nGain 2 [Luck]\nGain 10 [Max Health]\nInflict 1 [Insanity]\nUse 2 [Mana] to inflict 5 [Insanity] for 3 seconds',
'captain-s-cap':'Start of [Dawn]:\nGain 65 [Max Health]\nEvery 4 seconds:\nGain 0.5 [Stamina]\nGain 1 [Haste]\nGain 1 [Luck]\nGain 6 [Max Health]\nUse 1 [Mana] to inflict 1 [Insanity]',
'slithering-lobster':'On hit:\nGain 6 [Max Health]\nGain 6 [Armor]\nUse 2 [Mana] to inflict 2 [Slow] and inflict 2 [Insanity]',
'rune-of-r-lyeh':'When time of day changes:\n[Star] [Melee][Ranged][Pet] gains +2 [Damage]\n[Star] [Melee][Ranged][Pet] gains +5% [Crit Chance]\n[Star] [Melee][Ranged][Pet] gains +17% [Crit Damage]\nInflict 5 [Insanity] for 3 seconds\nInflict 5 [Insanity] on yourself for 3 seconds',
'electric-seasnake':'When hit ([Melee][Ranged][Pet]):\n20% chance to trigger an extra attack',
'sawfin-shark':'On hit:\nInflict 2 [Bleed]\nPer [Bleed] on opponent:\nThis gains +2% faster attacks',
'vampire-worm':'On hit:\nGain 1 [Lifesteal]\nInflict 1 [Bleed]\nOn critical hit:\nSteal 1 [Health] per [Bleed] on opponent',
'glasshead':'Every 3.3 seconds:\nCleanse 3 [Blind]\nGain 3 [Luck]',
'deepsea-candiru':'On hit:\nInflict 1 [Bleed] per [Star] [Pet]\nPer [Bleed] on opponent:\nThis gains +3% [Crit Damage]',
'octorius':'On hit:\nInflict 1 [Slow] per [Star] [Type Fish]\nOn critical hit:\nInflict [Disable] for 4 seconds',
'night-angler':'On hit:\nInflict 3 [Blind]\nPer [Blind] on opponent:\nThis gains +1 [Damage]\nThis gains +2% [Crit Chance]\nThis gains +5% [Crit Damage]',
'doomsday-oarfish':'On hit:\nSteal 20 [Max Health]\nSPECIAL 59 HP 10\nInflict 10 [Curse]\nSPECIAL 59 HP 20\nSteal 10 [Buff]',
'leviathan':'On hit:\nInflict 2 [Blind]\nInflict 5 [Bleed]\nPer [Blind] on opponent:\nThis gains +3% [Crit Chance]\nPer [Bleed] on opponent:\nThis gains +5% [Crit Damage]',
'deathtouch-jelly':'On hit:\nInflict 1 [Blind] per [Star] [Pet]\nInflict 1 [Curse] per [Star] [Pet]\nInflict 1 [Poison] per [Star] [Pet]',
'dragon-s-tail-jelly':'On hit:\nInflict 2 [Burn]\nInflict 1 [Poison]\nGain +3% [Crit Chance]\nOn critical hit:\nInflict 1 [Burn]\nInflict 2 [Poison]\nWhen hit ([Melee][Ranged][Pet]):\n33% chance to trigger an extra attack',
'struggling-marlin':'Every 4.8 seconds:\nGain 2 [Empower]\nGain 2 [Haste]\n[Star] [Pet] gains +2 [Damage]',
'tidepiercer':'Start of [Dawn]:\nGain +3 [Damage] per [Star] [Melee][Ranged][Pet]\nGain +10% [Crit Chance] per [Star] [Type Fish]\nOn hit:\nInflict 1 [Bleed] per [Star] [Type Fish]\nOn critical hit:\nActivate [Bleed]',
'merman-s-delight':'Every 5.2 seconds:\nSkip 1.5 seconds [Cooldown] on [Star] [Type Fish]',
'fishing-rod':'On hit:\nHeal for 3 [Health] per [Star] [Type Fish]\nGain 4 [Mana]',
'arcane-astrolabe':'Every 5 seconds:\nGain 1 [Resist] per [Star] [Type Armor][Type Accessory][Type Charm][Type Skull]\nGain 1 [Buff]'}
TK={   # Tink
'core-reactor':'Every 3.8 seconds:\nGain 3 [Regeneration], 2 [Empower] and 2 [Stamina]\nOn [Star] [Type Tool] activation:\nSPECIAL 61 HP 5\nThis goes +20% faster',
'edge-calibrator':'Start of [Dawn]:\n[Star] [Melee][Type Tool] gains +20% [Crit Chance]\nOn [Star] [Type Tool] hit:\n40% chance to:\nThis gains +2 [Damage]\n[Star] [Melee][Type Tool] gains +2 [Damage]',
'big-clockwork-bomb':'Start of [Dawn]:\nReduce [Cooldown] by 0.5 per [Star] Bomb\nEvery 12 seconds:\nInflict 10 [Burn]\nUse 2 [Mana] to inflict 8 [Burn]\nUse 3 [Mana] to inflict 6 [Burn]\nUse 4 [Mana] to inflict [Stun] for 1 second',
'portable-siege-engine':'Every 4 seconds:\n[Star] [Type Mineral] gains +4 [Damage]\nTrigger an extra attack for a random [Star] [Type Mineral]\nInflict 2 [Bleed] per [Star] Part',
'potion-mixer':'On [Star] [Type Potion] consumed:\nGain 2 [Buff]\n25% chance to:\nSPECIAL 63 HP 2',
'elixir-express-3000':'Start of [Dawn]:\nThis gains +25% faster activations per [Star] [Type Potion]\nEvery 6 seconds:\nSPECIAL 63 HP 1\nGain 1 [Regeneration] and 1 [Luck]',
'rustjaw-shredder':'Start of [Dawn]:\nGain 150 [Armor]\nThis gains +90% faster attacks\nOn hit:\nInflict 3 [Bleed]',   # ASSUMED 6 Parts absorbed
'cleansomatic':'Every 4 seconds:\nCleanse 4 [Debuff]\nGain 1-3 [Mana]\nSPECIAL 62 HP 40\nUse 2 [Mana] to cleanse 4 [Debuff]',
'mana-recycler':'On hit:\nCleanse 4 [Debuff]\nGain 6 [Mana]\nEvery 8 [Mana] used or lost:\nCleanse 6 [Debuff]\nGain 1 [Empower], 2 [Regeneration], 2 [Luck]',
'deathdart-dispenser':'Start of [Dawn]:\nGain 40 [Armor]\nOn hit:\nInflict 1 [Burn], 1 [Slow], 1 [Poison]\nWhen hit ([Melee][Ranged][Pet]):\n35% chance to:\nUse 1 [Mana] to:\nInflict 1 [Burn], 1 [Slow], 1 [Poison] per [Star] Part'}
DN='SPECIAL 65 HP 12 1\n'; DY='SPECIAL 65 HP 2 1\n'   # the next effect only at Dusk and Night / only by Day
ZH={   # Zahir
'sand-sprite':'On hit:\nInflict 1 [Blind]\nActivate absorbed items\nPer [Blind] on opponent:\nThis gains +1% faster attacks',
'glass-sprite':'On hit:\nInflict 1 [Blind]\n'+DY+'Inflict 3 [Burn]\nActivate absorbed items\nPer [Blind] on opponent:\nThis gains +1% faster attacks',
'engraved-was':'On hit:\nActivate absorbed items','runed-scimitar':'On hit:\nGain 2 [Haste]\nActivate absorbed items',
'sand-golem':'Start of [Dawn]:\n[Star] [Type Mineral] gains +50% faster activations\nOn hit:\nInflict 3 [Blind]\nInflict 2 [Insanity]\nActivate absorbed items',
'apophian-saif':'Start of [Dusk]:\nThis gains +50% faster attacks\nOn hit:\nGain 2 [Haste]\nInflict 2 [Poison]\n'+DN+'Inflict 3 [Slow]\nActivate absorbed items',
'god-king-khopesh':'Start of [Day]:\nThis gains +50% [Crit Chance]\nStart of [Dusk]:\nThis gains -50% [Crit Chance]\nOn hit:\nGain 2 [Haste]\nGain 2 [Regeneration]\n'+DY+'Inflict 6 [Burn]\nActivate absorbed items',
'swift-sunrise-spear':'Start of [Dawn]:\nShorten [Dawn] by 5 seconds\nExtend [Day] by 10 seconds\nStart of [Day]:\nThis gains +25% [Crit Chance]\nThis gains +50% faster attacks\nStart of [Dusk]:\nThis gains -25% [Crit Chance]\nSPECIAL 69 HP 50\nOn hit:\nInflict 3 [Burn]\n'+DY+'Inflict 3 [Burn]',
'scorpion-king':'On hit:\nInflict 3 [Poison]\n'+DN+'Inflict 2 [Poison]\n'+DN+'Inflict 2 [Slow]\nOn critical hit:\nActivate [Poison]\nPer [Poison] on opponent:\nThis gains +1% [Crit Chance]',
'twilight-scarab':'On this or [Star] [Pet] hit:\nGain 1 [Luck]\n'+DY+'Inflict 2 [Burn]\n'+DN+'Inflict 2 [Poison]\nOn this or [Star] [Pet] critical hit:\nThis and [Star] [Pet] gains +4% faster attacks',
'moon-scarab':'On hit:\nSteal 2 [Buff]\n'+DN+'Inflict 4 [Poison]\n'+DN+'Inflict 4 [Slow]',
'sun-scarab':'On hit:\nGain 2 [Regeneration]\nSteal 2 [Luck]\n'+DY+'Inflict 1 [Blind]\n'+DY+'Inflict 3 [Burn]',
'emperor-cobra':'On hit:\nSteal 1 [Luck] and 1 [Regeneration]\nInflict 3 [Poison]\n'+DY+'Inflict 3 [Burn]\nWhen hit ([Melee][Ranged][Pet]):\n20% chance to trigger an extra attack',
'shifting-visage':'Start of [Dawn]:\nGain 60 [Armor]\nReduce [Crit Damage] taken by 30%\nWhen hit ([Melee][Ranged][Pet]):\n50% chance to:\nSPECIAL 65 HP 2 1\nInflict 2 [Insanity]\nSPECIAL 65 HP 12 1\nInflict 2 [Slow]\nWhen critically hit ([Melee][Ranged][Pet]):\nInflict 2 [Curse]',
'duneshaper-jazerant':'Start of [Dawn]:\nGain 130 [Armor]\nGain 10 [Resist]\nReduce [Damage] taken by 30%\nStart of [Dusk]:\nReduce [Damage] taken by 14%\nWhen time of day changes:\nGain 12 [Armor] per [Star] item\nSteal 2 [Buff] per [Star] item\nInflict 2 [Poison] per [Star] item\nInflict 2 [Slow] per [Star] item',
'melange':'Start of [Dawn]:\nSPECIAL 68 HP 1\nEvery 3.2 seconds:\nGain 1 [Luck] or 1 [Haste] per [Star] [Type Food][Pet][Ranged]\nInflict 1 [Blind] or 1 [Insanity] per [Star] [Type Food][Melee][Type Armor]',
'canopic-jar':'Every 4 seconds:\nActivate absorbed items\nHealth below 50%:\nSteal 15 [Max Health] per second for 20 seconds\nInflict 2 [Curse] per second for 20 seconds',
'dustwind-turban':'Start of [Dawn]:\nGain 65 [Armor]\nEvery 3.8 seconds:\nSteal 4 [Buff]\nGain 10 [Armor]',
'sandbinder-shackles':'On [Star] [Type Mineral] activation:\n45% chance to inflict 3 [Debuff]',
'bargain-of-restless-vigor':'When hit ([Melee][Ranged]):\n40% chance to:\nSPECIAL 67 HP 1',
'bargain-of-blinding-fortunes':'When hit ([Melee][Ranged][Pet]):\n30% chance to inflict 3 [Blind] for 3 seconds',
'bargain-of-borrowed-time':'Start of [Day]:\n[Star] items gains +40% faster activations',
'bargain-of-exhausting-strength':'Every 3.5 seconds:\nDrain 1.5 [Stamina]',
'bargain-of-fleeting-shelter':'When time of day changes:\n[Star] [Melee][Ranged][Pet] gains +6 [Damage]',
'bargain-of-hollow-retribution':'On [Star] [Melee][Ranged][Pet] hit:\n60% chance to steal 5 [Health]',
'bargain-of-maddening-recovery':'','bargain-of-meager-sips':'',
'bargain-of-searing-salves':'On [Star] [Melee][Ranged][Pet] hit:\nSPECIAL 65 HP 2 2\n60% chance to inflict 3 [Burn]',
'bargain-of-shared-sorcery':'Every 4 seconds:\nGain 1 [Mana]\n60% chance to gain 10 [Resist]',
'bargain-of-stumbling-speed':'After 4 seconds:\nInflict [Stun] for 2 seconds',
'bargain-of-surfeited-feasts':'When time of day changes:\nSPECIAL 70 HP 0.2',
'bargain-of-tainted-transfusion':'When hit ([Melee]):\n30% chance to gain 1 [Thorns]\nWhen hit ([Ranged]):\n30% chance to inflict 3 [Curse]'}
KT='KATANA:\nSPECIAL 39 HP 1\nOn hit:\n'
OV={
'hand-crossbow':'On hit:\nSPECIAL 40 HP 3',
'ironwood-boltcaster':'On hit:\nSPECIAL 40 HP 4 1',
'titanwood-repeater':'On hit:\nSPECIAL 40 HP 8 2\nOn critical hit:\nSPECIAL 40 HP 8 2',
'arcane-bolt-blaster':'On hit:\nInflict 3 [Burn]\nSPECIAL 40 HP 10 4 10\nOn critical hit:\nSPECIAL 40 HP 10 4 10',
'autotrigger':'Start of [Dawn]:\n[Star] [Ranged] gains +20% faster attacks for 10 seconds',
'gleaming-kunai':KT+'Inflict 2 [Bleed]\nGain +2% [Crit Chance]',
'moonlit-blade':KT+'Inflict 2 [Bleed]\nGain +3% [Crit Chance]\nOn critical hit:\nInflict 2 [Bleed]',
'zephyr-s-edge':KT+'Inflict 3 [Bleed]\nGain +5% [Crit Chance]\nOn critical hit:\nInflict 3 [Bleed]\nInflict 3 [Poison]',
'astral-reaver':KT+'Inflict 6 [Bleed]\nInflict 6 [Poison]\nGain +5% [Crit Chance]\nGain +10% [Crit Damage]',
'scroll-of-replenishment':'Every 5 seconds:\nGain 1 [Regeneration] per [Star] [Type Food][Pet][Type Potion]\nAfter 15 seconds:\nActivate [Regeneration] twice\n[Star] [Type Potion] gains +1 more use',
'bolt-quiver':'Start of [Day][Dusk][Night]:\nSPECIAL 41 HP 2',
'midori-quiver':'Start of [Day][Dusk][Night]:\nSPECIAL 41 HP 2\nOn [Star] Bolt hit:\n50% chance to:\nRemove 1 [Regeneration]\nInflict 2 [Poison]',
'midori-toxin':'ANYCRIT:\nUse 2 [Mana] to remove 4 [Regeneration]\nInflict 4 [Poison]',
'oil':'ONBURN:\nInflict 5 [Burn]',
'midori-bolt':'On hit:\nUse 2 [Mana] to remove 6 [Regeneration]\nInflict 6 [Poison]',
'toxic-bolt':'On hit:\nInflict 6 [Poison]','flame-bolt':'On hit:\nInflict 6 [Burn]','razor-bolt':'On hit:\nInflict 3 [Bleed]\nRemove 2 [Regeneration]','iron-bolt':'On hit:\nInflict 1 [Bleed]\nRemove 1 [Regeneration]',
'soulpiercer':'On hit:\nInflict 6 [Debuff]\nDrain 1 [Stamina]\nRemove 3 [Regeneration]',
'midori-smokebomb':'After 12 seconds:\nInflict 2 [Poison] per second for 10 seconds\nInflict 1 [Blind] per second for 10 seconds',
'scroll-of-blood':'Every 5 seconds:\nInflict 1 [Bleed] per [Star] [Melee][Ranged][Pet]\nAfter 15 seconds:\nSPECIAL 45 BLEED 1\nAfter 25 seconds:\nSPECIAL 51 BLEED 1',
'scroll-of-sharp-edges':'Every 5 seconds:\n[Star] [Melee][Ranged][Pet] gains +50% [Crit Damage]\nAfter 10 seconds:\n[Star] [Melee][Ranged][Pet] gains +50% [Crit Chance]\nAfter 15 seconds:\nSPECIAL 46 HP 1\nAfter 20 seconds:\nSPECIAL 46 HP 2',
'scroll-of-binding':'Every 5 seconds:\nSPECIAL 52 HP 1\nAfter 15 seconds:\nInflict [Stun] for 2 seconds\nAfter 20 seconds:\nInflict 10 [Slow] per [Star] [Melee][Ranged][Pet]',
'timeless-hourglass':'Every 1 seconds:\n[Star] [Melee][Ranged] gains +2% [Crit Damage]\nHealth below 20%:\nCleanse 75 [Debuff]\nSPECIAL 47 HP 50\nSPECIAL 48 HP 1',
'flashbang':'Health below 50%:\nInflict 30 [Blind] for 6 seconds\nInflict [Stun] for 1 second per [Star] [Melee][Ranged]',
'kitsune-spirit-mask':'Every 4.2 seconds:\n[Star] [Melee][Ranged] gains +2 [Damage] and +10% [Crit Chance]',
'noxious-lantern':'Start of [Dawn]:\nInflict 5 [Poison]\nEvery 1.8 seconds:\nInflict 1 [Poison]\nSPECIAL 44 HP 1',
'nutmeg':'On hit:\nSPECIAL 43 HP 1',
'astral-gloves':'Start of [Dawn]:\nGain 35 [Armor]\nSPECIAL 41 HP 4\nSPECIAL 42 HP 1\n[Star] [Melee][Ranged] gains +20% [Crit Chance]',
'serpent-deathbolt':'On hit:\nInflict 4 [Poison]\nSPECIAL 50 HP 1\nOn [Star] [Pet] hit:\nSPECIAL 49 HP 3',
'jade-stone':'Start of [Dawn]:\n[Star] [Melee][Ranged] gains +10% [Accuracy] and +5% [Crit Chance]',

'carp':'Every 3.8 seconds:\nGain 1 [Mana]\n50% chance to gain 1 [Luck]',
'poison-apple':'When hit ([Pet]):\n50% chance to:\nSPECIAL 60 HP 10',
'critical-focus':f'Per [Burn] on opponent:\n{MRP} gains +1% [Crit Chance]\nPer [Slow] on opponent:\n{MRP} gains +1% [Crit Chance]',
'blazegaze':'On hit:\nInflict 5 [Blind] for 5 seconds\nOn [Star] [Melee][Ranged][Pet] hit:\n50% chance to inflict 2 [Burn]\nPer [Blind] on opponent:\nThis gains +5% faster attacks\nPer [Burn] on opponent:\nThis gains +5% faster attacks',
'vampire-s-scepter':'On attack:\nUse 8 [Mana] to steal 32 [Health]\nOn hit:\nGain 4 [Mana]\nSPECIAL 35 HP 8\nOn [Star] [Melee][Ranged] hit:\n50% chance to:\nSPECIAL 35 HP 6',
'moldemort':'',
'ratymandias':'On hit:\nGain 1 [Mana], 1 [Luck], 1 [Resist] per [Star] [Type Rat]',
'fire-vortex':'Every 3 seconds:\nGain 2 [Mana]\nSPECIAL 21 MANA 70 1\nInflict 2 [Burn] per [Star] [Ranged]',
'book-of-everlasting-flame':'Start of [Dawn]:\nSPECIAL 28 BURN 1\nWhen time of day changes:\nGain 2 [Regeneration]\nInflict 1 [Burn]\nEvery 9 [Burn] inflicted on opponent:\nGain 25 [Max Health]',
'dormant-dragon-egg':'',
'phylactery-truffle':'Every 4.4 seconds:\nHeal 5 [Health] per [Star] [Type Food][Type Plant][Type Fungus]\nStart of [Dusk]:\nThis goes 100% faster',
'the-tenderizer':'Start of [Dawn]:\nGain +15% [Crit Chance] per [Star] [Type Food]\nOn critical hit:\nRemove 20% [Max Health]\nPer 70 [Max Health] you lead:\nGain +20% [Crit Damage]',
'kitten-s-oven-mittens':'On every [Burn] activation on you:\nGain 2 [Haste]\nCleanse 1 [Burn]\nPer [Burn] on opponent:\n[Star] [Type Food] gains +1% faster activations',
'axolotl-familiar':'Start of [Dawn][Day][Dusk][Night]:\nGain {AX} [Regeneration]\nWhen you heal:\nHeal 2 [Health]',
'veiled-sporecap-cape':'Start of [Dawn]:\nGain {VC} [Max Health] per [Star] [Type Fungus]\nOn [Star] [Melee][Ranged][Pet] hit:\n40% chance to inflict 3 [Slow]',
'fleshfeeder-slug':'Start of [Dawn]:\nGain {FM} [Max Health]\nOn hit:\nSteal {FS} [Health]',
'temporal-stone':'Start of [Dawn]:\nSPECIAL 33 HASTE 1 60\nPer 4 [Haste] gained by opponent:\nInflict 1 [Slow]\n[Star] [Melee][Ranged][Pet] gains +3% faster attacks',
'blood-moon-berry':'Every 3 seconds:\nInflict 1 [Bleed] per [Star] empty bag slot\nStart of [Dusk]:\nSPECIAL 34 BLEED 2\nStart of [Night]:\nSPECIAL 34 BLEED 1',
'boomslang':'On hit:\nInflict 2 [Poison]\nWhen hit ([Melee][Ranged][Pet]):\n20% chance to trigger an extra attack',
'exhaustion-stone':'Every 3.3 seconds:\nGain 3 [Armor] per [Star] [Ranged]\nStart of [Dawn]:\nSPECIAL 36 HP 2',
'fermented-grape-juice':'Every 7 seconds:\nSPECIAL 31 HP 1\nWhen consumed:\nGain 2 [Buff] per second for 4 seconds\nCleanse 2 [Debuff] per second for 4 seconds\nReduce [Cooldown] by 1 second',
'aged-grape-juice':'Every 6 seconds:\nSPECIAL 31 HP 1\nWhen consumed:\nGain 2 [Buff] per second for 5 seconds\nCleanse 2 [Debuff] per second for 5 seconds\nReduce [Cooldown] by 1 second',
}
OV.update(HK); OV.update(MK); OV.update(TK); OV.update(ZH)
STAGE=1
def compile_item(k,eff=None):
    d=D[k]; txt=eff if eff is not None else OV.get(k,d['eff'])
    st=STAGE; txt=txt.replace('{AX}',str([4,4,14][st])).replace('{VC}',str([30,30,126][st])).replace('{FM}',str([30,30,150][st])).replace('{FS}',str([7,7,35][st]))
    txt=txt.replace('Every\n','Every ')
    lines=[re.sub(r'\s+',' ',x).strip() for x in txt.split('\n') if x.strip()]
    trigs=[];cur=None
    def new(h): 
        t={'t':h[0],'p':[x for x in h[1:] if not isinstance(x,str)],'s':[x for x in h[1:] if isinstance(x,str)],'a':[]}; trigs.append(t); return t
    for l in lines:
        ishead=(l.endswith(':') or l in('Start of [Dawn]',)) and not re.match(r'(?i)(\d+%|use |also |activate absorbed)',l)
        if ishead or re.match(r'(?i)on shop entered',l):
            h=header(l,d)
            if h is None:
                a=line(l.rstrip(':'),k)
                if a is None: bad.append((d['name'],'HEAD',l)); cur=new((99,)); continue
            else: cur=new(h); continue
        if cur is None: cur=new((0,1))
        a=line(l.rstrip(':') if not re.match(r'(?i)(\d+%|use )',l) else l,k)
        if a is None:
            if cur['t']!=99: bad.append((d['name'],cur['t'],l))
        elif cur['t']!=99: cur['a']+=a
        elif l.startswith(('No ','Absorb')): pass
    out=[]
    for t in trigs:
        if t['t']==99: continue
        n=len(t['a'])
        for i,a in enumerate(t['a']):
            if a[0] in(0,1) and a[8]==-1: a[8]=n-i-1
        for i in range(n-2,-1,-1):   # a chance roll directly in front of a cost covers all that the cost covers
            x,y=t['a'][i],t['a'][i+1]
            if x[0]==0 and y[0]==1 and x[8]>=1: x[8]=max(x[8],1+y[8])
        if t['t']==22:
            sc=scale(t['s'][0][0].lower()+t['s'][0][1:]) if 'you lead' not in t['s'][0] else (5,1,70,0); 
            for a in t['a']:
                if a[0] in (9,16): a[4:8]=[float(x) for x in sc]
        if t['a']: out.append(t)
    return out
