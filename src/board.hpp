#pragma once
// Board layer: 6x9 grid, bags first, then items that must sit fully on bag cells.
#include "engine.hpp"
#include <sstream>
#include <unordered_map>
enum{BNONE,BMED,BSTAM,BARMOR,BBOLST,BFANNY,BCRIT,BCAST,BDRIFT,BTRAWL,BHERO,BRAD,BSHAD};
inline int idOf(const string&k){static unordered_map<string,int>m;static size_t n=0;if(n!=IT.size()){m.clear();for(size_t i=0;i<IT.size();i++)m.emplace(IT[i].k,i);n=IT.size();}auto it=m.find(k);return it==m.end()?-1:it->second;}
inline string layout(const Build&b,int g[GH][GW],int bg[GH][GW]){
 memset(g,-1,sizeof(int)*GH*GW);memset(bg,-1,sizeof(int)*GH*GW);
 for(size_t i=0;i<b.bags.size();i++){const Placed&p=b.bags[i];for(auto&c:SH[p.it][p.r].c){int y=p.y+c.first,x=p.x+c.second;if(y<0||x<0||y>=GH||x>=GW)return "bag off board: "+IT[p.it].k;if(bg[y][x]>=0)return "bags overlap: "+IT[p.it].k;bg[y][x]=i;}}
 for(size_t i=0;i<b.v.size();i++){const Placed&p=b.v[i];for(auto&c:SH[p.it][p.r].c){int y=p.y+c.first,x=p.x+c.second;if(y<0||x<0||y>=GH||x>=GW||bg[y][x]<0)return "item not in a bag: "+IT[p.it].k;if(g[y][x]>=0)return "items overlap: "+IT[p.it].k;g[y][x]=i;}}
 return b.v.size()>(size_t)MAXI?"too many items":"";}
inline string whyIllegal(const Build&b){int g[GH][GW],bg[GH][GW];return layout(b,g,bg);}
inline bool compileBoard(const Build&b,Board&o){
 static thread_local int g[GH][GW],bg[GH][GW];if(!layout(b,g,bg).empty())return false;
 o.hero=b.hero;o.n=b.v.size();o.gold=o.cells=0;o.stamMax=PR.stamMax;o.dArmor=o.dLuck=o.dMhp=o.dBlind=0;o.lvHeal=o.lvRec=o.lvMhp=o.lvHaste=o.lvLuck=o.lvArmor=o.lvMana=0;const bool L=PR.maxLvl;
 for(auto&p:b.bags){int k=IT[p.it].bag;o.gold+=IT[p.it].gold;if(k==BSTAM)o.stamMax+=1;if(k==BARMOR)o.dArmor+=L?26:6;if(L){if(k==BMED)o.lvHeal+=4;if(k==BSTAM)o.lvRec+=.1f;if(k==BBOLST)o.lvMhp+=6;if(k==BFANNY)o.lvHaste+=1;if(k==BCRIT)o.lvLuck+=1;}}
 for(int i=0;i<o.n;i++){const Placed&p=b.v[i];const Item&t=IT[p.it];const Shape&q=SH[p.it][p.r];CI&c=o.c[i];c.it=p.it;c.nl=c.empt=c.inside=0;c.sp=c.cc=0;c.bol=c.trawl=false;o.gold+=t.gold;o.cells+=q.c.size();
  int seen[24],ns=0;bool fish=t.tm&4096,sea=fish||t.k.find("crab")!=string::npos||t.k.find("lobster")!=string::npos;
  for(auto&z:q.c){int w=bg[p.y+z.first][p.x+z.second];bool d=false;for(int j=0;j<ns;j++)d|=seen[j]==w;if(d||ns>=24)continue;seen[ns++]=w;   // an item counts as inside a bag once, if any of its cells is
   switch(IT[b.bags[w].it].bag){case BFANNY:c.sp+=10;break;case BCRIT:c.cc+=10;break;case BBOLST:c.bol=true;break;
    case BCAST:if(fish){c.sp+=5;o.dLuck+=1;if(L)o.lvLuck+=1;}break;case BDRIFT:if(sea)c.sp+=20;if(fish){o.dMhp+=5;if(L)o.lvMhp+=8;}break;case BTRAWL:if(sea){c.sp+=60;c.trawl=true;}break;
    case BHERO:c.inside|=1;if(L){int h=o.hero;if(h==1)o.lvHaste+=1;else if(h==2)o.lvMana+=1;else if(h==4||h==8)o.lvMhp+=4;else if(h==5)o.lvArmor+=4;else if(h==6)o.lvMhp+=5;}if(o.hero==1&&(t.tm&65536))o.dBlind+=t.mult;break;case BSHAD:c.inside|=1;break;case BRAD:c.inside|=2;break;}}
  for(auto&z:q.s){int y=p.y+z.first,x=p.x+z.second;if(y<0||x<0||y>=GH||x>=GW)continue;int k=g[y][x];if(k<0){c.empt+=bg[y][x]>=0;continue;}if(k==i)continue;bool d=false;for(int j=0;j<c.nl;j++)d|=c.l[j]==k;if(!d&&c.nl<24)c.l[c.nl++]=k;}}
 return true;}
const char*const HERO[]={"","Nymphedora","Chana","Mycella","Pepper","Ronan","Morrow","Sage","Harkon"};
inline int heroId(const string&h){for(int i=1;i<9;i++)if(h==HERO[i])return i;return 0;}
inline string norm(const string&s){string o;for(char c:s)if(isalnum((unsigned char)c))o+=tolower(c);return o;}
struct Named{string name,kind,patch;Build b;};
#ifndef __wasm__
// "@name id Hero patch kind [transposed]" then "item@row,col[,degrees clockwise]"
inline vector<Named> loadBoards(const char*fn){vector<Named>R;ifstream f(fn);string l;unordered_map<string,int>N;for(size_t i=0;i<IT.size();i++)N.emplace(norm(IT[i].k),i);bool tr=false;
 while(getline(f,l)){if(l.empty()||l[0]=='#')continue;istringstream q(l);string t;if(l[0]=='@'){Named n;string h,id;q>>n.name>>id>>h>>n.patch>>n.kind;n.name=n.name.substr(1);tr=!!(q>>t);n.b.hero=heroId(h);R.push_back(n);continue;}
  while(q>>t){size_t a=t.find('@');auto it=N.find(norm(t.substr(0,a)));int r=0,c=0,d=0;sscanf(t.c_str()+a+1,"%d,%d,%d",&r,&c,&d);if(tr)swap(r,c);if(it==N.end()){continue;}Placed p{it->second,c,r,d/90%4};(IT[p.it].bag?R.back().b.bags:R.back().b.v).push_back(p);}}
 return R;}
#endif
