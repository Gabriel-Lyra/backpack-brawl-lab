// Final between plans from several searches: score all, pair the best openings with the best end boards and with real players' boards, confirm the top on fresh runs.
// usage: final <hero> <pooled plans file> [out file]
#include "../src/league.hpp"
#include <set>
vector<Item> IT;vector<array<Shape,4>>SH;Par PR;
int main(int c,char**v){int hero=atoi(v[1]);loadItems("data/items.txt");mkShapes();Econ E;E.load("data/econ.txt");for(size_t a=0;a<IT.size();a++)for(size_t b=0;b<IT.size();b++)useful(a,b);League L(E);
 struct Ev{Plan p;float w=0,won=0,s[3]={};float early()const{return s[0]*4+s[1]*5;}};
 auto eval=[&](vector<Ev>&P,int n,int seed){par(P.size(),[&](int i,Fight&f){float w=0,won=0,s[3]={},m[3]={};for(int r=0;r<n;r++){Rng g(seed+r*7919);auto o=L.play(f,P[i].p,g);w+=o.wins;won+=o.wins>=15;for(size_t q=0;q<o.w.size();q++){s[stageOf(q+1)]+=o.w[q];m[stageOf(q+1)]++;}}P[i].w=w/n;P[i].won=won/n;for(int k=0;k<3;k++)P[i].s[k]=m[k]?s[k]/m[k]:0;});sort(P.begin(),P.end(),[](auto&a,auto&b){return a.w>b.w;});};
 auto plain=[&](Build b){b.lvl=b.lvl2=-1;b.hl=0;b.hp=0;b.boons.clear();for(auto*q:{&b.bags,&b.v})for(auto&p:*q)p.it=idOf(IT[p.it].k.substr(0,IT[p.it].k.find_first_of("#+")));return b;};
 vector<Ev>P;ifstream f(v[2]);string l;while(getline(f,l)){istringstream q(l);string t;vector<string>p;while(getline(q,t,'|'))p.push_back(t);if(p.size()<9)continue;Ev e;e.p={p[0],hero,{parseBuild(p[6]),parseBuild(p[7]),parseBuild(p[8])}};P.push_back(e);}
 L.makeGhosts(900,4242);eval(P,150,1);printf("%s: %zu plans\n",HERO[hero],P.size());for(size_t i=0;i<6;i++)printf("  %-28s %.2f\n",P[i].p.name.c_str(),P[i].w);
 auto O=P;sort(O.begin(),O.end(),[](auto&a,auto&b){return a.early()>b.early();});vector<Ev>open;set<string>so;for(auto&e:O){string k=ser(e.p.b[1]);if(so.insert(k).second)open.push_back(e);if(open.size()==3)break;}
 vector<pair<string,Build>>end;set<string>se;for(auto&e:P){string k=ser(e.p.b[2]);if(se.insert(k).second)end.push_back({e.p.name,e.p.b[2]});if(end.size()==5)break;}
 for(auto&r:loadBoards("data/fights.txt"))if(r.b.hero==hero)end.push_back({"player:"+r.name,plain(r.b)});
 vector<Ev>X;for(auto&o:open)for(auto&n:end){Ev e;e.p={o.p.name+">"+n.first,hero,{o.p.b[0],o.p.b[1],n.second}};X.push_back(e);}eval(X,150,1);for(auto&e:P)X.push_back(e);sort(X.begin(),X.end(),[](auto&a,auto&b){return a.w>b.w;});if(X.size()>9)X.resize(9);
 L.makeGhosts(900,99991);eval(X,500,50000000);string fn=c>3?v[3]:"data/plans_"+to_string(hero)+".txt";ofstream o(fn);
 for(auto&e:X){printf("FINAL %-46s wins %.2f  15-win runs %.0f%%  r1-4 %.0f r5-9 %.0f r10+ %.0f  end %dg:",e.p.name.c_str(),e.w,100*e.won,100*e.s[0],100*e.s[1],100*e.s[2],E.cost(e.p.b[2]));for(auto&p:e.p.b[2].v)printf(" %s",IT[p.it].k.c_str());puts("");o<<e.p.name<<"|"<<e.w<<"|"<<e.won<<"|"<<e.s[0]<<"|"<<e.s[1]<<"|"<<e.s[2];for(int k=0;k<3;k++)o<<"|"<<ser(e.p.b[k]);o<<"\n";}}
