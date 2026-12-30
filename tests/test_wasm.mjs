import fs from 'fs';
const m=new WebAssembly.Module(fs.readFileSync('data/bb.wasm'));console.log('imports',WebAssembly.Module.imports(m).map(x=>x.name).join(' '));
let I;const stub=new Proxy({},{get:(t,k)=>(...a)=>{if(k==='proc_exit')throw Error('exit');if(k==='random_get'){return 0}return k==='fd_write'?0:0}});
const imp={};for(const x of WebAssembly.Module.imports(m)){(imp[x.module]??={})[x.name]=stub[x.name]}
I=new WebAssembly.Instance(m,imp).exports;I._initialize?.();
const enc=new TextEncoder,dec=new TextDecoder;const S=s=>{const b=enc.encode(s),p=I.buf(b.length);new Uint8Array(I.memory.buffer).set([...b,0],p);return p};const R=p=>{const u=new Uint8Array(I.memory.buffer);let e=p;while(u[e])e++;return dec.decode(u.slice(p,e))};
const load=()=>{const p=['items','items_mid','items_max'].map(f=>S(fs.readFileSync(`data/${f}.txt`,'utf8')));const n=I.load(...p);p.forEach(x=>I.rel(x));return n};console.log('items',load());
const N=fs.readFileSync('/tmp/ser.txt','utf8').trim().split('\n').map(l=>l.split('|'));const P=JSON.parse(fs.readFileSync('/tmp/ser.json','utf8'));let bad=0,t=Date.now(),n=0;
for(const [a,b,w] of P){const e=R(I.setb(0,S(N[a][1])))+R(I.setb(1,S(N[b][1])));const r=JSON.parse(R(I.fights(1500,460,7)));n+=1500;if(e||Math.abs(r.win-w)>.05){bad++;console.log('DIFF',N[a][0],N[b][0],r.win,w,e)}}
console.log(P.length+' matchups, browser vs native, mismatches:',bad,' fights/s',Math.round(n/(Date.now()-t)*1000));const rp=JSON.parse(R(I.replay(460,5)));console.log('replay points',rp.tl.length/33,rp.len,rp.tl.slice(0,6));
