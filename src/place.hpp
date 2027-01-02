#pragma once
// Module 2: given bags and items, find the best legal layout.
// Step 1 packs on "useful star links" (fast); step 2 refines by fighting (exact but slow).
#include "board.hpp"
// how many effects of item a actually use a neighbour b in a star slot
// can this item activate at all? By its own clock, or because something else sets it off (trigger loops)
inline bool activates(const Item&B){if(B.cd>0)return true;for(auto&t:B.tr)if(t.t==TSTARACT||t.t==TSTARHIT||t.t==TSTARCRIT||t.t==TWHENHIT||t.t==TWHENCRIT||t.t==TCOUNTER)return true;return false;}
inline float usefulRaw(int a,int b){const Item&A=IT[a],&B=IT[b];float s=0;auto hit=[&](int m){if(m&(1<<29))return false;if(m&(1<<27))return B.pool>0;if(m&(1<<26))return false;return Fight::match(m,B.tm);};
 for(auto&t:A.tr){float w=t.t==TPHASE?1.f:1.2f;bool onStar=(t.t==TSTARHIT||t.t==TSTARCRIT)?(B.atk&&hit((int)t.p[0])):t.t==TSTARACT?(activates(B)&&hit((int)t.p[0])):t.t==TSTARCONS?(hit((int)t.p[0])&&B.uses>0):false;if(onStar)s+=w;
  if(t.t==TCOUNTER&&(int)t.p[3]>=2)s+=B.cd>0?.5f:0;
  for(auto&x:t.a){if(x.sk==1&&hit(x.sm))s+=w*((x.sm&((1<<16)|(1<<17)|(1<<18)))?B.mult:1);
   int tg=((int)x.a)%10;if((x.op==9||x.op==12)&&(tg==1||tg==3||tg==4)&&hit(x.b)){bool sp=x.op==12||x.res==4;if(sp?B.cd>0:B.atk)s+=w;}
   if(x.op==14&&B.atk&&hit(x.b))s+=w;if(x.op==27&&(B.tm&128))s+=w;if((x.op==40||x.op==41)&&(B.tm&(1<<24)))s+=2*w;if((x.op==42||x.op==43||x.op==46)&&B.atk)s+=w;if(x.op==55&&B.atk)s+=w;}}
 if(A.food&&(B.tm&16)&&a!=b)s+=.6f;return s;}
inline float useful(int a,int b){static vector<float>M;static size_t n=0;if(n!=IT.size()){n=IT.size();M.assign(n*n,-1);}float&x=M[a*n+b];if(x<0)x=usefulRaw(a,b);return x;}
inline float linkScore(const Build&b){int g[GH][GW],bg[GH][GW];if(!layout(b,g,bg).empty())return -1;float s=0;for(size_t i=0;i<b.v.size();i++){int seen[24],n=0;for(auto&z:SH[b.v[i].it][b.v[i].r].s){int y=b.v[i].y+z.first,x=b.v[i].x+z.second;if(y<0||x<0||y>=GH||x>=GW)continue;int k=g[y][x];if(k<0||k==(int)i)continue;bool d=false;for(int j=0;j<n;j++)d|=seen[j]==k;if(d)continue;seen[n++]=k;s+=useful(b.v[i].it,b.v[k].it);}}return s;}
// Simulated annealing with eviction: dropping an item on others lifts them off the board; lifted cells cost points.
struct Packer{int hero;vector<Placed>bags;vector<int>it;int bg[GH][GW],bk[GH][GW];vector<Placed>p;vector<char>on;int g[GH][GW];vector<float>W;float lift=2.2f;
 Packer(int h,const vector<Placed>&b,const vector<int>&items):hero(h),bags(b),it(items){Build t;t.hero=h;t.bags=b;int q[GH][GW];layout(t,q,bg);for(int y=0;y<GH;y++)for(int x=0;x<GW;x++)bk[y][x]=bg[y][x]<0?-1:IT[bags[bg[y][x]].it].bag;
  int n=it.size();p.resize(n);on.assign(n,0);for(int i=0;i<n;i++)p[i]={it[i],0,0,0};memset(g,-1,sizeof g);W.resize(n*n);for(int i=0;i<n;i++)for(int j=0;j<n;j++)W[i*n+j]=useful(it[i],it[j]);}
 bool fits(const Placed&q){for(auto&c:SH[q.it][q.r].c){int y=q.y+c.first,x=q.x+c.second;if(y<0||x<0||y>=GH||x>=GW||bg[y][x]<0)return false;}return true;}
 void put(int i,int v){for(auto&c:SH[p[i].it][p[i].r].c)g[p[i].y+c.first][p[i].x+c.second]=v;}
 float score(){float s=0;int n=it.size();for(int i=0;i<n;i++){const Item&t=IT[it[i]];if(!on[i]){s-=lift*t.cells.size();continue;}const Shape&q=SH[p[i].it][p[i].r];int seen[24],m=0;
   for(auto&z:q.s){int y=p[i].y+z.first,x=p[i].x+z.second;if(y<0||x<0||y>=GH||x>=GW)continue;int k=g[y][x];if(k<0||k==i)continue;bool d=false;for(int j=0;j<m;j++)d|=seen[j]==k;if(d)continue;seen[m++]=k;s+=W[i*n+k];}
   int kinds=0;for(auto&z:q.c)kinds|=1<<max(0,bk[p[i].y+z.first][p[i].x+z.second]);if(t.cd>0){if(kinds&(1<<BFANNY))s+=.4f;if((kinds&(1<<BCRIT))&&t.atk)s+=.4f;if((kinds&((1<<BCAST)|(1<<BDRIFT)|(1<<BTRAWL)))&&(t.tm&4096))s+=.7f;if(kinds&((1<<BHERO)|(1<<BSHAD)|(1<<BRAD)))s+=.4f;}}return s;}
 Build run(Rng&G,int iters,float T0=1.5f){int n=it.size();vector<Placed>bp=p;vector<char>bo=on;float cs=score(),bs=cs;vector<int>ev;vector<Placed>save(p);vector<char>so(on);int sg[GH][GW];
  for(int z=0;z<iters;z++){float T=T0*(1-(float)z/iters)+.03f;int i=G.i(n);if(G.i(3)==0){for(int k=0;k<6&&on[i];k++)i=G.i(n);}
   save=p;so=on;memcpy(sg,g,sizeof g);bool ok=true;
   if(on[i]&&n>1&&G.i(5)==0){int j=G.i(n);if(j==i||!on[j])continue;put(i,-1);put(j,-1);swap(p[i].x,p[j].x);swap(p[i].y,p[j].y);if(G.i(2))p[i].r=G.i(4);if(G.i(2))p[j].r=G.i(4);for(int k:{i,j}){on[k]=0;if(!fits(p[k])){ok=false;break;}for(auto&c:SH[p[k].it][p[k].r].c){int o=g[p[k].y+c.first][p[k].x+c.second];if(o>=0){put(o,-1);on[o]=0;}}put(k,k);on[k]=1;}}
   else{if(on[i])put(i,-1);on[i]=0;Placed q=p[i];if(so[i]&&G.i(2)){q.x+=G.i(3)-1;q.y+=G.i(3)-1;if(G.i(2))q.r=G.i(4);}else{q.r=G.i(4);q.x=G.i(GW);q.y=G.i(GH);}if(!fits(q))ok=false;else{p[i]=q;for(auto&c:SH[q.it][q.r].c){int o=g[q.y+c.first][q.x+c.second];if(o>=0){put(o,-1);on[o]=0;}}put(i,i);on[i]=1;}}
   float s=ok?score():-1e9f;if(ok&&(s>=cs||G.u()<expf((s-cs)/T))){cs=s;if(s>bs){bs=s;bp=p;bo=on;}}else{p=save;on=so;memcpy(g,sg,sizeof g);}}
  p=bp;on=bo;memset(g,-1,sizeof g);for(int i=0;i<n;i++)if(on[i])put(i,i);return out();}
 Build out(){Build b;b.hero=hero;b.bags=bags;for(size_t i=0;i<it.size();i++)if(on[i])b.v.push_back(p[i]);b.score=score();return b;}
};
// restarts until everything is placed (or attempts run out); returns the best packing found
inline Build pack(int hero,const vector<Placed>&bags,const vector<int>&items,Rng&g,int iters){Build best;float bs=-1e9;for(int a=0;a<6;a++){Packer k(hero,bags,items);Build b=k.run(g,iters);if(b.score>bs){bs=b.score;best=b;}if(best.v.size()==items.size()&&a>=1)break;}return best;}
