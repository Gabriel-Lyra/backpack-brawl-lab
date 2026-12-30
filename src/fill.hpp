#pragma once
// Module 5: "here is what I own, build the best board". Chooses the items and the places together, bags stay put.
// Every round makes many small changes to the current board, gives each a few fights, and spends the rest only on survivors.
#include "eval.hpp"
#include <set>
#include <map>
#include <algorithm>
#include <chrono>
struct Knob{float noise=3,ruin=.4f,learn=1;int wide=48,first=300,pre=2500,starts=24;};
inline Knob KN;
struct Lab{Build base;vector<int>inv,must;vector<Board>foes;float hp=0;int bag[GH][GW];int slots=0;};
inline Lab readLab(const string&bags,const string&items,float hp){Lab L;L.base=parseBuild(bags);L.base.v.clear();L.hp=hp;istringstream q(items);string t;while(q>>t){int i=itemFor(t,"");if(i<0||IT[i].bag)continue;L.inv.push_back(itemFor(t,lvlSfx(lvlOf(L.base,i))));}int g[GH][GW];layout(L.base,g,L.bag);for(auto&r:L.bag)for(int x:r)L.slots+=x>=0;return L;}
struct Filler{const Lab&L;Rng&g;int G[GH][GW];vector<float>pw; // pw: value of an item per slot, only used to order blind guesses
 Filler(const Lab&l,Rng&r):L(l),g(r){}
 bool fits(const Placed&q,bool over){for(auto&z:SH[q.it][q.r].c){int y=q.y+z.first,x=q.x+z.second;if(y<0||x<0||y>=GH||x>=GW||L.bag[y][x]<0||(!over&&G[y][x]>=0))return false;}return true;}
 void mark(const Placed&q,int v){for(auto&z:SH[q.it][q.r].c)G[q.y+z.first][q.x+z.second]=v;}
 vector<int>spare(const vector<Placed>&p){map<int,int>n;for(auto&q:p)n[q.it]++;vector<int>o;for(int i:L.inv){auto it=n.find(i);if(it!=n.end()&&it->second>0)it->second--;else o.push_back(i);}return o;}
 float links(const Placed&q,const vector<Placed>&p){float s=0;for(auto&z:SH[q.it][q.r].s){int y=q.y+z.first,x=q.x+z.second;if(y<0||x<0||y>=GH||x>=GW)continue;int k=G[y][x];if(k>=0)s+=useful(q.it,p[k].it);}int seen=0;for(auto&z:SH[q.it][q.r].c){int y=q.y+z.first,x=q.x+z.second;for(int dy=-2;dy<=2;dy++)for(int dx=-2;dx<=2;dx++){int a=y+dy,b=x+dx;if(a<0||b<0||a>=GH||b>=GW||(!dy&&!dx))continue;int k=G[a][b];if(k<0||seen>>(k%31)&1)continue;for(auto&w:SH[p[k].it][p[k].r].s)if(p[k].y+w.first==y&&p[k].x+w.second==x){s+=useful(p[k].it,q.it);seen|=1<<(k%31);break;}}}return s;}
 // keep what fits, then close every hole; `first` are pieces that just lost their place
 bool settle(vector<Placed>&p,vector<int>first={}){memset(G,-1,sizeof G);vector<Placed>k;for(auto&q:p)if(fits(q,false)){k.push_back(q);mark(q,k.size()-1);}p=k;vector<int>S=spare(p);
  for(int big=1;big>=0;big--)for(int y=0;y<GH;y++)for(int x=0;x<GW;x++){if(L.bag[y][x]<0||G[y][x]>=0)continue;if(big&&g.i(2))continue;float bs=-1e9;Placed bq{};int bi=-1;bool wild=g.i(3)==0;
   for(size_t s=0;s<S.size();s++){int it=S[s];int c=IT[it].cells.size();if(big&&c<2)continue;bool dup=false;for(size_t e=0;e<s;e++)dup|=S[e]==it;if(dup)continue;for(int r=0;r<4;r++)for(auto&z:SH[it][r].c){Placed q{it,x-z.second,y-z.first,r};if(!fits(q,false))continue;float v=(wild?0:links(q,p))+(pw.empty()?0:pw[it]*c)+KN.noise*g.u()*c+(find(first.begin(),first.end(),it)!=first.end()?1.f:0);if(v>bs){bs=v;bq=q;bi=s;}}}
   if(bi<0)continue;p.push_back(bq);mark(bq,p.size()-1);S.erase(S.begin()+bi);}
  if(p.size()>(size_t)MAXI)return false;for(int m:L.must){bool h=false;for(auto&q:p)h|=q.it==m;if(!h)return false;}return true;}
 // ridge regression of fight results on which items were used: a rough worth per slot
 template<class T>void learn(T get){set<int>u(L.inv.begin(),L.inv.end());vector<int>id(u.begin(),u.end());int m=id.size();map<int,int>at;for(int i=0;i<m;i++)at[id[i]]=i;vector<vector<double>>A(m+1,vector<double>(m+2,0));const Build*b;float y;size_t n=0;for(;get(n,b,y);n++){vector<double>x(m+1,0);x[m]=1;for(auto&q:b->v)x[at[q.it]]++;for(int i=0;i<=m;i++){for(int j=0;j<=m;j++)A[i][j]+=x[i]*x[j];A[i][m+1]+=x[i]*y;}}
  for(int i=0;i<m;i++)A[i][i]+=6;for(int i=0;i<=m;i++){double d=A[i][i];if(fabs(d)<1e-9)continue;for(int j=0;j<m+2;j++)A[i][j]/=d;for(int k=0;k<=m;k++)if(k!=i){double f=A[k][i];for(int j=0;j<m+2;j++)A[k][j]-=f*A[i][j];}}
  double mu=0,sd=0;vector<double>v(m);for(int i=0;i<m;i++){v[i]=A[i][m+1]/IT[id[i]].cells.size();mu+=v[i]/m;}for(double z:v)sd+=(z-mu)*(z-mu)/m;sd=sqrt(sd)+1e-9;pw.assign(IT.size(),0);for(int i=0;i<m;i++){pw[id[i]]=KN.learn*1.5f*(v[i]-mu)/sd;}}
 Build fresh(){for(int t=0;t<400;t++){Build b=L.base;for(int m:L.must)for(int k=0;k<40;k++){Placed q{m,g.i(GW),g.i(GH),g.i(4)};if(fits(q,true)){b.v.insert(b.v.begin(),q);break;}}auto S=spare(b.v);for(int k=0;k<2+g.i(5)&&!S.empty();k++){Placed q{S[g.i(S.size())],g.i(GW),g.i(GH),g.i(4)};if(IT[q.it].cells.size()>1&&fits(q,true)){b.v.push_back(q);}}vector<Placed>u;auto inv=L.inv;for(auto&q:b.v){auto f=find(inv.begin(),inv.end(),q.it);if(f!=inv.end()){inv.erase(f);u.push_back(q);}}b.v=u;if(settle(b.v))return b;}return L.base;}
 // no fights: anneal on item worth plus useful star links, so a start already hangs together
 float guess(const Build&b,float lam){float v=lam*linkScore(b);for(auto&q:b.v)v+=pw[q.it]*IT[q.it].cells.size();return v;}
 Build linked(int iters){Build c=fresh(),n;float lam=.4f+2*g.u();if(pw.empty())pw.assign(IT.size(),0);float s=guess(c,lam),bs=s;Build best=c;for(int z=0;z<iters;z++){n=c;if(!change(n))continue;float t=guess(n,lam),T=3*(1-(float)z/iters)+.1f;if(t>=s||g.u()<expf((t-s)/T)){c=n;s=t;if(s>bs){bs=s;best=c;}}}return best;}
 bool change(Build&n){int k=n.v.size();if(!k)return false;vector<int>lost;
  if(g.u()<KN.ruin){int cy=g.i(GH),cx=g.i(GW),h=1+g.i(3),w=1+g.i(3);vector<Placed>k2;for(auto&q:n.v){bool in=false;for(auto&z:SH[q.it][q.r].c){int y=q.y+z.first,x=q.x+z.second;in|=y>=cy&&y<cy+h&&x>=cx&&x<cx+w;}if(!in)k2.push_back(q);}if(k2.size()==n.v.size())return false;n.v=k2;auto S=spare(n.v);if(g.i(2))for(int t=0;t<6;t++){Placed q{S[g.i(S.size())],cx+g.i(w),cy+g.i(h),g.i(4)};if(IT[q.it].cells.size()>1&&fits(q,true)){n.v.insert(n.v.begin(),q);break;}}return settle(n.v);}int m=g.i(10);
  if(m<3){int i=g.i(k),j=g.i(k);if(i==j||n.v[i].it==n.v[j].it||IT[n.v[i].it].cells.size()!=IT[n.v[j].it].cells.size())return false;swap(n.v[i].it,n.v[j].it);for(int a:{i,j})if(!fits(n.v[a],true)){for(int r=0;r<4;r++){n.v[a].r=r;if(fits(n.v[a],true))break;}}}
  else if(m<4){int i=g.i(k);n.v[i].r=(n.v[i].r+1+g.i(3))%4;if(!fits(n.v[i],true))return false;Placed q=n.v[i];n.v.erase(n.v.begin()+i);n.v.insert(n.v.begin(),q);}
  else if(m<8){auto S=spare(n.v);if(S.empty())return false;int s=S[g.i(S.size())];vector<int>same;for(int i=0;i<k;i++)if(IT[n.v[i].it].cells.size()==IT[s].cells.size())same.push_back(i);if(!same.empty()&&g.i(3)){int i=same[g.i(same.size())];n.v[i].it=s;if(!fits(n.v[i],true)||g.i(4)==0){n.v[i].r=g.i(4);if(!fits(n.v[i],true))return false;}}else{Placed q{s,g.i(GW),g.i(GH),g.i(4)};if(!fits(q,true))return false;n.v.insert(n.v.begin(),q);}}
  else{int i=g.i(k);Placed q=n.v[i];n.v.erase(n.v.begin()+i);if(g.i(3)){q.x=g.i(GW);q.y=g.i(GH);}else{q.x+=g.i(3)-1;q.y+=g.i(3)-1;}if(g.i(2))q.r=g.i(4);if(g.i(6)==0){lost.push_back(q.it);}else{if(!fits(q,true))return false;n.v.insert(n.v.begin(),q);}}
  vector<int>before;for(auto&q:n.v)before.push_back(q.it);vector<Placed>o=n.v;if(!settle(n.v,before))return false;return true;}};
inline string key(const Build&b){vector<int>k;for(auto&p:b.v)k.push_back(p.it*10000+p.y*1000+p.x*10+p.r);sort(k.begin(),k.end());return string((char*)k.data(),k.size()*sizeof(int));}
inline float winRate(Fight&F,const Lab&L,const Build&b,int reps,unsigned long long sd=4242){Board x;if(!compileBoard(b,x))return 0;float w;fightAll(F,x,L.foes,L.hp,reps,sd,&w);return w;}
// `budget` is counted in fights, so the answer does not depend on how fast the machine is
inline Build improve(Fight&F,const Lab&L,const Build&start,unsigned long long seed,int budget,float*score=nullptr){
 Rng g(seed*7919+13);Filler K(L,g);long used=0;
 struct C{Build b;Board x;float s;int n;};auto more=[&](C&c,const vector<Board>&O,int reps,unsigned long long sd){float s=fightAll(F,c.x,O,L.hp,reps,sd);int m=reps*O.size();c.s=(c.s*c.n+s*m)/(c.n+m);c.n+=m;used+=m;};
 auto top=[&](vector<C>&v,size_t k){sort(v.begin(),v.end(),[](const C&a,const C&b){return a.s>b.s;});if(v.size()>k)v.resize(k);};
 vector<C>P;if(!start.v.empty()){C c{start,{},0,0};if(compileBoard(start,c.x))P.push_back(c);}
 bool cold=P.empty();if(cold&&KN.learn>0){vector<C>R;for(int i=0;i<KN.first;i++){C c{K.fresh(),{},0,0};if(compileBoard(c.b,c.x)){for(int z=0;z<8;z++){c.s+=fightAll(F,c.x,{L.foes[(i*8+z*5+z)%L.foes.size()]},L.hp,1,i*8+z)/8;}used+=8;R.push_back(c);}}K.learn([&](size_t i,const Build*&b,float&y){if(i>=R.size())return false;b=&R[i].b;y=R[i].s;return true;});}
 if(cold)for(int i=0;i<KN.starts;i++){C c{KN.pre?K.linked(KN.pre):K.fresh(),{},0,0};if(compileBoard(c.b,c.x))P.push_back(c);}
 if(P.empty())return L.base;
 // opponents that nobody or everybody beats teach nothing: keep the ones where these boards differ
 vector<Board>O,V;auto pick=[&]{vector<pair<float,int>>r;for(size_t o=0;o<L.foes.size();o++){vector<Board>one{L.foes[o]};float s=0;int m=min<int>(4,P.size()),reps=max(2,8/m);for(int i=0;i<m;i++){float w;fightAll(F,P[i].x,one,L.hp,reps,99+o,&w);float q=0;for(int z=0;z<1;z++)q=F.margin();(void)q;s+=w/m;used+=reps;}r.push_back({fabsf(s-.5f)+.02f*g.u(),(int)o});}sort(r.begin(),r.end());O.clear();V.clear();for(size_t i=0;i<r.size();i++){if(i<12)O.push_back(L.foes[r[i].second]);if(i<12||r[i].first<.49f)V.push_back(L.foes[r[i].second]);}};
 pick();{unsigned long long sd=g.n()>>8;for(auto&c:P)more(c,O,1,sd);if(P.size()>1){top(P,10);for(auto&c:P)more(c,O,3,sd+1);top(P,3);}}
 size_t at=0;int dry=0;while(used<budget){if(P.size()>1&&used>budget*.45f)top(P,1);C&cur=P[at++%P.size()];if(at%12==0)pick();
  vector<C>N;set<string>seen;seen.insert(key(cur.b));for(int t=0;t<400&&(int)N.size()<KN.wide;t++){C c{cur.b,{},0,0};int k=1+(g.i(4)==0);bool ok=false;for(int z=0;z<k;z++)ok|=K.change(c.b);if(!ok)continue;if(!seen.insert(key(c.b)).second||!compileBoard(c.b,c.x))continue;N.push_back(c);}
  if(N.empty())break;unsigned long long sd=g.n()>>8;for(auto&c:N)more(c,O,1,sd);top(N,14);for(auto&c:N)more(c,O,3,sd+1);top(N,4);for(auto&c:N)more(c,O,10,sd+2);top(N,1);
  C a=cur;a.s=a.n=0;C b=N[0];b.s=b.n=0;int reps=14+min(dry,4)*6;more(a,V,reps,sd+3);more(b,V,reps,sd+3);if(b.s>a.s+.002f){cur=b;dry=0;}else dry++;}
 for(auto&c:P){c.s=0;c.n=0;more(c,L.foes,6,777);}top(P,1);if(score)*score=P[0].s;return P[0].b;}
// every trade of one placed item for one in storage, every exchange of two places, every turn: the best one, if it truly helps
inline Build oneStep(Fight&F,const Lab&L,const Build&cur,unsigned long long seed,float*before,float*after){Rng g(seed*7+1);Filler K(L,g);struct C{Build b;Board x;float s;int n;};vector<C>N;set<string>seen;seen.insert(key(cur));Board cx;*before=*after=0;if(!compileBoard(cur,cx))return cur;
 auto add=[&](const Build&b){C c{b,{},0,0};if(seen.insert(key(b)).second&&compileBoard(b,c.x))N.push_back(c);};auto sp=K.spare(cur.v);sort(sp.begin(),sp.end());sp.erase(unique(sp.begin(),sp.end()),sp.end());int k=cur.v.size();
 for(int i=0;i<k;i++){for(int s:sp)if(IT[s].cells.size()==IT[cur.v[i].it].cells.size())for(int r=0;r<4;r++){Build b=cur;b.v[i].it=s;b.v[i].r=r;add(b);}for(int r=0;r<4;r++){Build b=cur;b.v[i].r=r;add(b);}for(int j=i+1;j<k;j++)if(cur.v[i].it!=cur.v[j].it&&IT[cur.v[i].it].cells.size()==IT[cur.v[j].it].cells.size())for(int r=0;r<16;r+=5){Build b=cur;swap(b.v[i].it,b.v[j].it);b.v[i].r=r&3;b.v[j].r=r>>2;add(b);}}
 {map<string,int>one;vector<C>U;for(auto&c:N){string f((char*)c.x.c,0);for(int i=0;i<c.x.n;i++){f+=to_string(c.x.c[i].it)+":";vector<short>l(c.x.c[i].l,c.x.c[i].l+c.x.c[i].nl);sort(l.begin(),l.end());for(short q:l)f+=to_string(q)+",";}if(one.emplace(f,1).second)U.push_back(c);}N=U;} // turns that touch the same neighbours are one option
 // opponents worth asking
 vector<Board>V;for(size_t o=0;o<L.foes.size();o++){vector<Board>q{L.foes[o]};float w;fightAll(F,cx,q,L.hp,12,99+o,&w);if(w>.02f&&w<.98f)V.push_back(L.foes[o]);}if(V.size()<4)V=L.foes;
 auto more=[&](C&c,int reps,unsigned long long sd){float s=fightAll(F,c.x,V,L.hp,reps,sd);int m=reps*V.size();c.s=(c.s*c.n+s*m)/(c.n+m);c.n+=m;};auto top=[&](size_t m){sort(N.begin(),N.end(),[](const C&a,const C&b){return a.s>b.s;});if(N.size()>m)N.resize(m);};
 for(auto&c:N)more(c,1,seed);top(60);for(auto&c:N)more(c,3,seed+1);top(16);for(auto&c:N)more(c,10,seed+2);top(4);for(auto&c:N)more(c,25,seed+3);top(1);if(N.empty())return cur;float a=winRate(F,L,cur,40,seed+77),b=winRate(F,L,N[0].b,40,seed+77);*before=a;*after=b;return b>a+.006f?N[0].b:cur;}
// single changes until none helps, then a shake (a few pieces torn out) and again; keeps the best
inline Build climb(Fight&F,const Lab&L,Build cur,unsigned long long seed,int steps,float*score=nullptr){float p,q=0;for(int k=0;k<steps;k++){Build d=oneStep(F,L,cur,seed*131+k,&p,&q);if(key(d)==key(cur))break;cur=d;}if(score)*score=winRate(F,L,cur,30,31);return cur;}
// Different lanes are made to use different big pieces at first, because swapping a big piece later costs too much to be tried by luck.
inline Lab forced(const Lab&L,int lane){Lab M=L;if(lane==0||!L.must.empty())return M;vector<int>b;for(int i:L.inv)if(IT[i].cells.size()>=3)b.push_back(i);sort(b.begin(),b.end(),[](int a,int c){return IT[a].cells.size()>IT[c].cells.size();});int n=b.size();if(!n)return M;Rng g(lane*37);M.must={b[(lane-1)%n]};int c=IT[M.must[0]].cells.size();for(int t=0;t<8&&(int)M.must.size()<2+lane/ n;t++){int k=b[g.i(n)];if(find(M.must.begin(),M.must.end(),k)==M.must.end()&&c+(int)IT[k].cells.size()<L.slots/2){M.must.push_back(k);c+=IT[k].cells.size();}}return M;}
inline int foeRound(int r){return r<=6?4:r<=12?9:15;}
inline vector<Board> readFoes(istream&q,int round){vector<Board>O;int r;string l;while(q>>r&&getline(q,l)){if(r!=foeRound(round))continue;Build b=parseBuild(l);b.hp=0;Board x;if(compileBoard(b,x))O.push_back(x);}return O;}
#ifndef __wasm__
inline vector<Board> foesFor(int round){ifstream q("data/foes.txt");return readFoes(q,round);}
// rounds of parallel search: many short lanes, then fewer and longer ones from the best boards so far
inline Build solve(const Lab&L,const Build&start,unsigned long long seed,double secs,int budget=22000,int lanes=4,int wide=16){auto t0=chrono::steady_clock::now();auto el=[&]{return chrono::duration<double>(chrono::steady_clock::now()-t0).count();};useful(0,0); // the shared link table is sized before threads start
 vector<Build>B;double last=0;for(int r=0;r<2||el()+last*1.05<secs;r++){double a=el();int m=r==0?wide:r==1?lanes:lanes;vector<Build>X(m);vector<float>s(m);par(m,[&](int k,Fight&F){unsigned long long sd=seed*1000+r*50+k;if(r==0){bool own=!start.v.empty()&&k%2==0;Lab M=own?L:forced(L,k);X[k]=own?(k==0?start:improve(F,L,start,sd,budget/8)):improve(F,M,Build(),sd,budget/3);s[k]=k==0&&own?9:winRate(F,L,X[k],30,31);return;}
    Build c=B[k%B.size()];if(r>1&&k){Rng g(sd);Filler K(L,g);for(int t=0,z=0;t<200&&z<1+k%3;t++){Build n=c;if(K.change(n)&&key(n)!=key(c)){c=n;z++;}}}X[k]=climb(F,L,c,sd,r==1?8:6,&s[k]);});
  if(r>1){X.push_back(B[0]);s.push_back(0);Fight*F=new Fight;s.back()=winRate(*F,L,B[0],30,31);delete F;m++;}
  vector<int>o(m);for(int i=0;i<m;i++)o[i]=i;sort(o.begin(),o.end(),[&](int a,int b){return s[a]>s[b];});B.clear();for(int k=0;k<(r==0?lanes:r==1?2:1);k++)B.push_back(X[o[k]]);last=el()-a;if(getenv("V")){printf("     round %d %.1fs ",r,el());for(int k:o)printf(" %.1f",100*s[k]);puts("");}}return B[0];}
inline string readLine(const char*f,int k){ifstream q(f);string l;while(k-->=0)getline(q,l);size_t z=l.rfind('|');return z==string::npos?l:l.substr(z+1);}
#endif
