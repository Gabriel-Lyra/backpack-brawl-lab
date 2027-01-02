// Rules tests for the battle sandbox. Each names the game rule it protects.
#include "../src/league.hpp"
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
 // --- stamina: when several weapons wait, the one waiting longest goes first
 {Item w=sw;w.st=2;w.cd=2;w.k="wa";int a1=add(w);w.k="wb";int a2=add(w);w.k="wc";int a3=add(w);mkShapes();Board x=one({a1,a2,a3});double h[3]={};for(int i=0;i<200;i++){f.go(x,E,1e5,i+1);for(int k=0;k<3;k++)h[k]+=f.s[0].x[k].hits;}double lo=min(h[0],min(h[1],h[2])),hi=max(h[0],max(h[1],h[2]));ck("three equal weapons short on stamina hit equally often",lo/hi,1,.12);}
 // --- fatigue, from three real fights: 2 damage after one tick, 8 after three, 32 after seven, the same at 711 and 948 max health
 {auto fat=[&](float hp,int n){float d=0;for(int k=0;k<n;k++)d+=fatigueHit(hp,k);return d;};ck("fatigue after 1 tick (Crow vs David, 30.8s)",fat(706,1),2,.4);ck("fatigue after 3 ticks (Crow vs OldenGloss96, 32.6s)",fat(908,3),8,.6);ck("fatigue after 7 ticks at 711 max health (Crow vs maks1828, 36.7s)",fat(711,7),32,1.5);ck("  and at 948",fat(948,7),32,1.5);}
 // --- boons
 {auto B2=[&](const char*k,float v){Build b=B(1,{M},{{S,0,0,0}});b.boons.push_back({k,v});return C(b);};Board fs=B2("folded-steel",246);f.go(fs,E,50,1);ck("Folded Steel grants its armor at Dawn",f.s[0].gained[ARMOR],246,0);
  Board en=B2("enhanced-endurance",.25f);f.go(en,E,1e5,1);ck("Enhanced Endurance raises stamina recovery",f.s[0].srec,1.25,.001);
  Board ke=B2("keen-edges",20);f.go(ke,E,1e5,1);ck("Keen Edges adds crit damage at 10, 20 and 30s",f.s[0].x[0].cdB,60,0);}
 {Build b=parseBuild("6 medium-bag@0,0,0 dagger@0,0,0 boon:folded-steel=30");ck("boons are read from the board text",b.boons.size(),1,0);ck("  and written back",ser(b).find("boon:folded-steel=30")!=string::npos,1,0);}
 // --- Poison Apple slows the pet that hits; Fur Boots protect their neighbours from chill
 {Item pt=sw;pt.tm=4;pt.st=0;pt.k="pet";int PT=add(pt);mkShapes();auto hits=[&](int atk,vector<int>def){double h=0;Board a=one({atk}),d=one(def);for(int i=0;i<150;i++){f.go(a,d,300,i+1);h+=f.s[0].x[0].hits/f.T;}return h/150;};int pa=id("poison-apple");ck("Poison Apple slows an attacking pet",hits(PT,{pa})<.85*hits(PT,{}),1,0);ck("  but not a sword",hits(S,{pa})/hits(S,{}),1,.02);}
 {int fb=id("fur-boots");const Shape&q=SH[fb][0];Build b;b.hero=1;for(int y=0;y<6;y+=2)for(int x=0;x<8;x+=2)b.bags.push_back({med,x,y,0});b.v={{fb,3,2,0}};for(auto&z:q.s){Build t=b;t.v.push_back({S,3+z.second,2+z.first,0});if(whyIllegal(t).empty()){b=t;break;}}Board near=C(b);b.v[1].x=0;b.v[1].y=5;Board far=C(b);Board chill=one({slo});double n=0,r=0;for(int i=0;i<100;i++){f.go(near,chill,1e5,i+1);n+=f.s[0].x[1].hits;f.go(far,chill,1e5,i+1);r+=f.s[0].x[1].hits;}ck("Fur Boots: the item beside them ignores chill",n/r>1.6,1,0);}
 // --- what an item absorbed is part of the board text
 {Board x=C(parseBuild("4 medium-bag@0,0,0 medium-bag@0,2,0 head-chef-s-skewer+coconut+coconut+coconut@0,0,0"));float a=0,b2=0;for(int i=0;i<300;i++){f.go(x,E,1e5,i+1);a+=f.s[0].gained[ARMOR];b2+=f.s[0].infl[BURN];}ck("a Skewer that absorbed coconuts gives armor",a>0,1,0);ck("  and no longer the default sausages' burn (only random debuffs)",b2/300<1,1,0);
  ck("absorbed food survives a round trip",ser(parseBuild("4 medium-bag@0,0,0 medium-bag@0,2,0 head-chef-s-skewer+coconut+spice@0,0,0")).find("skewer+coconut+spice@")!=string::npos,1,0);}
 // --- item levels (separate data file: every item at max level)
 {int d1=id("dagger"),a1=ap;float lo=IT[d1].lo,ac=IT[d1].acc,cc0=IT[d1].cc;(void)a1;int cnt1=0;for(auto&t:IT[d1].tr)cnt1+=t.a.size();
  loadItems("data/items_max.txt");mkShapes();PR.lvl=1;int d2=id("dagger");ck("max level Dagger: +2 damage",IT[d2].lo-lo,2,0);ck("  +10% accuracy",IT[d2].acc-ac,10,0);ck("  +15% crit chance",IT[d2].cc-cc0,15,0);int cnt2=0;for(auto&t:IT[d2].tr)cnt2+=t.a.size();ck("  and gains its level ability",cnt2>cnt1,1,0);
  auto acts=[&](const char*k,int op){int n=0;for(auto&t:IT[id(k)].tr)for(auto&a:t.a)n+=a.op==op;return n;};
  ck("max level Cosmos Ward has a second block (24)",acts("cosmos-ward",11),2,0);
  {bool in=false;for(auto&t:IT[id("cosmos-ward")].tr)for(size_t i=0;i<t.a.size();i++)if(t.a[i].op==0)in|=i+t.a[i].a+1>=t.a.size();ck("  and it stays behind the same block chance",in,1,0);}
  ck("max level Marshmallow activates twice",acts("marshmallow",2)%2,0,0);
  Board q=C(B(1,{{id("armor-pack"),0,0,0}},{}));ck("max level Armor Pack: 6 + 20 armor",q.dArmor,26,0);
  Board m=C(B(1,{{id("medium-bag"),0,0,0}},{}));f.go(m,m,460,3);ck("max level Medium Bag heals 4 when time changes",f.s[0].gained[HP]>=0&&m.lvHeal==4,1,0); PR.lvl=0;
  loadItems("data/items_mid.txt");mkShapes();float md=IT[id("dagger")].cc;ck("mid level Dagger: half of the +15% crit",md-cc0,7.5,.01);bool pr=false;for(auto&t:IT[id("platemail")].tr)for(auto&a:t.a)pr|=a.op==2&&a.res==ARMOR&&a.lo>20&&a.lo<30;ck("mid level Platemail: 25 armor per star at Dawn, not 48",pr,1,0);}
 // --- each board can have its own item level
 {loadAllLevels("data/");mkShapes();PR.lvl=0;Build a=parseBuild("1 medium-bag@0,0,0 armor-pack@0,2,0 dagger@0,0,0 level:max"),b=parseBuild("1 medium-bag@0,0,0 armor-pack@0,2,0 dagger@0,0,0");Board x=C(a),y=C(b);ck("a max-level board and a level 1 board can meet: dagger",IT[x.c[0].it].lo-IT[y.c[0].it].lo,2,0);ck("  and their bags",x.dArmor-y.dArmor,20,0);ck("level survives a round trip",ser(a).find("level:max")!=string::npos&&ser(a).find("#")==string::npos,1,0);}
 // --- hero levels (wiki table): health at 2, 11, 19; recovery at 3, 8, 13; armor at 4, 12, 18; stamina at 7, 14
 {auto H=[&](const char*l){return C(parseBuild(string("6 medium-bag@0,0,0 stamina-sack@0,2,0 hero-level:")+l));};Board x=H("4"),y=H("11"),z=H("20");
  ck("hero level 4 starts with 10 armor (Crow)",x.dArmor,10,0);ck("  and no extra stamina",x.stamMax,6,0);ck("hero level 11 has +0.5 max stamina (OldenGloss96)",y.stamMax,6.5,0);ck("hero level 20 starts with 30 armor (G.A.D)",z.dArmor,30,0);ck("  and +1 max stamina",z.stamMax,7,0);
  f.go(z,E,500,1);ck("  and +45 max health (3 x 10, times 1.5)",f.s[0].r[MHP],545,.01);ck("  and +0.15 stamina a second",f.s[0].srec,1.15,.001);
  ck("hero level survives a round trip",ser(parseBuild("6 medium-bag@0,0,0 hero-level:11")).find("hero-level:11")!=string::npos,1,0);}
 // --- item levels 1 to 20, from the real fight: Armor Pack gave 14 at level 8 and 21 at level 15
 {Board x=C(parseBuild("6 armor-pack@0,0,0 dagger@0,0,0 level:8")),y=C(parseBuild("6 armor-pack@0,0,0 dagger@0,0,0 level:15")),m=C(parseBuild("6 armor-pack@0,0,0 dagger@0,0,0 level:max")),one1=C(parseBuild("6 armor-pack@0,0,0 dagger@0,0,0"));
  ck("level 8 Armor Pack gives 14 armor",x.dArmor,14,.01);ck("level 15 Armor Pack gives 21 armor",y.dArmor,21,.01);ck("level 8 Dagger has 40% of the +15% crit",IT[x.c[0].it].cc-IT[one1.c[0].it].cc,6,.01);
  Board t=C(parseBuild("6 armor-pack@0,0,0 dagger@0,0,0 level:20"));ck("level 20 is the max level",IT[t.c[0].it].cc-IT[m.c[0].it].cc,0,.001);
  ck("a numbered level survives a round trip",ser(parseBuild("6 armor-pack@0,0,0 dagger@0,0,0 level:8")).find("level:8")!=string::npos&&ser(parseBuild("6 armor-pack@0,0,0 dagger@0,0,0 level:8")).find("dagger@")!=string::npos,1,0);}
 // --- a board can carry its own starting health; invulnerability counts as blocked, as in the game's statistics
 {Board x=C(parseBuild("6 medium-bag@0,0,0 health:900"));f.go(x,E,500,1);ck("a board's own health wins over the round's",f.s[0].r[MHP],900,.01);ck("  the other side keeps the round's",f.s[1].r[MHP],500,.01);
  Board k=C(parseBuild("6 medium-bag@0,0,0 ethereal-cloak@0,0,0"));double b0=0;for(int i=0;i<50;i++){f.go(C(parseBuild("6 medium-bag@0,0,0 dagger@0,0,0")),k,1e5,i+1);b0+=f.st[1].blocked;}ck("Ethereal Cloak's invulnerability counts as blocked damage",b0>0,1,0);}
 // --- from the two real fights: mana is a buff, insanity is a debuff like the others
 {int spd=id("medium-bag");(void)spd;auto src=[&](int op,int res,float v,const char*k){Item x=blank();x.cd=1;x.k=k;Trig t{};t.t=1;t.p[0]=1;t.a={A(op,res,v)};x.tr={t};int i=add(x);mkShapes();Build b;b.hero=6;b.bags={{id("medium-bag"),0,0,0}};b.v={{i,0,0,0}};return C(b);};
  Board bf=src(2,BUFF,7,"bf"),db=src(3,DEBUFF,7,"db"),cl=src(6,DEBUFF,40,"cl"),in=src(3,INSAN,5,"in");double m=0,o=0,n=0,l=0;
  for(int i=0;i<60;i++){f.go(bf,E,1e6,i+1);m+=f.s[0].gained[MANA];o+=f.s[0].gained[HASTE];}ck("random buffs include mana, as often as haste",m/o,1,.05);
  m=o=0;for(int i=0;i<60;i++){f.go(db,E,1e6,i+1);m+=f.s[0].infl[INSAN];o+=f.s[0].infl[CURSE];}ck("random debuffs include insanity, as often as curse",m/o,1,.05);
  for(int i=0;i<20;i++){f.go(in,cl,1e6,i+1);n+=f.s[1].r[INSAN];f.go(in,E,1e6,i+1);l+=f.s[1].r[INSAN];}ck("cleansing removes insanity",n<.1*l,1,0);}
 // --- rarer cards usually have a lower level: level:8/3 = level 8, but 3 for Legendary and above
 {Build b=parseBuild("6 armor-pack@0,0,0 armor-pack@0,2,0 dagger@0,0,0 cleansing-crown@0,2,0 level:8/3");ck("level:8/3 puts a Rare at 8",IT[b.v[0].it].k=="dagger#8",1,0);ck("  and a Mythic at 3",IT[b.v[1].it].k=="cleansing-crown#3",1,0);ck("  whatever the order in the text",IT[parseBuild("6 armor-pack@0,0,0 level:8/3 cleansing-crown@0,0,0").v[0].it].k=="cleansing-crown#3",1,0);ck("  and survives a round trip",ser(b).find("level:8/3")!=string::npos,1,0);ck("  bags use the first number",C(b).dArmor,28,.01);}
 {auto gate=[&](const char*l){Build b=parseBuild(string("6 medium-bag@0,0,0 cleansing-crown@0,0,0 level:")+l);float g=0;for(auto&t:IT[b.v[0].it].tr)for(auto&x:t.a)if(x.op==0)g=x.lo;return g;};
  ck("level 2 Cleansing Crown: about 10% chance of its bonus",gate("2"),12,4);ck("  level 8: about 40%",gate("8"),42,4);ck("  level 15: about 75%",gate("15"),76,4);
  size_t n0=IT.size();int un=0,seen=0;vector<string>K;for(size_t i=0;i<n0;i++)if(IT[i].k.size()>4&&IT[i].k.substr(IT[i].k.size()-4)=="#mid")K.push_back(IT[i].k.substr(0,IT[i].k.size()-4));for(auto&k:K){seen++;un+=!alignLevels(IT[idOf(k+"#mid")],IT[idOf(k+"#max")]);}ck("every item's level steps line up",un,0,0);ck("  all items looked at",seen>500,1,0);}
 {Board k=C(parseBuild("6 medium-bag@0,0,0 ethereal-cloak@0,0,0 level:max")),e=C(parseBuild("6 medium-bag@0,0,0"));float len;f.go(k,e,30,1,&len);ck("invulnerability at nightfall also stops fatigue (OldenGloss96 took 3, not 8)",f.s[0].r[HP]>f.s[1].r[HP],1,0);}
 // --- from the fight against Big_John (Ronan)
 {loadAllLevels("data/");mkShapes();Board pr=C(parseBuild("5 medium-bag@0,0,0 prickly-potion@0,0,0")),be=C(parseBuild("5 medium-bag@0,0,0 medium-bag@0,2,0 prickly-potion@0,0,0 vanguard-belt@0,1,0")),da=C(parseBuild("6 medium-bag@0,0,0 dagger@0,0,0 dagger@0,1,0 level:max boon:keen-edges=100"));float m=0,q=0;for(int i=0;i<40;i++){f.go(pr,da,3000,i+1);m=max(m,f.s[0].gained[ARMOR]);f.go(be,da,3000,i+1);q=max(q,f.s[0].gained[ARMOR]);}
  ck("Prickly Potion gives its 15 armor once, not on every critical hit",m,15,.01);ck("  Vanguard Belt adds one use: 28 + 2 x (15 + 22)",q,28+2*37,.01);
  Item poison=blank();poison.k="p30";Trig t{};t.t=0;t.p[0]=1;t.a={A(3,POISON,30)};poison.tr={t};int pi=add(poison);Item half=blank();half.k="half";t.a={A(16,0,50)};half.tr={t};int hi=add(half);mkShapes();auto one=[&](int it){Build b;b.hero=6;b.bags={{id("medium-bag"),0,0,0}};b.v={{it,0,0,0}};return C(b);};float l1,l2;f.go(one(half.k==""?0:hi),one(pi),300,3,&l1);f.go(E,one(pi),300,3,&l2);ck("reduced damage taken does not weaken poison",l1,l2,.01);
  // health stolen every second, with and without 50% less damage taken: the victim falls just as fast. A plain hit is halved
  auto tick=[&](int op,int res){Item z=blank();z.k="z"+to_string(op);z.cd=1;Trig e{};e.t=1;e.p[0]=1;e.a={A(op,res,20)};z.tr={e};return add(z);};int st=tick(5,HP),pl=tick(8,HP);mkShapes();f.go(one(hi),one(st),300,3,&l1);f.go(E,one(st),300,3,&l2);ck("reduced damage taken does not weaken stolen health",l1,l2,.01);f.go(one(hi),one(pl),300,3,&l1);f.go(E,one(pl),300,3,&l2);ck("  but it does weaken plain damage",l1>l2*1.5,1,0);
  double b0=0;for(int i=0;i<30;i++){f.go(one(hi),da,1e5,i+1);b0+=f.st[0].blocked;}ck("damage taken off by armor pieces counts as blocked",b0>0,1,0);}
 // --- trigger loops (Gaebel's Dorf board: 8163 armor left after 49.8 s)
 {loadAllLevels("data/");mkShapes();auto G=[&](const char*x,int res,int n=200){Board b=C(parseBuild(x)),e=C(parseBuild("6 medium-bag@0,0,0"));double v=0;for(int i=0;i<n;i++){f.go(b,e,1e6,i+1);v+=f.s[0].gained[res];}return v/n;};
  const string bags="6 medium-bag@0,0,0 medium-bag@0,2,0 medium-bag@0,4,0 medium-bag@2,0,0 medium-bag@2,2,0 medium-bag@2,4,0 ";
  // boots at the left end of bar 1, bar 2 at its right end: the bars star each other. Bar 2 can only ever gain armor if bar 1's trigger is an activation
  double one=G((bags+"leather-boots@2,0,0 adamantite-bar@3,2,0").c_str(),ARMOR),two=G((bags+"leather-boots@2,0,0 adamantite-bar@3,2,0 adamantite-bar@3,4,0").c_str(),ARMOR);
  ck("two bars that star each other loop: 1.25 / (1 - 1/16) of one bar",(two-one)/(one-20),.333,.08);
  double ring=G((bags+"leather-boots@2,0,0 adamantite-bar@3,2,0 fortress-ring@3,4,0").c_str(),ARMOR);ck("Fortress Ring fires per 30 armor and sets the bar off again",ring>one*1.1,1,0);
  ck("no activation, no loop",G((bags+"adamantite-bar@3,2,0 adamantite-bar@3,4,0").c_str(),ARMOR),0,0);}
 // --- cleansing takes a random stack: with 90 burn-like and 10 others, 9 in 10 cleanses hit the tall pile
 {Board e0=C(parseBuild("6 medium-bag@0,0,0"));f.go(e0,e0,1e6,5);f.over=false;double a=0,n=4000;for(int i=0;i<n;i++){f.s[0].r[SLOW]=90;f.s[0].r[POISON]=10;for(int r=POISON;r<=INSAN;r++)if(r!=SLOW&&r!=POISON)f.s[0].r[r]=0;f.removeRand(0,POISON,INSAN,1);a+=f.s[0].r[SLOW]<90;}ck("cleanse 1 debuff takes from the tall pile 90% of the time",a/n,.9,.02);}
 // --- Zahir
 {auto G=[&](const char*x){Board b=C(parseBuild(x)),e=C(parseBuild("6 medium-bag@0,0,0"));f.go(b,e,1e6,1);return array<float,3>{f.phT[1],f.phT[2],f.phT[3]};};const string m="11 medium-bag@0,0,0 medium-bag@0,2,0 medium-bag@2,0,0 medium-bag@2,2,0 ";
  auto a=G((m+"instant-eternity@1,1,0 leather-cloak@0,2,0").c_str());Board b=C(parseBuild(m+"instant-eternity@1,1,0 leather-cloak@0,2,0"));int n=b.c[0].nl;ck("Instant Eternity: an armor on its star ends dawn 1.5 s sooner",a[0],10-1.5*n,.01);ck("  and day another 1.5 s",a[1],20-3*n,.01);ck("  night keeps its distance",a[2],30-3*n,.01);
  a=G(m.c_str());ck("without it the clock is 10, 20, 30",a[0]+a[1]+a[2],60,0);
  auto I=[&](const char*x,int res){Board q=C(parseBuild(x)),e=C(parseBuild("6 medium-bag@0,0,0"));double v=0;for(int i=0;i<200;i++){f.go(q,e,1e6,i+1);v+=f.s[0].infl[res]/f.st[0].hits;}return v/200;};ck("Moon Scarab poisons only at dusk and night",I((m+"moon-scarab@0,0,0").c_str(),POISON)<4&&I((m+"moon-scarab@0,0,0").c_str(),POISON)>2,1,0);}
 // --- Tink
 {auto G=[&](const char*x,int res,float hp,bool dealt=false,int n=400){Board b=C(parseBuild(x)),e=C(parseBuild("6 medium-bag@0,0,0"));double v=0;for(int i=0;i<n;i++){f.go(b,e,hp,i+1);v+=dealt?f.s[0].infl[res]:f.s[0].gained[res];}return v/n;};
  const string m="10 medium-bag@0,0,0 medium-bag@0,2,0 medium-bag@2,0,0 medium-bag@2,2,0 ";
  ck("a Boomer burns 17 after 12 seconds, once",G((m+"boomer@0,0,0").c_str(),BURN,1e6,true),17,0);ck("an Ice Age Boomer burns 19",G((m+"ice-age-boomer@0,0,0").c_str(),BURN,1e6,true),19,0);ck("  and chills 25",G((m+"ice-age-boomer@0,0,0").c_str(),SLOW,1e6,true),25,0);
  ck("Barbed Spring: 2 thorns per starred accessory",G((m+"barbed-spring@1,1,0 scrap-metal@0,1,0 scrap-metal@1,0,0").c_str(),THORN,1e6),4,0);
  {Item z=blank();z.k="mana9";Trig e{};e.t=TEVERY;e.p[0]=1;e.a={A(2,MANA,8),A(1,MANA,8)};z.cd=1;z.tr={e};int k=add(z);mkShapes();Build b=parseBuild(m+"mana-recycler@2,2,0");b.v[0].it=itemFor("mana-recycler","");Item r=IT[b.v[0].it];r.atk=0;r.cd=0;r.k="still-recycler";b.v[0].it=add(r);mkShapes();b.v.push_back({k,0,0,0});Board q=C(b),e0=C(parseBuild("6 medium-bag@0,0,0"));Item h=blank();f.go(q,e0,1e6,3);
   int t=(int)f.T,s=0,need=8,acc=0;for(int i=1;i<=t;i++){acc+=8;while(acc>=need){acc-=need;need++;s++;}}ck("Mana Recycler: every 8 mana used, one more each time",f.s[0].gained[EMP],s,1);}
  // Veiled Sporecap Cape: 30 a starred Fungus, and 16 more for every shop it has been worn. Real fight: 4 starred, 11 shops, 2278 max health
  ck("Cape after 11 shops: 206 per starred Fungus",G((m+"veiled-sporecap-cape*11@1,1,0 spore@1,0,0").c_str(),MHP,1e6)-G((m+"veiled-sporecap-cape*11@1,1,0").c_str(),MHP,1e6),[&]{Board b=C(parseBuild(m+"veiled-sporecap-cape*11@1,1,0 spore@1,0,0"));return 206.*b.c[0].nl;}(),0);
  {Build b=parseBuild(m+"veiled-sporecap-cape*11@1,1,0 level:8/3");ck("  the number survives a change of level",baseName(IT[b.v[0].it].k)=="veiled-sporecap-cape*11",1,0);}}
 printf("%d checks, %d FAILED\n",cnt,bad);return bad>0;}
