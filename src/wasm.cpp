// Browser build of the same engine. Strings in, strings out.
#include "eval.hpp"
vector<Item> IT;vector<array<Shape,4>>SH;Par PR;
static string out;static Build B[2];static Board C[2];static Fight F;static bool okb[2];
#define API(n) extern "C" __attribute__((export_name(#n)))
API(buf) char*buf(int n){return (char*)malloc(n+1);}
API(rel) void rel(char*p){free(p);}
API(load) int load(const char*a,const char*b,const char*c){PR.lvl=0;istringstream x(a),y(b),z(c);loadItemsFrom(x);loadItemsFrom(y,"#mid");loadItemsFrom(z,"#max");mkShapes();return IT.size();}
API(setb) const char*setb(int s,const char*t){B[s]=parseBuild(t);out=whyIllegal(B[s]);okb[s]=out.empty()&&compileBoard(B[s],C[s]);return out.c_str();}
// n fights: wins, length, per-item damage per second
API(fights) const char*fights(int n,float hp,int seed){if(!okb[0]||!okb[1])return "";float w=0,L=0;vector<float>d[2];float dt[2][8]={},st[2][5]={};for(int s=0;s<2;s++)d[s].assign(C[s].n,0);for(int i=0;i<n;i++){float l;w+=F.go(C[0],C[1],hp,seed+i*977,&l);L+=l;for(int s=0;s<2;s++){for(int k=0;k<C[s].n;k++)d[s][k]+=F.s[s].dealt[k];for(int k=0;k<8;k++)dt[s][k]+=F.dotD[s][k];float z[5]={(float)F.st[s].hits,(float)F.st[s].crits,(float)F.st[s].miss,(float)F.st[s].oos,F.st[s].blocked};for(int k=0;k<5;k++)st[s][k]+=z[k]/n;}}
 ostringstream o;o<<"{\"win\":"<<w/n<<",\"len\":"<<L/n<<",\"st\":[";for(int s=0;s<2;s++)for(int k=0;k<5;k++)o<<(s+k?",":"")<<st[s][k];o<<"],\"dmg\":[";const char*nm[8]={"Poison","Bleed","Burn","","","","","Thorns"};for(int s=0;s<2;s++){o<<(s?",[":"[");bool c=false;for(int k=0;k<C[s].n;k++)if(d[s][k]>0){o<<(c?",":"")<<"[\""<<baseName(IT[C[s].c[k].it].k)<<"\","<<d[s][k]/L<<"]";c=true;}for(int k=0;k<8;k++)if(dt[s][k]>0&&nm[k][0]){o<<(c?",":"")<<"[\"~"<<nm[k]<<"\","<<dt[s][k]/L<<"]";c=true;}o<<"]";}o<<"]}";out=o.str();return out.c_str();}
// one fight as a timeline of [t, hp, max, armor, hp, max, armor, then buffs and debuffs]
API(replay) const char*replay(float hp,int seed){if(!okb[0]||!okb[1])return "";vector<float>tl;F.trace=&tl;float l,w=F.go(C[0],C[1],hp,seed,&l);F.trace=nullptr;ostringstream o;o.precision(4);o<<"{\"win\":"<<w<<",\"len\":"<<l<<",\"tl\":[";for(size_t i=0;i<tl.size();i++)o<<(i?",":"")<<tl[i];o<<"]}";out=o.str();return out.c_str();}
// re-arrange side s; two steps so the page can show progress
API(packb) const char*packb(int s,int seed,int iters){vector<int>it;for(auto&p:B[s].v)it.push_back(p.it);Rng g(seed);Packer k(B[s].hero,B[s].bags,it);Build b=k.run(g,iters);if(b.v.size()<it.size())return "";out=ser(b);return out.c_str();}
API(refineb) const char*refineb(int s,float hp,int seed,int iters){if(!okb[0]||!okb[1])return "";vector<Board>O{C[1-s]};Rng g(seed);Build b=refine(F,B[s],O,hp,g,iters,20);out=ser(b);return out.c_str();}
API(links) const char*links(int s){int g[GH][GW],bg[GH][GW];ostringstream o;o<<"[";bool c=false;if(layout(B[s],g,bg).empty())for(int i=0;i<C[s].n;i++)for(int j=0;j<C[s].c[i].nl;j++){int k=C[s].c[i].l[j];o<<(c?",":"")<<"["<<i<<","<<k<<","<<(useful(C[s].c[i].it,C[s].c[k].it)>0)<<"]";c=true;}o<<"]";out=o.str();return out.c_str();}
