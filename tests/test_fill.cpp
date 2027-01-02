// The storage optimizer: legal, full, only owned items, repeatable, and good in a few seconds.
#include "../src/fill.hpp"
#include "../src/league.hpp"
#include <chrono>
vector<Item> IT;vector<array<Shape,4>>SH;Par PR;int bad=0,n=0;
void ok(bool c,const string&s){n++;if(!c){bad++;printf("FAIL %s\n",s.c_str());}else printf("ok   %s\n",s.c_str());}
int cellsUsed(const Build&b){int c=0;for(auto&p:b.v)c+=IT[p.it].cells.size();return c;}
bool owned(const Build&b,vector<int>inv){for(auto&p:b.v){auto i=find(inv.begin(),inv.end(),p.it);if(i==inv.end())return false;inv.erase(i);}return true;}
int main(){loadAllLevels("data/");mkShapes();ifstream f("examples/storage.txt");string bl,il;getline(f,bl);getline(f,il);
 Lab L=readLab(bl,il,983);for(auto&b:foesFor(15))L.foes.push_back(b);ok(L.foes.size()>=20,"has opponents for a late round");
 Fight F;Build a=improve(F,L,Build(),7,1500),b=improve(F,L,Build(),7,1500);
 ok(whyIllegal(a).empty(),"layout is legal "+whyIllegal(a));ok(cellsUsed(a)==54,"every slot is filled");ok(owned(a,L.inv),"uses only items from storage");ok(ser(a)==ser(b),"same seed, same answer");
 Build c=a;float wa=winRate(F,L,a,40),wc=wa;for(int sd:{8,9,10}){Build z=improve(F,L,a,sd,4000);float w=winRate(F,L,z,40);ok(w>=wa-.02f,"more work never makes it worse");if(w>wc)wc=w,c=z;}printf("     start %.1f%%, after more work %.1f%%\n",100*wa,100*wc);ok(wc>wa,"more work makes it better");
 {Lab M=L;M.must={itemFor("admiralty-anchor",lvlSfx(lvlOf(L.base,itemFor("admiralty-anchor",""))))};Build d=improve(F,M,Build(),3,1500);bool h=false;for(auto&p:d.v)h|=p.it==M.must[0];ok(h,"a forced item is used");}
 {Lab M=L;M.inv.resize(6);Build d=improve(F,M,Build(),3,800);ok(whyIllegal(d).empty()&&d.v.size()==6,"with too few items it uses them all and leaves holes");}
 auto timed=[&](const Build&st,int seed,const char*nm,float want,const char*why){auto t=chrono::steady_clock::now();Build d=solve(L,st,seed,45);double s=chrono::duration<double>(chrono::steady_clock::now()-t).count();float w=100*winRate(F,L,d,100);printf("     %s: %.1f%% in %.0fs\n",nm,w,s);ok(s<60,string(nm)+" finishes inside a minute");ok(w>=want,why);};
 // yardsticks on the same opponents: the 27-minute search reached 49.5, the player's own board 38.8, the best board known 53.7
 timed(Build(),1,"from storage alone",48,"from storage alone it is as good as the old 27-minute search");
 {string y=readLine("data/yours.txt",1),bg;istringstream q(y);string t;while(q>>t){size_t a=t.find('@');if(a==string::npos||IT[idOf(t.substr(0,a))].bag)bg+=t+" ";}Lab M=readLab(bg,il,983);M.foes=L.foes;L=M;timed(parseBuild(y),1,"from the player's board",50,"improves the player's own board by 11 points or more");}
 printf("%d checks, %d FAILED\n",n,bad);return bad>0;}
