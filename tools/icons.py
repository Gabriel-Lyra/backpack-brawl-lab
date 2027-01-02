"""Item art -> data/icons.bin, the small fingerprints the screenshot reader compares against. Art is read from a folder of
item icons, one per slug (python3 tools/icons.py <folder>) and is not kept in the repo. 12 pixels a cell; colour in 5 bits, alpha in 1 is enough."""
import json,os,struct,sys
import numpy as np
from PIL import Image
P=12; D=json.load(open('data/items.json')); src=sys.argv[1]; out=[]; miss=[]; had={}
if os.path.exists('data/icons.bin'):   # items with no art in the folder keep the fingerprint they had
    b=open('data/icons.bin','rb').read(); o=4
    for _ in range(struct.unpack('<HH',b[:4])[1]): e=o+1+b[o]; n=e+2+2*P*P*b[e]*b[e+1]; had[b[o+1:e].decode()]=b[o:n]; o=n
for k,v in D.items():
    if not v['cells'] or not os.path.exists(f'{src}/{k}'):
        if k in had: out.append(had[k])
        else: miss.append(k)
        continue
    ys=[c[0] for c in v['cells']]; xs=[c[1] for c in v['cells']]; H=max(ys)-min(ys)+1; W=max(xs)-min(xs)+1
    im=Image.open(f'{src}/{k}').convert('RGBA'); w,h=im.size
    s=min(W/w,H/h); nw,nh=round(w*s*P),round(h*s*P)        # art keeps its proportions, centred on its cells
    a=np.asarray(im,float); a[...,:3]*=a[...,3:]/255; pm=[Image.fromarray(a[...,i].astype('f')).resize((nw,nh),Image.BOX) for i in range(4)]
    a=np.stack([np.asarray(p) for p in pm],-1); al=a[...,3:]; rgb=np.where(al>8,a[...,:3]*255/np.maximum(al,1),0)
    c=np.zeros((H*P,W*P,4)); y0,x0=(H*P-nh)//2,(W*P-nw)//2; c[y0:y0+nh,x0:x0+nw]=np.concatenate([rgb,al],-1)
    c=c.clip(0,255).astype(int); px=((c[...,0]>>3)<<11|(c[...,1]>>3)<<6|(c[...,2]>>3)<<1|(c[...,3]>127)).astype('<u2')
    out.append(struct.pack('<B',len(k))+k.encode()+bytes([W,H])+px.tobytes())
open('data/icons.bin','wb').write(struct.pack('<HH',P,len(out))+b''.join(out))
print(len(out),'icons,',os.path.getsize('data/icons.bin')//1024,'KB; no art for',miss)
