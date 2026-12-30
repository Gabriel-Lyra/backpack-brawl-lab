#pragma once
// Module 3: choose WHICH items (and bags) to own, under gold and luck budgets for a round.
#include "eval.hpp"
#include "econ.hpp"
struct Budget{int round,gold;float luck;};
// Luck caps are read off real boards (tools/calibrate). Gold too: the parts of two real round 11 boards cost 101 and 138 with 118 of
// income so far, and four boards from round 21-22 cost 195 to 287 with about 280.
inline Budget budgetFor(const Econ&E,int round){Budget b;b.round=round;b.gold=E.goldBy(round)-max(0,7*(round-11)/2);b.luck=round<=4?3.f:round<=9?6.f:9.f;return b;}
struct Itemizer{const Econ&E;int hero;Budget B;vector<int>pool;vector<Placed>slots;vector<int>tw[3];int med,stam,arm,fan,cast,drift;
 Itemizer(const Econ&e,int h,Budget b):E(e),hero(h),B(b){med=idOf("medium-bag");stam=idOf("stamina-sack");arm=idOf("armor-pack");fan=idOf("fanny-pack");cast=idOf("cast-net");drift=idOf("drift-net");
  for(size_t i=0;i<E.leaf.size();i++){const Item&t=IT[i];if(t.bag||t.cells.empty())continue;if(t.pool&&t.pool!=h)continue;if(t.rar==5){if(b.round<9||t.pool!=h)continue;}else if(t.rar==6){if(b.round<5||!count(E.relic.begin(),E.relic.end(),(int)i))continue;}else if(t.rar==7)continue;Build x;x.hero=h;x.v={{(int)i,0,0,0}};if(E.cost(x)>b.gold||E.luck(x,b.round)>min(b.luck,1.6f*3))continue;pool.push_back(i);}
  int hb=-1;for(int s:E.start[h])if(IT[s].bag==BHERO)hb=s;
  auto S=[&](int it,int r,int c,int ro=0){slots.push_back({it,c,r,ro});};
  if(h==6){S(hb,2,5);S(med,4,5);S(cast,0,5);S(stam,2,2);S(stam,3,2);S(med,2,0);S(stam,1,2);S(stam,4,2);S(med,0,0);S(med,4,0);S(stam,0,2);S(stam,5,2);S(med,2,7);S(med,0,7);S(med,4,7);}
  else{S(hb,2,2,1);S(med,2,5);S(stam,1,2);S(med,2,0);S(stam,4,2);S(med,0,5);S(med,4,5);S(med,0,0);S(med,4,0);S(stam,0,2);S(stam,5,2);S(med,2,7);S(med,0,7);S(med,4,7);}}
 int nStart()const{return hero==6?3:2;}
 bool within(const Build&b)const{int u=0,r=0;for(auto&p:b.v){u+=IT[p.it].rar==5;r+=IT[p.it].rar==6;}if(u>1||r>1||E.cost(b)>B.gold)return false;float hard=0;return E.luck(b,B.round,nullptr,&hard)<=B.luck&&hard<=1.6f;} // no single part under a 20% chance
 int smart(const Build&b,Rng&g)const{ // prefer items that link with something already owned
  if(b.v.empty()||g.i(4)==0)return pool[g.i(pool.size())];int a=b.v[g.i(b.v.size())].it;int best=pool[g.i(pool.size())];float bs=-1;for(int k=0;k<12;k++){int c=pool[g.i(pool.size())];float s=useful(a,c)+useful(c,a)+.3f*g.u();if(s>bs){bs=s;best=c;}}return best;}
 bool covered(const Build&b,int r,int c)const{for(auto&p:b.bags)for(auto&z:SH[p.it][p.r].c)if(p.y+z.first==r&&p.x+z.second==c)return true;return false;}
 void bagMove(Build&b,Rng&g)const{int k=g.i(10);if(k<5||(int)b.bags.size()<=nStart()){for(auto&s:slots){bool fr=true;for(auto&z:SH[s.it][s.r].c)fr&=!covered(b,s.y+z.first,s.x+z.second);if(fr){b.bags.push_back(s);return;}}}
  if((int)b.bags.size()<=nStart())return;int i=nStart()+g.i(b.bags.size()-nStart());int kind=IT[b.bags[i].it].bag;if(k<7){b.bags.erase(b.bags.begin()+i);return;}
  if(kind==BMED||kind==BARMOR||kind==BCAST){int o[3]={med,arm,hero==6?cast:med};int q=g.i(4);if(q<3)b.bags[i].it=o[q];else{Placed p=b.bags[i];b.bags[i]={fan,p.x,p.y,0};b.bags.push_back({fan,p.x,p.y+1,0});}}
  else if(kind==BSTAM&&hero==6&&B.round>=6){int r=b.bags[i].y/2*2;int o=-1;for(size_t j=0;j<b.bags.size();j++)if((int)j!=i&&IT[b.bags[j].it].bag==BSTAM&&b.bags[j].y/2*2==r&&b.bags[j].x==b.bags[i].x)o=j;if(o>=0){int x=b.bags[i].x;b.bags.erase(b.bags.begin()+max(i,o));b.bags.erase(b.bags.begin()+min(i,o));b.bags.push_back({drift,x,r,0});}}}
 // re-fit the item list on the bags starting from current positions; whatever can't fit is dropped
 bool refit(Build&b,Rng&g,int iters)const{vector<int>items;for(auto&p:b.v)items.push_back(p.it);if(items.empty()||items.size()>38)return false;Packer k(hero,b.bags,items);for(size_t i=0;i<items.size();i++){k.p[i]=b.v[i];if(!k.fits(b.v[i]))continue;bool fr=true;for(auto&c:SH[b.v[i].it][b.v[i].r].c)fr&=k.g[b.v[i].y+c.first][b.v[i].x+c.second]<0;if(fr){k.put(i,i);k.on[i]=1;}}
  Build o=k.run(g,iters,.6f);if(o.v.empty())return false;b=o;return true;}
 bool propose(Build&n,const Build&cur,Rng&g)const{n=cur;int k=g.i(100);bool upg=false;if(k<42||n.v.size()<2)n.v.push_back({smart(n,g),0,0,0});else if(k<62){int i=g.i(n.v.size());int s=smart(n,g);n.v[i].it=s;n.v[i].r=g.i(4);}else if(k<70)n.v.erase(n.v.begin()+g.i(n.v.size()));else if(k<82)bagMove(n,g);
  else if(k<90){int a=n.v[g.i(n.v.size())].it;vector<int>o;for(int c:pool)if(count(E.craft[c].begin(),E.craft[c].end(),a))o.push_back(c);if(o.empty())return false;int c=o[g.i(o.size())];for(int q:E.craft[c])for(size_t j=0;j<n.v.size();j++)if(n.v[j].it==q){n.v.erase(n.v.begin()+j);break;}n.v.push_back({c,0,0,g.i(4)});upg=true;}
  // over budget: drop items, never the one just added
  int t=0;while(!within(n)&&t++<8&&n.v.size()>1)n.v.erase(n.v.begin()+g.i(n.v.size()-(k<42||upg?1:0)));if(!within(n))return false;return refit(n,g,900)&&within(n);}
 Build seed(Rng&g)const{Build b;b.hero=hero;for(int i=0;i<nStart();i++)b.bags.push_back(slots[i]);for(int s:E.start[hero])if(!IT[s].bag)b.v.push_back({s,0,0,0});if(!refit(b,g,4000))b.v.clear();return b;}
 Build search(Fight&f,const vector<Board>&O,float hp,Rng&g,int iters,Build cur={})const{if(cur.v.empty())cur=seed(g);Board cb,nb;compileBoard(cur,cb);Build n;int explore=iters*3/4;unsigned long long sd=g.n()>>8;float cs=fightAll(f,cb,O,hp,1,sd);
  for(int z=0;z<iters;z++){if(!propose(n,cur,g)||!compileBoard(n,nb))continue;if(z<explore){if(z%40==0){sd=g.n()>>8;cs=fightAll(f,cb,O,hp,1,sd);}float s=fightAll(f,nb,O,hp,1,sd),T=.05f*(1-(float)z/explore)+.004f;if(s>=cs||g.u()<expf((s-cs)/T)){cur=n;cb=nb;cs=s;}}
   else{sd=g.n()>>8;if(fightAll(f,nb,O,hp,2,sd)<=fightAll(f,cb,O,hp,2,sd)+.004f)continue;bool ok=true;float a=0,c=0;for(int q=1;q<=4&&ok;q++){sd=g.n()>>8;a+=fightAll(f,nb,O,hp,2,sd);c+=fightAll(f,cb,O,hp,2,sd);ok=a>c+.002f*q-(q<4?.01f:0);}if(!ok)continue;cur=n;cb=nb;}}
  cur.score=fightAll(f,cb,O,hp,30,g.n()>>8);return cur;}
};
