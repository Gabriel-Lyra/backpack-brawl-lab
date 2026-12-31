#pragma once
// Whole runs: shop, craft, lay out, fight, repeat, until out of lives or 15 wins.
#include "run.hpp"
struct Plan{string name;int hero;Build b[3];};  // targets for rounds 1-4, 5-9, 10+
inline int stageOf(int r){return r<=4?0:r<=9?1:2;}
struct League{const Econ&E;vector<Build>field[3];vector<vector<int>>part; // part[it][k]: the item with only k ingredients absorbed
 League(const Econ&e,const string&dir="data/",const string&tag=""):E(e){int R[3]={4,9,15};for(int k=0;k<3;k++){ifstream f(dir+"field_"+tag+to_string(R[k])+".txt");string l;while(getline(f,l)){Build b=parseBuild(l);Board x;if(compileBoard(b,x))field[k].push_back(b);}}parts();}
 void parts(){part.assign(E.absorb.size(),{});for(size_t it=0;it<E.absorb.size();it++){string k=IT[it].k;for(size_t n=0;n<E.absorb[it].size();n++){int v;if(n==0){v=idOf(k+"+nothing");if(v<0){Item x=IT[it];x.k=k+"+nothing";x.ab.clear();v=IT.size();IT.push_back(x);mkShapes(v);}}else{string t=k;for(size_t j=0;j<n;j++)t+="+"+IT[E.absorb[it][j]].k;v=itemFor(t,"");}part[it].push_back(v);}}}
 // the board as it fights: items that absorb hold only what they have been fed so far
 Build fed(const Run&r,Build b)const{map<int,int>seen;for(auto&p:b.v)if(p.it<(int)part.size()&&!part[p.it].empty()){int k=r.fills(p.it,seen[p.it]++);if(k<(int)part[p.it].size())p.it=part[p.it][k];}return b;}
 // Opponents are boards recorded from other bots' own runs at the same round, like the real ladder.
 vector<vector<Board>>ghost;
 void makeGhosts(int runs,unsigned long long seed=1){ghost.assign(19,{});Rng g(seed);for(int n=0;n<runs;n++){int h=1+n%6;Build t[3];bool ok=true;for(int k=0;k<3;k++){vector<int>o;for(size_t i=0;i<field[k].size();i++){const Build&b=field[k][i];if(b.hero==h&&E.luck(b,k==0?4:k==1?9:15)<=12&&!b.v.empty())o.push_back(i);}if(o.empty()){ok=false;break;}t[k]=field[k][o[g.i(o.size())]];}if(!ok)continue;
   Run r(E,h,g);Itemizer I(E,h,budgetFor(E,15));Build cur;while(r.round<=18){int k=stageOf(r.round);r.want=wants(t[k]);r.shopPhase();if(r.missing().empty()&&k<2){r.want=wants(t[k+1]);r.shopPhase2();r.want=wants(t[k]);}r.fill();cur=arrange(r,I,t[k],cur,g);Board x;if(!cur.v.empty()&&compileBoard(fed(r,cur),x))ghost[r.round].push_back(x);r.endRound();}}}
 // training opponents: `per` recorded boards per hero from around this round, so there is always someone beatable
 vector<Board>sparring(int round,int per,Rng&g)const{vector<Board>O;for(int h=1;h<7;h++){vector<const Board*>c;for(int r=max(1,round-1);r<=min(18,round+1);r++)for(auto&b:ghost[r])if(b.hero==h&&b.n>0)c.push_back(&b);for(int i=0;i<per&&!c.empty();i++){int k=g.i(c.size());O.push_back(*c[k]);c[k]=c.back();c.pop_back();}}return O;}
 // an opponent this round could afford: a field board trimmed to the income so far
 Board foe(int round,Rng&g)const{int k=stageOf(round);Build b=field[k][g.i(field[k].size())];int cap=E.goldBy(round);while(b.v.size()>1&&E.cost(b)>cap)b.v.erase(b.v.begin()+g.i(b.v.size()));if(round<9)for(size_t i=0;i<b.v.size();)if(IT[b.v[i].it].rar==5)b.v.erase(b.v.begin()+i);else i++;if(round<5)for(size_t i=0;i<b.v.size();)if(IT[b.v[i].it].rar==6)b.v.erase(b.v.begin()+i);else i++;Board x;compileBoard(b,x);return x;}
 static map<int,int>wants(const Build&b){map<int,int>w;for(auto*q:{&b.bags,&b.v})for(auto&p:*q)w[p.it]++;return w;}
 // lay out what is owned: bags on the plan's slots first, then the items the plan values, then the rest
 Build arrange(const Run&r,const Itemizer&I,const Build&tgt,const Build&prev,Rng&g)const{Build b;b.hero=r.hero;vector<int>o=r.own;auto take=[&](int it){auto p=find(o.begin(),o.end(),it);if(p==o.end())return false;o.erase(p);return true;};auto ok=[&](const Placed&s){for(auto&z:SH[s.it][s.r].c){int y=s.y+z.first,x=s.x+z.second;if(y<0||x<0||y>=GH||x>=GW||I.covered(b,y,x))return false;}return true;};
  for(auto*src:{&tgt.bags,(const vector<Placed>*)&I.slots})for(auto&s:*src)if(ok(s)&&count(o.begin(),o.end(),s.it)){take(s.it);b.bags.push_back(s);}
  for(size_t i=0;i<o.size();){int it=o[i];if(!IT[it].bag){i++;continue;}bool d=false;for(int ro=0;ro<2&&!d;ro++)for(int y=0;y<GH&&!d;y++)for(int x=0;x<GW&&!d;x++){Placed s{it,x,y,ro};if(ok(s)){b.bags.push_back(s);d=true;}}o.erase(o.begin()+i);}
  if(r.relic>=0)o.push_back(r.relic);if(r.unique>=0)o.push_back(r.unique);int cells=0;for(auto&p:b.bags)cells+=IT[p.it].cells.size();map<int,int>w=wants(tgt);stable_sort(o.begin(),o.end(),[&](int a,int c){auto v=[&](int i){return (w.count(i)?1000:0)+(IT[i].rar>=5?500:0)+IT[i].gold*10/(int)IT[i].cells.size()+IT[i].gold;};return v(a)>v(c);});
  for(int it:o){int n=IT[it].cells.size();if(n>cells||b.v.size()>=36)continue;cells-=n;Placed p{it,0,0,0};for(auto*q:{&prev.v,&tgt.v}){bool d=false;for(auto&z:*q)if(z.it==it){bool used=false;for(auto&y:b.v)used|=y.it==it&&y.x==z.x&&y.y==z.y;if(!used){p=z;d=true;break;}}if(d)break;}b.v.push_back(p);}
  if(!b.v.empty())I.refit(b,g,6000);return b;}
 struct Result{int wins,rounds;vector<char>w;vector<float>done;};
 Result play(Fight&f,const Plan&P,Rng&g,int lives=5,Build*last=nullptr)const{Run r(E,P.hero,g);Itemizer*I[3];int R[3]={4,9,15};for(int k=0;k<3;k++)I[k]=new Itemizer(E,P.hero,budgetFor(E,R[k]));Result o{0,0,{},{}};Build cur;r.later=wants(P.b[2]);
  while(lives>0&&o.wins<15&&r.round<=18){int k=stageOf(r.round);r.want=wants(P.b[k]);r.shopPhase();
   if(r.missing().empty()&&k<2){r.want=wants(P.b[k+1]);r.shopPhase2();r.want=wants(P.b[k]);}r.fill();   // this stage is complete: start on the next
   {float t=0,h=0;auto m=r.missing();for(auto&w:P.b[k].v)t+=E.leaf[w.it].size();for(auto&x:m)h+=x.second;o.done.push_back(1-min(1.f,h/max(1.f,t)));}
   Board a;Build b=arrange(r,*I[k],P.b[k],cur,g);cur=b;if(!compileBoard(fed(r,b),a)){lives--;o.w.push_back(0);r.endRound();continue;}Board e=ghost.empty()?foe(r.round,g):ghost[r.round][g.i(ghost[r.round].size())];bool win=f.go(a,e,E.R[r.round-1].hp,g.n()>>9)>.5f;o.w.push_back(win);o.rounds=r.round;if(win)o.wins++;else lives--;r.endRound();}
  if(last)*last=cur;for(auto*x:I)delete x;return o;}
};
