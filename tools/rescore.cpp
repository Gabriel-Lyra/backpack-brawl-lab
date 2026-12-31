// Re-play the plans shown on the page after a rule change, and rewrite their numbers. Does not search for new plans.
#include "../src/league.hpp"
#include <set>
vector<Item> IT;vector<array<Shape,4>>SH;Par PR;
int main(int c,char**v){int runs=c>1?atoi(v[1]):400;loadItems("data/items.txt");mkShapes();Econ E;E.load("data/econ.txt");League L(E);L.makeGhosts(900,4242);string show;{ifstream f("data/show.json");string l;while(getline(f,l))show+=l;}
 for(int h:{6,2,1,3,4,5}){string fn="data/plans_"+to_string(h)+".txt";vector<vector<string>>R;{ifstream f(fn);string l;while(getline(f,l)){istringstream q(l);string t;vector<string>p;while(getline(q,t,'|'))p.push_back(t);R.push_back(p);}}
  par(R.size(),[&](int i,Fight&f){auto&p=R[i];if(show.find("\""+p[0]+"\"")==string::npos)return;Plan P{p[0],h,{parseBuild(p[6]),parseBuild(p[7]),parseBuild(p[8])}};float w=0,won=0,s[3]={},m[3]={};for(int r=0;r<runs;r++){Rng g(900000+r*7919);auto o=L.play(f,P,g);w+=o.wins;won+=o.wins>=15;for(size_t q=0;q<o.w.size();q++){s[stageOf(q+1)]+=o.w[q];m[stageOf(q+1)]++;}}string old=p[1];char b[40];auto F=[&](float x){snprintf(b,40,"%.4f",x);return string(b);};p[1]=F(w/runs);p[2]=F(won/runs);for(int k=0;k<3;k++)p[3+k]=F(m[k]?s[k]/m[k]:0);printf("%s %-22s wins %s -> %s\n",HERO[h],p[0].c_str(),old.substr(0,5).c_str(),p[1].c_str());});
  ofstream o(fn);for(auto&p:R){for(size_t i=0;i<p.size();i++)o<<(i?"|":"")<<p[i];o<<"\n";}}}
