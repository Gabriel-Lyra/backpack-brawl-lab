// The comparison module, on boards whose strong and weak points are known by construction.
#include "../src/profile.hpp"
#include "../src/league.hpp"
vector<Item> IT;vector<array<Shape,4>>SH;Par PR;int bad=0,n=0;
void ok(bool c,const string&s){n++;if(!c)bad++;printf("%s %s\n",c?"ok  ":"FAIL",s.c_str());}
string d(float x){char b[24];sprintf(b,"%.2f",x);return b;}
// a board of one invisible item per entry: {probe kind, amount}
Board made(vector<pair<int,float>>v){static int id=0;Board b;compileBoard(parseBuild("6 medium-bag@0,0,0"),b);for(auto&z:v){Probe p{"",("x"),false,z.first};string*s=new string("t"+to_string(id++));p.id=s->c_str();arm(p,z.second);b=with(b,p.it);}return b;}
int main(){loadAllLevels("data/");mkShapes();useful(0,0);static Fight f;const float hp=1000;
 Board hit10=made({{1,40}}),hit20=made({{1,80}}),poi=made({{3,6}}),burn=made({{4,12}}),arm1=made({{1,40},{7,40}}),heal=made({{1,40},{8,40}}),plain=made({{1,40}}); // about 40 damage a second, like a round 15 board
 // edge
 {float a=edge(f,hit20,hit10,hp,40),b=edge(f,hit10,hit20,hp,40),c=edge(f,hit10,hit10,hp,60);ok(fabsf(c)<.12f,"a board is even with itself: "+d(c));ok(fabsf(a-1)<.15f,"twice the damage is worth twice the health (edge 1): "+d(a));ok(fabsf(a+b)<.15f,"and the other side sees the opposite: "+d(b));}
 // traits
 {vector<Board>O{plain,arm1};Traits t=traitsOf(f,poi,O,{},hp,6),h=traitsOf(f,heal,O,{},hp,6),a=traitsOf(f,arm1,O,{},hp,6);ok(t.v[T_POISON]>.95f,"a poison board's damage is poison: "+d(t.v[T_POISON]));ok(h.v[T_HEAL]>5,"a healing board heals: "+d(h.v[T_HEAL])+" a second");ok(a.v[T_ARMOR]>5&&t.v[T_ARMOR]<1,"an armor board gains armor, the poison board none");
  Traits h2=traitsOf(f,heal,O,{},hp,6);ok(fabsf(h2.v[T_HEAL]-h.v[T_HEAL])<.01f,"counters start from zero in every fight");}
 // probes: same dose, different builds
 {auto P=newProbes();auto id=[&](const char*k)->Probe&{for(auto&p:P)if(string(k)==p.id)return p;return P[0];};auto run=[&](const Board&b,const char*k,float amt){Probe&p=id(k);arm(p,amt);vector<Board>O{hit10,plain,heal,burn};vector<float>e;for(auto&o:O)e.push_back(edge(f,b,o,hp,20));return probe(f,b,O,e,p,hp,60);};
  float ha=run(heal,"curse",4),hb=run(plain,"curse",4);ok(ha<hb-10,"curse hurts a healer more than a build without healing: "+d(ha)+" vs "+d(hb));
  float ca=run(poi,"cleanse",4),cb=run(plain,"cleanse",4);ok(ca<cb-15,"an opponent that cleanses hurts poison, not hits: "+d(ca)+" vs "+d(cb));
  float aa=run(plain,"armor",24),ab=run(made({{5,14}}),"armor",24);ok(aa<ab-10,"armor hurts hits more than bleed, which ignores armor: "+d(aa)+" vs "+d(ab));
  Board buff=made({{1,20},{15,4}});float sa=run(buff,"strip",4),sb=run(plain,"strip",4);ok(sa<sb-10,"removing buffs hurts a buff build only: "+d(sa)+" vs "+d(sb));
  float g=run(plain,"g-armor",24);ok(g>10,"a gift helps: "+d(g));float z=run(plain,"poison",0);ok(fabsf(z)<4,"a dose of nothing changes nothing: "+d(z));}
 // a small pool with two families: hits and poison, where armor boards resist hits
 {Pool P;P.round=15;P.hp=hp;P.p=newProbes();for(auto&p:P.p)arm(p,2);auto add=[&](string k,Board b){Member m;m.name=k;m.b=b;m.hero=6;P.m.push_back(m);};for(int i=0;i<6;i++){add("h"+to_string(i),made({{1,35.f+3*i}}));add("p"+to_string(i),made({{3,5+.4f*i}}));add("a"+to_string(i),made({{1,28.f+3*i},{7,40.f+3*i}}));}
  int N=P.m.size();vector<vector<float>>E(N,vector<float>(N,0));for(int i=0;i<N;i++)for(int j=i+1;j<N;j++){E[i][j]=edge(f,P.m[i].b,P.m[j].b,hp,6);E[j][i]=-E[i][j];}for(int i=0;i<N;i++){for(float x:E[i])P.m[i].rating+=x/N;P.m[i].t=traitsOf(f,P.m[i].b,P.foes(),E[i],hp,1);}P.cuts();
  int po=0,ta=0;for(auto&m:P.m){po+=m.name[0]=='p'&&(m.kinds>>2&1);ta+=m.name[0]=='a'&&(m.kinds>>6&1);}ok(po==6,"every poison board is recognised as poison: "+to_string(po));ok(ta>=5,"armor boards are recognised as tanks: "+to_string(ta));
  auto vs=[&](const Board&b,int k){Profile r=profile(f,P,b,6,2,6);for(auto&m:r.kindsVs)if(m.kind==k)return m.v;return -9.f;};float a=vs(made({{5,14}}),6),b=vs(plain,6);ok(a>.15f&&b<a-.2f,"bleed ignores armor, so it is good against tanks for its strength, and hits are not: "+d(a)+" vs "+d(b));
  Profile s=profile(f,P,hit20,6,2,6),w=profile(f,P,made({{1,15}}),6,2,6);ok(s.rating>w.rating+1,"a stronger board rates higher: "+d(s.rating)+" vs "+d(w.rating));
  stringstream io(P.save());Pool Q;/* synthetic boards have no text, so only the head survives */ok(Q.load(io)&&Q.round==15&&fabsf(Q.p[3].amt-2)<.01f,"a pool survives saving");}
 {vector<Probe>P=newProbes();for(auto&p:P)p.mean=p.gift?15:-15;vector<float>x;for(auto&p:P)x.push_back(p.gift?5:-4);x[2]=-9;auto c=centred(P,x);ok(fabsf(c[2]+5)<.01f&&fabsf(c[3])<.01f&&fabsf(c[15])<.01f,"a strong build that shrugs at everything still shows where it is weakest: "+d(c[2]));}
 printf("%d checks, %d FAILED\n",n,bad);return bad>0;}
