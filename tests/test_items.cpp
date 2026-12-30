#include "../src/items.hpp"
vector<Item> IT;vector<array<Shape,4>>SH;Par PR;int bad=0,cnt=0;void ck(const char*n,double g,double e,double t){bool ok=fabs(g-e)<=t;bad+=!ok;cnt++;printf("%s %-62s got %.2f expected %.2f\n",ok?"PASS":"FAIL",n,g,e);}
int main(){loadItems("data/items.txt");mkShapes();Econ E;E.load("data/econ.txt");ck("income through round 15 is 174 gold",E.goldBy(15),174,0);
 int med=idOf("medium-bag"),leaf=idOf("dragonleaf");Build b;b.hero=1;b.v={{idOf("evergreen-arc"),0,0,0}};ck("crafted items cost their parts",E.cost(b)>0,1,0);
 ck("more rounds never need more luck",E.luck(b,15)<=E.luck(b,9),1,0);ck("bags are offered at the pity rate (~1.4+/round in total)",[&]{float s=0;for(int i:E.shop[1])if(IT[i].bag)s+=E.offers(1,i,10)/10;return s;}(),1.4,.25);(void)med;(void)leaf;
 {Itemizer I(E,6,budgetFor(E,9));Build x=[&]{Rng g(1);return I.seed(g);}();x.v.push_back({idOf("leviathan"),0,0,0});ck("a round-9 plan may not hinge on catching a Leviathan",I.within(x),0,0);}
 {Build v=parseBuild("4 head-chef-s-skewer+coconut+spice@0,0,0"),w=parseBuild("4 head-chef-s-skewer@0,0,0");ck("a variant costs what its plain item costs",E.cost(v),E.cost(w),0);Itemizer I(E,4,budgetFor(E,15));int odd=0;for(int i:I.pool)odd+=IT[i].k.find_first_of("#+")!=string::npos;ck("  and variants never enter the shopping pool",odd,0,0);}
 // every board the search visits obeys the rules
 Fight f;for(int h:{1,2,6})for(int r:{4,9,15}){Itemizer I(E,h,budgetFor(E,r));Rng g(h*100+r);Build c=I.seed(g),n;int ill=0,over=0,uq=0,ok=0;size_t mx=0;for(int i=0;i<1500;i++){if(!I.propose(n,c,g))continue;ok++;ill+=!whyIllegal(n).empty();over+=!I.within(n);int u=0;for(auto&p:n.v)u+=IT[p.it].rar==5;uq+=(r<9&&u)||u>1;c=n;mx=max(mx,n.v.size());}char q[99];snprintf(q,99,"%s round %d: %d boards, no broken rule (max %zu items)",HERO[h],r,ok,mx);ck(q,ill+over+uq,0,0);}
 printf("%d checks, %d FAILED\n",cnt,bad);return bad>0;}
