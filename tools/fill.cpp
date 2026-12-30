// "Here is my storage, lay out the best full board": picks which items to use AND where they go, with every bag slot filled.
// usage: fill <file with one bag line and one item line> <seconds> ... an optional third line is a layout to polish <base health before the hero bonus>
#include "../src/league.hpp"
#include <chrono>
vector<Item> IT;vector<array<Shape,4>>SH;Par PR;
int main(int c,char**v){loadAllLevels("data/");mkShapes();ifstream f(v[1]);string bagL,itemL;getline(f,bagL);getline(f,itemL);string startL;getline(f,startL);double secs=atof(v[2]);float hp=atof(v[3]);Build base=parseBuild(bagL);vector<int>inv;{istringstream q(itemL);string t;while(q>>t){int i=itemFor(t,"");if(i<0){printf("unknown %s\n",t.c_str());return 1;}i=itemFor(t,lvlSfx(lvlOf(base,i)));inv.push_back(i);}}
 // is this multiset of items available?
 auto legal=[&](const vector<Placed>&p){map<int,int>n;for(int i:inv)n[i]++;for(auto&q:p){auto it=n.find(q.it);if(it==n.end()||--it->second<0)return false;}return true;};
 vector<int>must;if(const char*e=getenv("MUST")){istringstream q(e);string t;while(q>>t){int i=itemFor(t,"");must.push_back(itemFor(t,lvlSfx(lvlOf(base,i))));}}
 auto okMust=[&](const vector<Placed>&p){for(int m:must){bool h=false;for(auto&q:p)h|=q.it==m;if(!h)return false;}return true;};
 vector<int>all=inv;
 // opponents: real boards and evolved ones, at typical item levels; every third is held out
 vector<Board>T,H,P;int k=0;auto add=[&](Build b,const char*lv){if(lv)readToken(b,lv);b.hp=0;Board x;if(!compileBoard(b,x))return;if(b.hero==4)P.push_back(x);(k++%3==2?H:T).push_back(x);};
 for(auto&r:loadBoards("data/fights.txt"))if(r.name.find("crow")==string::npos)add(r.b,nullptr);for(auto&r:loadBoards("data/boards.txt"))add(r.b,"level:10/5");{ifstream q("data/field_15.txt");string l;while(getline(q,l))add(parseBuild(l),"level:10/5");}
 printf("%zu training, %zu held-out opponents, %zu of them Pepper\n",T.size(),H.size(),P.size());
 Build bb=base;int bag[GH][GW],g0[GH][GW];layout(bb,g0,bag);int cells=0;for(auto&r:bag)for(int x:r)cells+=x>=0;printf("%d slots\n",cells);
 struct Res{float s;Build b;};vector<Res>R(6);auto t0=chrono::steady_clock::now();
 par(6,[&](int ch,Fight&F){Rng g(ch*7919+3);auto t1=chrono::steady_clock::now();double lim=secs/3;auto el=[&]{return chrono::duration<double>(chrono::steady_clock::now()-t1).count();};
  auto fits=[&](const Placed&q,int G[GH][GW],bool overlap){for(auto&z:SH[q.it][q.r].c){int y=q.y+z.first,x=q.x+z.second;if(y<0||x<0||y>=GH||x>=GW||bag[y][x]<0)return false;if(!overlap&&G[y][x]>=0)return false;}return true;};
  auto grid=[&](const vector<Placed>&p,int G[GH][GW]){memset(G,-1,sizeof(int)*GH*GW);for(size_t i=0;i<p.size();i++)for(auto&z:SH[p[i].it][p[i].r].c)G[p[i].y+z.first][p[i].x+z.second]=i;};
  // fill every hole with whatever is still in storage, bigger pieces tried first now and then
  auto fill=[&](vector<Placed>&p){int G[GH][GW];grid(p,G);for(int y=0;y<GH;y++)for(int x=0;x<GW;x++)if(bag[y][x]>=0&&G[y][x]<0){bool done=false;for(int t=0;t<60&&!done;t++){int it=all[g.i(all.size())];if(t<20&&IT[it].cells.size()<2)continue;for(int r0=g.i(4),r=0;r<4&&!done;r++){Placed q{it,0,0,(r0+r)%4};for(auto&z:SH[it][q.r].c){q.y=y-z.first;q.x=x-z.second;if(!fits(q,G,false))continue;p.push_back(q);if(!legal(p)){p.pop_back();break;}for(auto&w:SH[it][q.r].c)G[q.y+w.first][q.x+w.second]=p.size()-1;done=true;break;}}}if(!done)return false;}return true;};
  int reps=startL.empty()?1:5;Build cur=base,n;if(!startL.empty())cur=parseBuild(startL);else while(true){cur.v.clear();for(int t=0;t<300;t++){int it=all[g.i(all.size())];if(IT[it].cells.size()<2)continue;Placed q{it,g.i(GW),g.i(GH),g.i(4)};int G[GH][GW];grid(cur.v,G);if(!fits(q,G,false))continue;cur.v.push_back(q);if(!legal(cur.v))cur.v.pop_back();}if(fill(cur.v)&&cur.v.size()<=MAXI&&okMust(cur.v))break;}
  Board cb,nb;compileBoard(cur,cb);unsigned long long sd=1;float cs=fightAll(F,cb,T,hp,reps,sd);Res best{-1,cur};int z=0;while(el()<lim){float u=el()/lim;if(z++%60==0){sd=g.n()>>8;cs=fightAll(F,cb,T,hp,reps,sd);}
   n=cur;int m=g.i(10);if(m<3&&n.v.size()>1){int i=g.i(n.v.size()),j=g.i(n.v.size());if(i==j)continue;if(IT[n.v[i].it].cells.size()==IT[n.v[j].it].cells.size()){swap(n.v[i].it,n.v[j].it);if(!fits(n.v[i],g0,true)||!fits(n.v[j],g0,true))continue;int G[GH][GW];memset(G,-1,sizeof G);bool ok=true;for(size_t a=0;a<n.v.size()&&ok;a++)for(auto&w:SH[n.v[a].it][n.v[a].r].c){int&o=G[n.v[a].y+w.first][n.v[a].x+w.second];if(o>=0)ok=false;o=a;}if(!ok)continue;}else continue;}
   else if(m<4){int i=g.i(n.v.size());n.v[i].r=(n.v[i].r+1+g.i(3))%4;if(!fits(n.v[i],g0,true))continue;}
   else{int it=all[g.i(all.size())];Placed q{it,g.i(GW),g.i(GH),g.i(4)};if(g.i(2)){int i=g.i(n.v.size());q=n.v[i];n.v.erase(n.v.begin()+i);if(g.i(2)){q.x+=g.i(3)-1;q.y+=g.i(3)-1;}else{q.x=g.i(GW);q.y=g.i(GH);}if(g.i(2))q.r=g.i(4);}if(!fits(q,g0,true))continue;n.v.insert(n.v.begin(),q);}
   // whatever the first pieces cover goes back to storage
   {int G[GH][GW];memset(G,-1,sizeof G);vector<Placed>k2;int st=0;if(m==3){st=0;}for(size_t a=0;a<n.v.size();a++){bool ok=fits(n.v[a],G,false);if(!ok)continue;k2.push_back(n.v[a]);if(!legal(k2)){k2.pop_back();continue;}for(auto&w:SH[n.v[a].it][n.v[a].r].c)G[n.v[a].y+w.first][n.v[a].x+w.second]=k2.size()-1;}(void)st;n.v=k2;}
   if(!fill(n.v)||!okMust(n.v)||n.v.size()>MAXI||!compileBoard(n,nb))continue;float s=fightAll(F,nb,T,hp,reps,sd),Tm=reps>1?.004f*(1-u)+.0005f:.03f*(1-u)*(1-u)+.0015f;if(s>=cs||g.u()<expf((s-cs)/Tm)){cur=n;cb=nb;cs=s;if((reps>1||u>.6f)&&z%3==0){float q=fightAll(F,cb,T,hp,reps>1?20:6,777);if(q>best.s){best={q,cur};}}}}
  if(best.s<0)best={fightAll(F,cb,T,hp,6,777),cur};R[ch]=best;printf("chain %d: %d layouts tried, score %.3f\n",ch,z,best.s);fflush(stdout);});
 Fight F;for(auto&r:R){Board x;compileBoard(r.b,x);float a,b,p;fightAll(F,x,T,hp,60,4242,&a);fightAll(F,x,H,hp,60,4242,&b);fightAll(F,x,P,hp,60,4242,&p);printf("RESULT train %.1f%% heldout %.1f%% pepper %.1f%% items %zu | %s\n",100*a,100*b,100*p,r.b.v.size(),ser(r.b).c_str());}}
