// The browser build reads a screenshot and coaches a board. SHOTS=<folder> for the private screenshots; the rest runs without.
import fs from 'fs';
const m=new WebAssembly.Module(fs.readFileSync('data/bb.wasm'));const imp={};for(const x of WebAssembly.Module.imports(m))(imp[x.module]??={})[x.name]=()=>0;
const I=new WebAssembly.Instance(m,imp).exports;I._initialize?.();const E=new TextEncoder,D=new TextDecoder;
const S=s=>{const b=E.encode(s),p=I.buf(b.length);new Uint8Array(I.memory.buffer).set([...b,0],p);return p},G=p=>{const u=new Uint8Array(I.memory.buffer);let e=p;while(u[e])e++;return D.decode(u.slice(p,e))};
let bad=0,n=0;const ok=(c,t)=>{n++;if(!c)bad++;console.log((c?'ok   ':'FAIL ')+t)};const T=()=>performance.now();
I.load(...['items','items_mid','items_max'].map(f=>S(fs.readFileSync(`data/${f}.txt`,'utf8'))));I.foes(S(fs.readFileSync('data/foes.txt','utf8')));
const y=fs.readFileSync('data/yours.txt','utf8').split('\n')[1].split('|')[1],[,items]=fs.readFileSync('examples/storage.txt','utf8').split('\n');
const bagWords='drift-net fanny-pack critical-sack stamina-sack medium-bag briny-fish-basket cast-net'.split(' '),bags=y.split(' ').filter(t=>!t.includes('@')||bagWords.includes(t.split('@')[0])).join(' ');
ok(I.lab(S(bags),S(items),16,983)>20,'opponents loaded');let t=T(),[same,a,b,next]=G(I.step(S(y),1)).split('|');ok(same==='1'&&+b>+a,`one step: ${(a*100).toFixed(1)}% -> ${(b*100).toFixed(1)}% in ${((T()-t)/1000).toFixed(1)}s`);
t=T();const r=G(I.search(1,S(''),3,3000)).split('|');ok(r[1].split(' ').length>20,`a cold search gives a board at ${(r[0]*100).toFixed(1)}% in ${((T()-t)/1000).toFixed(1)}s`);
const j=JSON.parse(G(I.report(S(y),5)));ok(j.win>.2&&j.dmg['admiralty-anchor']>100,'the report is valid JSON');// a better board wins more against the pool; that does not promise a win against the board it came from (Death for Holy Essence: 52% -> 56%, duel 47%)
const q1=I.score(S(next),400),q0=I.score(S(y),400);ok(q1>q0+.02,`the step holds up over many more fights: ${(q0*100).toFixed(1)}% -> ${(q1*100).toFixed(1)}%`);const du=I.versus(S(y),S(y),3000);ok(Math.abs(du-.5)<.03,`a board against itself is even: ${(du*100).toFixed(1)}%`);
const ic=fs.readFileSync('data/icons.bin'),p=I.buf(ic.length);new Uint8Array(I.memory.buffer).set(ic,p);ok(I.icons(p,ic.length)>570,'pictures loaded');
if(process.env.SHOTS)for(const f of['shop_full','shop_empty','fight2']){const rgb=fs.readFileSync(process.env.SHOTS+'/'+f+'.rgb'),q=I.buf(1080*2400*4),u=new Uint8Array(I.memory.buffer);for(let i=0,k=0;i<rgb.length;i+=3,k+=4){u[q+k]=rgb[i];u[q+k+1]=rgb[i+1];u[q+k+2]=rgb[i+2];u[q+k+3]=255}t=T();const o=JSON.parse(G(I.readshot(q,1080,2400,0)));I.rel(q);console.log(`     ${f}: ${((T()-t)/1000).toFixed(1)}s, items ${o.boards.map(b=>b.v.length)}, bags ${o.boards.map(b=>b.bags.length)}, storage ${o.pile.length}, hero ${o.hero}`);ok(o.hero===6,f+' is read')}
console.log(n+' checks, '+bad+' FAILED');process.exit(bad?1:0);
