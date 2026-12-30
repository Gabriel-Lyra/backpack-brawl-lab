#pragma once
// Module 4: play the shop phase round by round: income, offers, rerolls, sales, bag guarantee, crafting, relic, unique, fishing.
#include "items.hpp"
inline int salePrice(int g){return max(1,(int)ceilf(g*2/3.f-1e-4f));}
inline int sellPrice(int g){return (g+1)/2;}
inline int rerollCost(int k){return k<=5?1:k<=10?2:3;}
struct Offer{int it,price;bool held;};
struct Shop{const Econ&E;int hero;vector<int>by[5],bagBy[5];int sinceBag=0;vector<Offer>offer;
 Shop(const Econ&e,int h):E(e),hero(h){for(int i:e.shop[h])if(IT[i].rar<5){by[IT[i].rar].push_back(i);if(IT[i].bag)bagBy[IT[i].rar].push_back(i);}}
 int draw(int round,Rng&g,float up,float down){const Round&R=E.R[min(round,(int)E.R.size())-1];float u=g.u()*100;int r=0;while(r<4&&u>=R.r[r]){u-=R.r[r];r++;}
  if(r<4&&g.u()<up)r++;else if(r>0&&g.u()<down)r--;            // clovers: one step at most, up before down
  while(r>0&&by[r].empty())r--;int it=by[r][g.i(by[r].size())];
  if(IT[it].bag)sinceBag=0;else if(++sinceBag>10){int q=r;while(q>0&&bagBy[q].empty())q--;it=bagBy[q][g.i(bagBy[q].size())];sinceBag=0;}return it;}
 void roll(int round,Rng&g,float up=0,float down=0){vector<Offer>n;for(auto&o:offer)if(o.held)n.push_back(o);while(n.size()<5){int it=draw(round,g,up,down),p=IT[it].gold;if(g.u()<.05f)p=salePrice(p);n.push_back({it,p,false});}offer=n;}
};
struct Run{const Econ&E;int hero;Rng&g;Shop shop;vector<int>own;map<int,int>want;map<int,int>later;int gold=0,round=1,rerollN=0,relic=-1,unique=-1;map<int,int>fail;int spentRerolls=0;bool cutOff=false;
 Run(const Econ&e,int h,Rng&G):E(e),hero(h),g(G),shop(e,h),own(e.start[h]){income();}
 int has(int it)const{return count(own.begin(),own.end(),it);}
 void drop(int it){auto p=find(own.begin(),own.end(),it);if(p!=own.end())own.erase(p);}
 void catchFish(int w){if(!E.fish[w].empty())own.push_back(E.fish[w][g.i(E.fish[w].size())]);}
 void tryFish(int it,float base,float step,int w){float p=base+step*fail[it];if(g.u()<p){fail[it]=0;catchFish(w);}else fail[it]++;}
 void income(){gold+=E.R[min(round,(int)E.R.size())-1].gold;rerollN=0;if(round==1)return;vector<int>o=own;for(int i:o){const string&k=IT[i].k;auto is=[&](const char*s){return k==s;};
   if(is("bronze-bar"))gold+=2;else if(is("gold-bar")||is("gothic-shield"))gold+=5;else if(is("golden-clover")||is("golden-skull"))gold+=g.i(4);else if(is("golden-egg"))gold+=g.i(3);
   else if(is("ranger-s-satchel"))own.push_back(idOf("dragonleaf"));else if(is("wizard-s-pouch"))own.push_back(idOf("starbloom"));else if(is("dragonleaf-sapling"))own.push_back(idOf("dragonleaf"));
   else if(is("briny-fish-basket"))own.push_back(idOf(g.i(2)?"guppy":"length-of-rope"));
   else if(is("cast-net")){for(int s=0;s<2;s++)if(g.u()<.2f)catchFish(0);}else if(is("drift-net")){for(int s=0;s<3;s++)if(g.u()<.2f)catchFish(1);}else if(is("bottom-trawl")){for(int s=0;s<4;s++)if(g.u()<.2f)catchFish(2);} // ASSUMED empty slots: 2, 3, 4
   else if(is("fisherman-s-hook"))tryFish(i,.3f,.05f,0);else if(is("fishing-rod"))tryFish(i,.5f,.1f,0);else if(is("sturdy-fly-gaff")||is("fishing-harpoon")||is("tidal-staff"))tryFish(i,.5f,.1f,1);
   else if(is("cast-iron-anchor"))tryFish(i,.25f,.05f,2);else if(is("admiralty-anchor"))tryFish(i,.5f,.1f,2);else if(is("everdrift-anchor")||is("neptune-s-wrath"))catchFish(2);}}
 // parts still missing for the plan, given what is owned (whole items first, then half-built ones)
 map<int,int>missing()const{map<int,int>o,m;for(int i:own)o[i]++;for(int i:{relic,unique})if(i>=0)o[i]++;vector<pair<int,int>>st;for(auto&w:want){int k=min(o[w.first],w.second);o[w.first]-=k;if(w.second>k)st.push_back({w.first,w.second-k});}
  while(!st.empty()){auto w=st.back();st.pop_back();int k=min(o[w.first],w.second);o[w.first]-=k;w.second-=k;if(!w.second)continue;if(E.craft[w.first].empty()||IT[w.first].rar>=5)m[w.first]+=w.second;else for(int c:E.craft[w.first])st.push_back({c,w.second});}return m;}
 void craft(){for(bool again=true;again;){again=false;map<int,int>o;for(int i:own)o[i]++;map<int,int>keep;vector<int>todo;for(auto&w:want){int k=min(o[w.first],w.second);keep[w.first]+=k;for(int j=k;j<w.second;j++)todo.push_back(w.first);}
   for(size_t z=0;z<todo.size()&&!again;z++){int t=todo[z];if(E.craft[t].empty())continue;map<int,int>nd;for(int c:E.craft[t])nd[c]++;bool ok=true;for(auto&n:nd)ok&=o[n.first]-keep[n.first]>=n.second;if(ok){for(int c:E.craft[t])drop(c);own.push_back(t);again=true;}else for(auto&n:nd)if(o[n.first]-keep[n.first]<n.second&&!E.craft[n.first].empty())todo.push_back(n.first);else if(o[n.first]-keep[n.first]>=n.second)keep[n.first]+=n.second;}}}
 bool buyDirect(int it){if(gold<IT[it].gold)return false;gold-=IT[it].gold;own.push_back(it);return true;}
 // sell pieces the plan has no use for, cheapest value first, until `need` gold is there
 bool sellFor(int need){while(gold<need){map<int,int>w0=want;auto base=missing();int bi=-1;float bv=1e9;for(size_t i=0;i<own.size();i++){if(IT[own[i]].bag||want.count(own[i]))continue;vector<int>s=own;own.erase(own.begin()+i);auto m=missing();own=s;if(m!=base)continue;if(IT[own[i]].gold<bv&&IT[own[i]].gold>0){bv=IT[own[i]].gold;bi=i;}}if(bi<0)return false;gold+=sellPrice(IT[own[bi]].gold);own.erase(own.begin()+bi);}return true;}
 void pick(const vector<int>&pool,int options,int cost,int&slot,bool isRelic){int tgt=-1;for(auto*q:{&want,&later})for(auto&w:*q)if(IT[w.first].rar==(isRelic?6:5)&&!IT[w.first].bag)tgt=w.first; // the end-game board decides: there is only one pick
  for(int t=0;t<2;t++){vector<int>o;while((int)o.size()<min(options,(int)pool.size())){int x=pool[g.i(pool.size())];if(!count(o.begin(),o.end(),x))o.push_back(x);}if(slot<0||count(o.begin(),o.end(),tgt))slot=count(o.begin(),o.end(),tgt)?tgt:o[0];if(slot==tgt||tgt<0||gold<cost)return;gold-=cost;}}
 void shopPhase(){if(round==5&&relic<0)pick(E.relic,4,6,relic,true);if(round==9&&unique<0){vector<int>u;for(int x:E.uniq[hero])if(!IT[x].bag)u.push_back(x);pick(u,2,10,unique,false);}
  float up=0,down=0;int freeR=0;for(int i:own){const string&k=IT[i].k;if(k=="lucky-clover")up+=.3f;if(k=="golden-clover")up+=.4f;if(k=="golden-skull")up+=.5f;if(k=="cursed-clover")down+=.3f;if(k=="dusty-book"||k=="holy-libram"||k=="book-of-everlasting-flame")freeR++;}
  shop.roll(round,g,up,down);for(int t=0;t<40;t++){auto m=missing();bool bought=true;while(bought){bought=false;int bi=-1;float bv=-1;for(size_t i=0;i<shop.offer.size();i++){auto&o=shop.offer[i];auto f=m.find(o.it);if(f==m.end()||f->second<=0)continue;float v=IT[o.it].rar*3+(IT[o.it].bag?6:0)+(o.price<IT[o.it].gold?1:0);if(v>bv){bv=v;bi=i;}}
     if(bi>=0){auto o=shop.offer[bi];if(gold>=o.price||sellFor(o.price)){gold-=o.price;own.push_back(o.it);m=missing();shop.offer.erase(shop.offer.begin()+bi);bought=true;}else shop.offer[bi].held=true;}if(bi>=0&&!bought)break;}
   if(m.empty())break;int c=freeR>0?0:rerollCost(rerollN+1);int cheap=99;for(auto&x:m)cheap=min(cheap,IT[x.first].gold);bool heldAny=false;for(auto&o:shop.offer)heldAny|=o.held;if(heldAny||gold<c+cheap)break;gold-=c;if(freeR>0)freeR--;else rerollN++;spentRerolls+=c;shop.roll(round,g,up,down);}
  for(auto&o:shop.offer)if(o.held&&!missing().count(o.it))o.held=false;craft();}
 void shopPhase2(){auto m=missing();for(size_t i=0;i<shop.offer.size();){auto o=shop.offer[i];auto f=m.find(o.it);if(f!=m.end()&&f->second>0&&gold>=o.price){gold-=o.price;own.push_back(o.it);m=missing();shop.offer.erase(shop.offer.begin()+i);}else i++;}craft();}
 void endRound(){round++;income();}
};
