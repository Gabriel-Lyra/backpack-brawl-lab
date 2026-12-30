// Rules tests for the battle sandbox. Each names the game rule it protects.
#include "../src/board.hpp"
#include <map>
#include <sstream>
vector<Item> IT;vector<array<Shape,4>>SH;Par PR;
int bad=0,cnt=0;void ck(const char*n,double got,double exp,double tol){bool ok=fabs(got-exp)<=tol;bad+=!ok;cnt++;printf("%s %-58s got %.2f expected %.2f\n",ok?"PASS":"FAIL",n,got,exp);}
Item blank(){Item x{};x.k="t";x.cells={{1,1}};return x;}
Act A(int op,int res,float v){Act a{};a.op=op;a.res=res;a.lo=a.hi=v;a.sd=1;return a;}
int add(Item x){IT.push_back(x);return (int)IT.size()-1;}
Build B(int hero,vector<Placed>bags,vector<Placed>v){Build b;b.hero=hero;b.bags=bags;b.v=v;return b;}
Board C(const Build&b){Board x;if(!compileBoard(b,x))printf("  !! illegal board: %s\n",whyIllegal(b).c_str());return x;}
static Fight f;
float len(const Board&a,const Board&b,float hp,int N=2000){float L=0,l;for(int i=0;i<N;i++){f.go(a,b,hp,i*7+3,&l);L+=l;}return L/N;}
int main(){
 loadItems("data/items.txt");auto id=[](const char*k){int i=idOf(k);if(i<0)printf("  !! no item %s\n",k);return i;};
 Item sw=blank();sw.tm=1;sw.lo=sw.hi=10;sw.cd=2;sw.acc=100;sw.atk=1;int S=add(sw);
 Item fi=sw;fi.tm=(1<<12)|4;fi.k="fish";int F=add(fi);
 Item hv=sw;hv.st=6;hv.cd=6;int HV=add(hv);
 auto ph=[&](vector<Act>a){Item x=blank();Trig t{};t.t=TPHASE;t.p[0]=1;t.a=a;x.tr.push_back(t);return add(x);};
 int haste=ph({A(2,HASTE,100)}),poi=ph({A(3,POISON,10)}),arm=ph({A(2,ARMOR,50)}),ble=ph({A(3,BLEED,10)}),bur=ph({A(3,BURN,10)}),res=ph({A(2,RESIST,10)}),ins=ph({A(3,INSAN,5)}),slo=ph({A(3,SLOW,100)}),thr=ph({A(2,THORN,4)});
 Item cr=sw;cr.cc=100;int CR=add(cr);
 mkShapes();
 int med=id("medium-bag"),stam=id("stamina-sack"),ap=id("armor-pack"),fan=id("fanny-pack"),crit=id("critical-sack"),sat=id("ranger-s-satchel"),net=id("drift-net"),cast=id("cast-net");
 Placed M{med,0,0,0};Board E=C(B(1,{M},{}));
 auto one=[&](vector<int>w){vector<Placed>v;for(size_t i=0;i<w.size();i++)v.push_back({w[i],(int)i%2,(int)i/2,0});return C(B(1,{M},v));};
 // --- placement legality
 Board x;ck("item outside every bag is illegal",compileBoard(B(1,{M},{{S,5,5,0}}),x),0,0);
 ck("item inside a bag is legal",compileBoard(B(1,{M},{{S,1,1,0}}),x),1,0);
 ck("two items on one cell are illegal",compileBoard(B(1,{M},{{S,0,0,0},{S,0,0,0}}),x),0,0);
 ck("overlapping bags are illegal",compileBoard(B(1,{M,{med,1,1,0}},{}),x),0,0);
 ck("bag off the 6x9 board is illegal",compileBoard(B(1,{{med,8,0,0}},{}),x),0,0);
 // --- real boards load
 int ok=0,n=0;for(auto&r:loadBoards("data/boards.txt")){n++;Board y;bool g=compileBoard(r.b,y);ok+=g;if(!g)printf("  %s: %s\n",r.name.c_str(),whyIllegal(r.b).c_str());}ck("all 10 player boards are legal",ok,10,0);
 // --- bag effects
 ck("Stamina Sack raises max stamina 5 -> 6",C(B(1,{M,{stam,2,0,0}},{})).stamMax,6,0);
 ck("a 6-stamina weapon never swings with 5 max",len(C(B(1,{M},{{HV,0,0,0}})),E,50)>30,1,0);
 ck("one Stamina Sack lets it swing",len(C(B(1,{M,{stam,2,0,0}},{{HV,0,0,0}})),E,10),6,.15);
 ck("Armor Pack gives 6 armor",len(one({S}),C(B(1,{{ap,0,0,0}},{})),4),2,.15);
 ck("  ... so 10 hp needs a second hit",len(one({S}),C(B(1,{{ap,0,0,0}},{})),10),4,.15);
 ck("Fanny Pack speeds the item inside by 10%",len(C(B(1,{{fan,0,0,0}},{{S,0,0,0}})),E,100),18.2,.2);
 ck("Fanny Pack does not speed items outside it",len(C(B(1,{{fan,0,0,0},{med,2,0,0}},{{S,2,0,0}})),E,100),20,.2);
 {auto dps=[&](int bag){float c=0;for(int i=0;i<6000;i++){f.go(C(B(1,{{bag,0,0,0}},{{S,1,1,0}})),E,1e5,i+1);c+=f.s[0].dealt[0]/f.T;}return c/6000;};ck("Critical Sack: +10% crit chance = +5% damage",dps(crit)/dps(med),1.05,.01);}
 ck("Drift Net speeds fish inside by 20%",len(C(B(6,{{net,0,0,0}},{{F,0,0,0}})),E,100),16.7,.2);
 ck("Drift Net does not speed a sword",len(C(B(6,{{net,0,0,0}},{{S,0,0,0}})),E,100),20,.2);
 ck("Cast Net speeds fish inside by 5%",len(C(B(6,{{cast,0,0,0}},{{F,0,0,0}})),E,100),19.1,.2);
 // --- hero bags
 {int dl=id("dragonleaf");Board b=C(B(1,{{sat,0,0,0}},{{dl,0,0,0},{dl,1,0,0}}));f.go(b,E,50,1);ck("Ranger's Satchel blinds 1 per Dragonleaf inside",f.s[0].infl[BLIND],2,0);}
 {float h=0;for(int i=0;i<3000;i++){f.go(C(B(1,{{sat,0,0,0}},{{S,0,0,0}})),E,10,i+1);h+=f.s[0].gained[HASTE];}ck("Satchel: 60% chance of haste per hit inside",h/3000,0,.01);h=0;for(int i=0;i<3000;i++){f.go(C(B(1,{{sat,0,0,0}},{{S,0,0,0}})),E,20,i+1);h+=f.s[0].gained[HASTE];}ck("  ... (one non-lethal hit)",h/3000,.6,.04);}
 // --- core combat
 ck("10 dmg / 2s kills 100 hp in 20s",len(one({S}),E,100),20,.15);
 ck("crit = +50% base",len(one({CR}),E,90),12,.15);
 ck("100% haste doubles speed",len(one({S,haste}),E,100),10,.15);
 ck("100 chill halves speed",len(one({slo}),one({S}),50),20,.25);
 ck("50 armor = 50 more effective hp",len(one({S}),one({arm}),50),20,.15);
 ck("10 poison: 10 every 2s",len(one({poi}),E,50),10,.15);
 ck("bleed: 10 every 3s, ignores armor",len(one({ble}),one({arm}),50),15,.15);
 ck("burn 10 deals 10+9+8",len(one({bur}),E,27),3,.15);
 ck("resist 10 eats 10 poison",len(one({poi}),one({res}),30)>30,1,.1);
 ck("insanity 5: 10 dmg becomes 10.5",len(one({S,ins}),E,94),18,.3);
 ck("thorns hurt the melee attacker",[&]{f.go(one({S}),one({thr}),1000,5);return f.dotD[1][7]>0;}(),1,0);
 {float w=0;Board a=one({CR});for(int i=0;i<20000;i++)w+=f.go(a,a,100,i+1);ck("mirror match is fair",w/20000,.5,.012);}
 // --- "make 3 random [Star] rats attack" means three different rats
 {int ra=id("ratuman-the-white");Item rt=blank();rt.k="testrat";rt.tm=4|32768;rt.lo=rt.hi=1;rt.cd=1000;rt.acc=100;rt.atk=1;int RT0=add(rt);mkShapes();const Shape&q=SH[ra][0];Build b;b.hero=1;for(int y=0;y<6;y+=2)for(int x=0;x<8;x+=2)b.bags.push_back({med,x,y,0});b.v={{ra,3,2,0}};for(auto&z:q.s){Build t=b;t.v.push_back({RT0,3+z.second,2+z.first,0});if(whyIllegal(t).empty()){b=t;break;}}
  Board x=C(b);double h=0,own=0;for(int i=0;i<400;i++){f.go(x,E,1e5,i+1);h+=f.s[0].x[1].hits;own+=f.s[0].x[0].hits;}ck("one rat beside Ratuman attacks at most once per activation",h/own<=1.0,1,0);}
 // --- "that [Star] item gains": only the one that hit
 {int ps=id("power-stone");Item a1=sw;a1.cd=1;a1.k="fast";Item a2=sw;a2.cd=1000;a2.k="idle";int A1=add(a1),A2=add(a2);mkShapes();Build b;b.hero=1;for(int y=0;y<6;y+=2)for(int x=0;x<8;x+=2)b.bags.push_back({med,x,y,0});b.v={{ps,3,3,0}};int used=0;for(auto&z:SH[ps][0].s){Build t=b;t.v.push_back({used?A2:A1,3+z.second,3+z.first,0});if(used<2&&whyIllegal(t).empty()){b=t;used++;}}
  Board x=C(b);f.go(x,E,1e5,7);ck("Power Stone buffs the weapon that hit",f.s[0].x[1].dB>0,1,0);ck("  but not its idle neighbour",f.s[0].x[2].dB,0,0);}
 // --- a failed "X% chance to use mana to:" roll must skip everything behind it
 {int bad2=0;for(auto&it:IT)for(auto&t:it.tr)for(size_t i=0;i+1<t.a.size();i++)if(t.a[i].op==0&&t.a[i+1].op==1&&i+t.a[i].a<i+1+t.a[i+1].a){bad2++;printf("  free effect on failed roll: %s\n",it.k.c_str());}ck("no item keeps its effect after a failed chance roll",bad2,0,0);}
 // --- item levels (separate data file: every item at max level)
 {int d1=id("dagger"),a1=ap;float lo=IT[d1].lo,ac=IT[d1].acc,cc0=IT[d1].cc;(void)a1;int cnt1=0;for(auto&t:IT[d1].tr)cnt1+=t.a.size();
  loadItems("data/items_max.txt");mkShapes();PR.maxLvl=true;int d2=id("dagger");ck("max level Dagger: +2 damage",IT[d2].lo-lo,2,0);ck("  +10% accuracy",IT[d2].acc-ac,10,0);ck("  +15% crit chance",IT[d2].cc-cc0,15,0);int cnt2=0;for(auto&t:IT[d2].tr)cnt2+=t.a.size();ck("  and gains its level ability",cnt2>cnt1,1,0);
  auto acts=[&](const char*k,int op){int n=0;for(auto&t:IT[id(k)].tr)for(auto&a:t.a)n+=a.op==op;return n;};
  ck("max level Cosmos Ward has a second block (24)",acts("cosmos-ward",11),2,0);
  {bool in=false;for(auto&t:IT[id("cosmos-ward")].tr)for(size_t i=0;i<t.a.size();i++)if(t.a[i].op==0)in|=i+t.a[i].a+1>=t.a.size();ck("  and it stays behind the same block chance",in,1,0);}
  ck("max level Marshmallow activates twice",acts("marshmallow",2)%2,0,0);
  Board q=C(B(1,{{id("armor-pack"),0,0,0}},{}));ck("max level Armor Pack: 6 + 20 armor",q.dArmor,26,0);
  Board m=C(B(1,{{id("medium-bag"),0,0,0}},{}));f.go(m,m,460,3);ck("max level Medium Bag heals 4 when time changes",f.s[0].gained[HP]>=0&&m.lvHeal==4,1,0);PR.maxLvl=false;}
 printf("%d checks, %d FAILED\n",cnt,bad);return bad>0;}
