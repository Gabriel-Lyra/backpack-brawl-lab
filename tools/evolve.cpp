// Self-play: each hero's best boards become the field the next generation has to beat.
#include "../src/items.hpp"
#include <chrono>
vector<Item> IT;vector<array<Shape,4>>SH;Par PR;
int main(int c,char**v){int round=atoi(v[1]),gens=atoi(v[2]),chains=atoi(v[3]),iters=atoi(v[4]);string lv=getenv("LVL")?getenv("LVL"):"";bool mx=!lv.empty();PR.lvl=lv=="max"?1:lv=="mid"?.5f:0;loadItems((mx?"data/items_"+lv+".txt":string("data/items.txt")).c_str());mkShapes();Econ E;E.load("data/econ.txt");for(size_t a=0;a<IT.size();a++)for(size_t b=0;b<IT.size();b++)useful(a,b);
 float hp=E.R[round-1].hp;auto t0=chrono::steady_clock::now();auto el=[&]{return chrono::duration<double>(chrono::steady_clock::now()-t0).count();};
 vector<Build>field;vector<Board>O;auto rebuild=[&]{O.clear();for(auto&b:field){Board x;if(compileBoard(b,x))O.push_back(x);}};
 {Rng g(round*7+1);for(int h=1;h<7;h++)for(int k=0;k<2;k++){Itemizer I(E,h,budgetFor(E,round));Build b=I.seed(g),n;for(int i=0;i<250;i++)if(I.propose(n,b,g)&&n.v.size()+1>=b.v.size())b=n;field.push_back(b);}}
 if(round>=15)for(auto&r:loadBoards("data/boards.txt"))if(r.kind=="strong")field.push_back(r.b); // real boards stay in the field for the whole run
 vector<Build>fixed;if(round>=15)fixed.assign(field.begin()+12,field.end());vector<vector<Build>>best(7),prev(7);
 for(int G=0;G<gens;G++){rebuild();vector<Build>res(6*chains);par(6*chains,[&](int j,Fight&f){int h=1+j%6;Itemizer I(E,h,budgetFor(E,round));Rng g((G+1)*7919+j*31+round);Build st;if(G>0&&j/6<chains/2)st=best[h][(j/6)%best[h].size()];res[j]=I.search(f,O,hp,g,iters,st);});
  prev=best;for(int h=1;h<7;h++){vector<Build>x;for(auto&b:res)if(b.hero==h)x.push_back(b);sort(x.begin(),x.end(),[](auto&a,auto&b){return a.score>b.score;});if(x.size()>3)x.resize(3);best[h]=x;printf("r%d gen%d %-10s %.2f %3.0fs:",round,G,HERO[h],x[0].score,el());for(auto&p:x[0].v)printf(" %s",IT[p.it].k.c_str());puts("");}fflush(stdout);
  field=fixed;for(int h=1;h<7;h++){for(size_t k=0;k<2&&k<best[h].size();k++)field.push_back(best[h][k]);if(!prev[h].empty())field.push_back(prev[h][0]);}
  ofstream o(string("data/field_")+(mx?lv+"_":string())+to_string(round)+".txt");for(auto&b:field)o<<ser(b)<<"\n";}
}
