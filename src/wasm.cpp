// Browser build of the same engine. Strings in, strings out.
#include "coach.hpp"
#include "read.hpp"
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

// ---- reading a screenshot
static Reader RD;
API(icons) int icons(const unsigned char*b,int n){RD.init(b,n);return RD.ic.size();}
static void one(ostringstream&o,const Found&f){o<<"{\"k\":\""<<IT[f.it].k<<"\",\"r\":"<<f.r<<",\"c\":"<<f.c<<",\"d\":"<<f.rot<<",\"s\":"<<f.s<<",\"alt\":\""<<(f.alt>=0?IT[f.alt].k:"")<<"\",\"n\":"<<f.alts<<"}";}
API(readshot) const char*readshot(const unsigned char*px,int w,int h,int hero){RD.hero=hero;Shot S{w,h,px,4};auto R=RD.read(S);ostringstream o;o.precision(3);o<<"{\"hero\":"<<R.hero<<",\"replay\":"<<(R.replay?1:0)<<",\"boards\":[";for(size_t i=0;i<R.boards.size();i++){auto&p=R.boards[i];o<<(i?",":"")<<"{\"hero\":"<<RD.heroOf(p.items);for(auto*L:{&p.bags,&p.items}){o<<(L==&p.bags?",\"bags\":[":"],\"v\":[");for(size_t k=0;k<L->size();k++){o<<(k?",":"");one(o,(*L)[k]);}}o<<"]}";}o<<"],\"pile\":[";for(size_t k=0;k<R.pile.size();k++){o<<(k?",":"");one(o,R.pile[k]);}o<<"]}";out=o.str();return out.c_str();}
// ---- optimizer and coach
static Lab LB;static string foeText;
API(foes) void foes(const char*t){foeText=t;}
API(lab) int lab(const char*bags,const char*items,int round,float hp){LB=readLab(bags,items,hp);istringstream q(foeText);LB.foes=readFoes(q,round);return LB.foes.size();}
static const char*give(const Build&b,float s){ostringstream o;o<<s<<"|"<<ser(b);out=o.str();return out.c_str();}
API(search) const char*search(int lane,const char*from,int seed,int budget){Lab M=*from?LB:forced(LB,lane);Build b=improve(F,M,*from?parseBuild(from):Build(),seed,budget);return give(b,winRate(F,LB,b,30,31));}
API(step) const char*step(const char*from,int seed){Build c=parseBuild(from);float p=0,q=0;Build d=oneStep(F,LB,c,seed,&p,&q);bool same=key(d)==key(c);ostringstream o;o<<(same?0:1)<<"|"<<p<<"|"<<q<<"|"<<ser(d);out=o.str();return out.c_str();}
API(shake) const char*shake(const char*from,int seed,int times){Build c=parseBuild(from);Rng g(seed);Filler K(LB,g);for(int t=0,z=0;t<200&&z<times;t++){Build n=c;if(K.change(n)&&key(n)!=key(c)){c=n;z++;}}return give(c,0);}
API(score) float score(const char*t,int reps){return winRate(F,LB,parseBuild(t),reps,4242);}
API(report) const char*report(const char*t,int reps){out=sumJson(measure(F,LB,parseBuild(t),reps));return out.c_str();}
API(versus) float versus(const char*a,const char*b,int n){return duel(F,parseBuild(a),parseBuild(b),LB.hp,n);}
