#include "../src/board.hpp"
#include <chrono>
vector<Item> IT;vector<array<Shape,4>>SH;Par PR;
#include <map>
string r_name(const Named&r){return r.name;}
int main(int c,char**v){string lv=getenv("LVL")?getenv("LVL"):"";bool mx=!lv.empty();PR.lvl=lv=="max"?1:lv=="mid"?.5f:0;loadItems((mx?"data/items_"+lv+".txt":string("data/items.txt")).c_str());mkShapes();auto R=loadBoards(c>1?v[1]:"data/boards.txt");float hp=c>2?atof(v[2]):460;if(c>3)PR.fatPct=atof(v[3]);if(c>4)PR.fatG=atof(v[4]);Fight f;vector<Board>B(R.size());for(size_t i=0;i<R.size();i++)compileBoard(R[i].b,B[i]);
 auto t0=chrono::steady_clock::now();int n=0;float TL=0;printf("%-16s","");for(auto&r:R)printf("%7.6s",r.name.c_str());puts("    avg   len  kind");
 for(size_t i=0;i<R.size();i++){float s=0,L=0;printf("%-16s",r_name(R[i]).c_str());for(size_t j=0;j<R.size();j++){if(i==j){printf("%7s","-");continue;}float w=0,l;for(int k=0;k<300;k++){w+=f.go(B[i],B[j],hp,k*31+i*7+j,&l);L+=l;n++;}printf("%7.0f",w/3);s+=w/300;}TL+=L;printf("%7.0f %5.1f  %s\n",100*s/(R.size()-1),L/300/(R.size()-1),R[i].kind.c_str());}
 double e=chrono::duration<double>(chrono::steady_clock::now()-t0).count();printf("%d fights, %.0f/s, mean length %.1fs\n",n,n/e,TL/n);
 if(c>5)for(size_t i=0;i<R.size();i++){map<string,float>d;float T=0;for(size_t j=0;j<R.size();j++)if(i!=j)for(int k=0;k<60;k++){f.go(B[i],B[j],hp,k*31+j);for(int z=0;z<B[i].n;z++)d[IT[B[i].c[z].it].k]+=f.s[0].dealt[z];const char*nm[]={"~poison","~bleed","~burn"};for(int q=0;q<3;q++)d[nm[q]]+=f.dotD[0][q];d["~thorns"]+=f.dotD[0][7];T+=f.T;}vector<pair<float,string>>x;for(auto&q:d)x.push_back({q.second/T,q.first});sort(x.rbegin(),x.rend());printf("%s dps:",R[i].name.c_str());for(int z=0;z<7&&z<(int)x.size();z++)printf(" %s %.1f",x[z].second.c_str(),x[z].first);puts("");}}
