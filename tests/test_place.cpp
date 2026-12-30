#include "../src/place.hpp"
#include <chrono>
vector<Item> IT;vector<array<Shape,4>>SH;Par PR;
int bad=0,cnt=0;void ck(const char*n,double got,double exp,double tol){bool ok=fabs(got-exp)<=tol;bad+=!ok;cnt++;printf("%s %-60s got %.2f expected %.2f\n",ok?"PASS":"FAIL",n,got,exp);}
int main(int c,char**v){loadItems("data/items.txt");mkShapes();auto id=[](const char*k){return idOf(k);};
 int med=id("medium-bag"),bow=id("silverbark-bow"),leaf=id("dragonleaf"),ban=id("banana"),sheath=id("arrow-sheath");
 // usefulness: a star only counts when the text can use what it touches
 ck("Dragonleaf -> bow is a useful link",useful(leaf,bow)>0,1,0);ck("Dragonleaf -> banana is not",useful(leaf,ban)>0,0,0);ck("Arrow Sheath -> bow is a useful link",useful(sheath,bow)>0,1,0);
 // brute force vs optimizer on a small bag
 {vector<Placed>bags={{med,0,0,0},{med,2,0,0},{med,0,2,0},{med,2,2,0}};vector<int>items={bow,leaf,leaf,leaf};float best=0;Build b;b.hero=1;b.bags=bags;
  vector<Placed>all[4];for(int i=0;i<4;i++)for(int r=0;r<4;r++)for(int y=0;y<4;y++)for(int x=0;x<4;x++){Build t=b;t.v={{items[i],x,y,r}};if(whyIllegal(t).empty())all[i].push_back(t.v[0]);}
  for(auto&p:all[0])for(size_t i=0;i<all[1].size();i++)for(size_t j=i+1;j<all[1].size();j++)for(size_t k=j+1;k<all[1].size();k++){b.v={p,all[1][i],all[1][j],all[1][k]};if(!whyIllegal(b).empty())continue;best=max(best,linkScore(b));}
  Rng g(5);Build o=pack(1,bags,items,g,40000);ck("optimizer equals brute force on 4 items",linkScore(o),best,.001);}
 // rebuild real boards from a scrambled pile
 auto R=loadBoards("data/boards.txt");int rebuilt=0,n=0;for(auto&r:R){vector<int>items;for(auto&p:r.b.v)items.push_back(p.it);Rng g(n+11);Build o=pack(r.b.hero,r.b.bags,items,g,400000);n++;bool full=o.v.size()==items.size()&&whyIllegal(o).empty();rebuilt+=full;printf("  %-16s cells %d/54 placed %zu/%zu  links human %.0f optimizer %.0f\n",r.name.c_str(),[&]{int s=0;for(auto&p:r.b.v)s+=IT[p.it].cells.size();return s;}(),o.v.size(),items.size(),linkScore(r.b),linkScore(o));}
 ck("every item of all 10 boards fits again",rebuilt,10,0);
 printf("%d checks, %d FAILED\n",cnt,bad);return bad>0;}
