// Economy and progression rules (published unless marked). 
#include "../src/run.hpp"
vector<Item> IT;vector<array<Shape,4>>SH;Par PR;int bad=0,cnt=0;void ck(const char*n,double g,double e,double t){bool ok=fabs(g-e)<=t;bad+=!ok;cnt++;printf("%s %-64s got %.3f expected %.3f\n",ok?"PASS":"FAIL",n,g,e);}
int main(){loadItems("data/items.txt");mkShapes();Econ E;E.load("data/econ.txt");Rng g(9);
 {Shop s(E,1);int n[5]={},N=0,sale=0,big=0;for(int i=0;i<60000;i++){s.roll(10,g);for(auto&o:s.offer){n[IT[o.it].rar]++;N++;if(IT[o.it].gold>=2){big++;sale+=o.price<IT[o.it].gold;}}}ck("a shop offers 5 items",s.offer.size(),5,0);ck("round 10 commons 33%",100.*n[0]/N,33,1.);ck("round 10 rares 48%",100.*n[1]/N,48,1.);ck("round 10 mythics 3%",100.*n[4]/N,3,.4);ck("5% of items are on sale",100.*sale/big,5,.6);}
 {Shop s(E,1);int since=0,worst=0;for(int i=0;i<20000;i++){s.roll(1+i%15,g);for(auto&o:s.offer){if(IT[o.it].bag){since=0;}else worst=max(worst,++since);}}ck("never more than 10 offers without a bag",worst,10,0);}
 ck("a 9g item costs 5g on sale (50% off since 8.0, rounded up)",salePrice(9),5,0);ck("a 2g item can go on sale too",salePrice(2),1,0);
 for(auto p:vector<pair<int,int>>{{7,200},{8,240},{11,370},{14,530},{17,720},{21,1020},{22,1100}})ck(("round "+to_string(p.first)+" health (patch 8.0.0)").c_str(),(int)E.R.size()>=p.first?E.R[p.first-1].hp:0,p.second*1.5,0);
 for(auto p:vector<array<int,3>>{{9,1,435},{11,1,570},{21,1,1545},{22,3,1695}})ck(("round "+to_string(p[0])+" health with the hero level bonus, from a real fight").c_str(),E.R[p[0]-1].hp+15*p[1],p[2],1);ck("a 7g item sells for 4 (half, rounded up)",sellPrice(7),4,0);
 {int t=0;for(int k=1;k<=12;k++)t+=rerollCost(k);ck("12 rerolls cost 5x1 + 5x2 + 2x3 = 21",t,21,0);}
 {Run r(E,6,g);ck("round 1 starts with 12 gold",r.gold,12,0);ck("Morrow starts with 5 pieces",r.own.size(),5,0);r.buyDirect(idOf("iron-bar"));int before=r.gold;r.buyDirect(idOf("wooden-club"));ck("buying costs its price",before-r.gold,IT[idOf("wooden-club")].gold,0);
  r.want[idOf("cast-iron-anchor")]=1;r.craft();ck("no anchor yet: its Reef Knot is missing",r.has(idOf("cast-iron-anchor")),0,0);r.own.push_back(idOf("length-of-rope"));r.own.push_back(idOf("length-of-rope"));r.craft();ck("Oar + Club + Iron Bar + 2 Rope ends up a knotted Cast Iron Anchor",count(r.own.begin(),r.own.end(),idOf("cast-iron-anchor")),1,0);}
 {Run r(E,1,g);r.want.clear();r.craft();ck("nothing is crafted that the plan doesn't want",count(r.own.begin(),r.own.end(),idOf("ranger-s-satchel")),1,0);}
 {double L=0;for(int i=0;i<3000;i++){Run r(E,2,g);map<int,int>w;w[idOf("cinderstaff")]=1;r.want=w;for(int k=1;k<=4;k++){r.shopPhase();r.endRound();}L+=count(r.own.begin(),r.own.end(),idOf("cinderstaff"))>0;}printf("  (plan bot finds a Cinderstaff by round 4 in %.0f%% of runs)\n",100*L/3000);ck("a plan bot completes an easy craft most runs",L/3000>.5,1,0);}
 {Run r(E,2,g);int spent=0;for(int k=1;k<=15;k++){r.shopPhase();r.endRound();if(r.gold<0)spent=-1;}ck("gold never goes negative",spent,0,0);}
 printf("%d checks, %d FAILED\n",cnt,bad);return bad>0;}
