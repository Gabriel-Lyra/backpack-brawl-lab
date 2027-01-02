#pragma once
// Board layer: 6x9 grid, bags first, then items that must sit fully on bag cells.
#include "engine.hpp"
#include <sstream>
#include <unordered_map>
enum{BNONE,BMED,BSTAM,BARMOR,BBOLST,BFANNY,BCRIT,BCAST,BDRIFT,BTRAWL,BHERO,BRAD,BSHAD,BTOOL};
inline int idOf(const string&k){static unordered_map<string,int>m;static size_t n=0;if(n!=IT.size()){m.clear();for(size_t i=0;i<IT.size();i++)m.emplace(IT[i].k,i);n=IT.size();}auto it=m.find(k);return it==m.end()?-1:it->second;}
inline string baseName(const string&k){size_t a=k.find('#');if(a==string::npos)return k;size_t e=k.find_first_of("+*",a);return k.substr(0,a)+(e==string::npos?"":k.substr(e));}
// "head-chef-s-skewer+coconut+spice": that item, having absorbed exactly those. Made on first use.
// Item levels 1 to 20 (suffix "#1".."#19"): level abilities and stats grow evenly, so any level lies on the line through mid and max.
// At max level "100% chance" has no roll, so a roll in `a` with no partner in `b` counts as heading for 100%.
inline bool lineUp(vector<Act>*o,const vector<Act>&a,const vector<Act>&b,float u,size_t i=0,size_t j=0){if(i==a.size())return j==b.size();
 if(j<b.size()&&a[i].op==b[j].op&&lineUp(o,a,b,u,i+1,j+1)){if(o){(*o)[i].lo=a[i].lo+(b[j].lo-a[i].lo)*u;(*o)[i].hi=a[i].hi+(b[j].hi-a[i].hi)*u;}return true;}
 if(a[i].op==0&&lineUp(o,a,b,u,i+1,j)){if(o)(*o)[i].lo=(*o)[i].hi=a[i].lo+(100-a[i].lo)*u;return true;}return false;}
inline bool alignLevels(const Item&M,const Item&X,Item*o=nullptr,float u=0){if(M.tr.size()!=X.tr.size())return false;bool ok=lineUp(o?&o->ab:nullptr,M.ab,X.ab,u)&lineUp(o?&o->ing:nullptr,M.ing,X.ing,u);for(size_t i=0;i<M.tr.size();i++)ok&=lineUp(o?&o->tr[i].a:nullptr,M.tr[i].a,X.tr[i].a,u);return ok;}
inline void ensureLevel(const string&base,const string&sfx){if(sfx.size()<2||!isdigit(sfx[1])||idOf(base+sfx)>=0)return;int m=idOf(base+"#mid"),x=idOf(base+"#max");if(m<0||x<0)return;const Item&M=IT[m],&X=IT[x];float u=atof(sfx.c_str()+1)/10-1;Item o=M;o.k=base+sfx;auto L=[&](float&v,float a,float b){v=a+(b-a)*u;};
 L(o.lo,M.lo,X.lo);L(o.hi,M.hi,X.hi);L(o.cd,M.cd,X.cd);L(o.acc,M.acc,X.acc);L(o.st,M.st,X.st);L(o.cc,M.cc,X.cc);L(o.cdm,M.cdm,X.cdm);
 {Item m=M,x=X;alignLevels(m,x,&o,u);}
 IT.push_back(o);mkShapes(IT.size()-1);}
inline float lvlFrac(const string&l){if(l=="max")return 1;if(l=="mid")return .5f;int n=atoi(l.c_str());return n<=1?0:min(n,20)/20.f;}
inline string lvlName(float l){if(l<=0)return "1";if(l>=1)return "max";if(l==.5f)return "mid";return to_string((int)lround(l*20));}
inline string lvlSfx(float l){return l<=0?"":"#"+lvlName(l);}
// one level for the board, and optionally a second one for Legendary cards and rarer
inline float lvlOf(const Build&b,int it){return b.lvl2>=0&&IT[it].rar>=3&&!IT[it].bag?b.lvl2:b.lvl;}
// "veiled-sporecap-cape*11": as it is after 11 shops. Without a number the items that grow are taken at 6 shops. Checked on a real
// fight: 4 starred Fungus after 11 shops gave 4 x (30 + 11 x 16) max health, to the point.
inline int grown(int i,int n){if(i<0)return i;string k=IT[i].k+"*"+to_string(n);int j=idOf(k);if(j>=0)return j;Item x=IT[i];x.k=k;const bool cape=k.rfind("veiled-sporecap-cape",0)==0,slug=k.rfind("fleshfeeder-slug",0)==0;if(!cape&&!slug)return i;
 for(auto&t:x.tr)for(auto&a:t.a){if(a.op==2&&a.res==MHP)a.lo=a.hi=cape?30+16*n:30*n;if(slug&&a.op==5)a.lo=a.hi=7*n;}IT.push_back(x);mkShapes(IT.size()-1);return IT.size()-1;}
inline int itemFor(const string&tok0,const string&sfx){size_t w=tok0.find('*');if(w!=string::npos)return grown(itemFor(tok0.substr(0,w),sfx),atoi(tok0.c_str()+w+1));const string&tok=tok0;size_t a=tok.find('+');string base=tok.substr(0,a),rest=a==string::npos?"":tok.substr(a);ensureLevel(base,sfx);int i=idOf(base+sfx+rest);if(i>=0)return i;i=idOf(base+sfx);if(i<0)i=idOf(base+rest);if(i<0)i=idOf(base);if(i<0||rest.empty())return i;if(IT[i].ab.empty())return i;
 Item x=IT[i];x.k=base+sfx+rest;x.ab.clear();istringstream q(rest.substr(1));string g;while(getline(q,g,'+')){int j=idOf(g);if(j>=0)x.ab.insert(x.ab.end(),IT[j].ing.begin(),IT[j].ing.end());}if(x.ab.empty())return i;IT.push_back(x);mkShapes(IT.size()-1);return IT.size()-1;}
inline bool readToken(Build&b,const string&t){ // board text: item[+absorbed...]@row,col[,degrees], boon:name=value, level:1..20|mid|max, level:8/3 (3 for Legendary and rarer), hero-level:N, health:N
 if(t.rfind("level:",0)==0){string l=t.substr(6);size_t z=l.find('/');b.lvl=lvlFrac(l.substr(0,z));b.lvl2=z==string::npos?-1:lvlFrac(l.substr(z+1));for(auto*q:{&b.bags,&b.v})for(auto&p:*q)p.it=itemFor(baseName(IT[p.it].k),lvlSfx(lvlOf(b,p.it)));return true;}
 if(t.rfind("hero-level:",0)==0){b.hl=atoi(t.c_str()+11);return true;}if(t.rfind("health:",0)==0){b.hp=atof(t.c_str()+7);return true;}
 if(t.rfind("boon:",0)==0){size_t e=t.find('=');b.boons.push_back({t.substr(5,e-5),(float)atof(t.c_str()+e+1)});return true;}
 size_t a=t.find('@');int r=0,c=0,d=0;if(a==string::npos)return false;sscanf(t.c_str()+a+1,"%d,%d,%d",&r,&c,&d);int i=itemFor(t.substr(0,a),lvlSfx(b.lvl));if(i<0)return false;if(b.lvl2>=0)i=itemFor(t.substr(0,a),lvlSfx(lvlOf(b,i)));(IT[i].bag?b.bags:b.v).push_back({i,c,r,d/90%4});return true;}
inline Build parseBuild(const string&l){istringstream q(l);Build b;q>>b.hero;string t;while(q>>t)readToken(b,t);return b;}
inline string layout(const Build&b,int g[GH][GW],int bg[GH][GW]){
 memset(g,-1,sizeof(int)*GH*GW);memset(bg,-1,sizeof(int)*GH*GW);
 for(size_t i=0;i<b.bags.size();i++){const Placed&p=b.bags[i];for(auto&c:SH[p.it][p.r].c){int y=p.y+c.first,x=p.x+c.second;if(y<0||x<0||y>=GH||x>=GW)return "bag off board: "+IT[p.it].k;if(bg[y][x]>=0)return "bags overlap: "+IT[p.it].k;bg[y][x]=i;}}
 for(size_t i=0;i<b.v.size();i++){const Placed&p=b.v[i];for(auto&c:SH[p.it][p.r].c){int y=p.y+c.first,x=p.x+c.second;if(y<0||x<0||y>=GH||x>=GW||bg[y][x]<0)return "item not in a bag: "+IT[p.it].k;if(g[y][x]>=0)return "items overlap: "+IT[p.it].k;g[y][x]=i;}}
 return b.v.size()>(size_t)MAXI?"too many items":"";}
const char*const BOON[]={"folded-steel","enhanced-endurance","gambler-s-fortitude","keen-edges","kill-command","mealtime-metabolism","transmutation","silent-knight","rimelock","flash-freeze"};
inline int boonId(const string&k){for(int i=0;i<NBOON;i++)if(k==BOON[i])return i;return -1;}
inline string whyIllegal(const Build&b){int g[GH][GW],bg[GH][GW];return layout(b,g,bg);}
inline bool compileBoard(const Build&b,Board&o){
 PERTHREAD int g[GH][GW],bg[GH][GW];if(!layout(b,g,bg).empty())return false;
 o.hero=b.hero;o.n=b.v.size();o.gold=o.cells=0;o.stamMax=PR.stamMax;o.dArmor=o.dLuck=o.dMhp=o.dBlind=0;o.lvHeal=o.lvRec=o.lvMhp=o.lvHaste=o.lvLuck=o.lvArmor=o.lvMana=0;const float L=b.lvl<0?PR.lvl:b.lvl;for(float&x:o.bo)x=0;for(auto&z:b.boons){int k=boonId(z.k);if(k<0)continue;o.bo[k]=z.val;if(k==BO_FOLDED)o.dArmor+=z.val;if(k==BO_FORT)o.dMhp+=z.val;}
 {int h=b.hl;auto n=[&](int x,int y,int z){return (h>=x)+(h>=y)+(h>=z);};o.hp0=b.hp;o.dMhp+=10*HPX*n(2,11,19);o.hRec=.05f*n(3,8,13);o.dArmor+=10*n(4,12,18)+(b.hero==5&&h>=10?5:0);o.stamMax+=.5f*n(7,14,99);}
 for(auto&p:b.bags){int k=IT[p.it].bag;o.gold+=IT[p.it].gold;if(k==BSTAM)o.stamMax+=1;if(k==BARMOR)o.dArmor+=6+20*L;if(L){if(k==BMED)o.lvHeal+=4*L;if(k==BSTAM)o.lvRec+=.1f*L;if(k==BBOLST)o.lvMhp+=6*L;if(k==BFANNY)o.lvHaste+=1*L;if(k==BCRIT)o.lvLuck+=1*L;}}
 for(int i=0;i<o.n;i++){const Placed&p=b.v[i];const Item&t=IT[p.it];const Shape&q=SH[p.it][p.r];CI&c=o.c[i];c.it=p.it;c.nl=c.empt=c.inside=0;c.sp=c.cc=0;c.bol=c.trawl=c.warm=false;o.gold+=t.gold;o.cells+=q.c.size();
  int seen[24],ns=0;bool fish=t.tm&4096,sea=fish||t.k.find("crab")!=string::npos||t.k.find("lobster")!=string::npos;
  for(auto&z:q.c){int w=bg[p.y+z.first][p.x+z.second];bool d=false;for(int j=0;j<ns;j++)d|=seen[j]==w;if(d||ns>=24)continue;seen[ns++]=w;   // an item counts as inside a bag once, if any of its cells is
   switch(IT[b.bags[w].it].bag){case BFANNY:c.sp+=10;break;case BCRIT:c.cc+=10;break;case BBOLST:c.bol=true;break;
    case BCAST:if(fish){c.sp+=5;o.dLuck+=1;if(L)o.lvLuck+=1*L;}break;case BDRIFT:if(sea)c.sp+=20;if(fish){o.dMhp+=5;if(L)o.lvMhp+=8*L;}break;case BTRAWL:if(sea){c.sp+=60;c.trawl=true;}break;
    case BHERO:c.inside|=1;if(L){int h=o.hero;if(h==1)o.lvHaste+=1*L;else if(h==2)o.lvMana+=1*L;else if(h==4||h==8)o.lvMhp+=4*L;else if(h==5)o.lvArmor+=4*L;else if(h==6)o.lvMhp+=5*L;else if(h==10)o.lvArmor+=4*L;}if(o.hero==1&&(t.tm&65536))o.dBlind+=t.mult;break;case BSHAD:c.inside|=1;break;case BRAD:c.inside|=2;break;}}
  for(auto&z:q.s){int y=p.y+z.first,x=p.x+z.second;if(y<0||x<0||y>=GH||x>=GW)continue;int k=g[y][x];if(k<0){c.empt+=bg[y][x]>=0;continue;}if(k==i)continue;bool d=false;for(int j=0;j<c.nl;j++)d|=c.l[j]==k;if(!d&&c.nl<24)c.l[c.nl++]=k;}}
 for(int i=0;i<o.n;i++)if(IT[o.c[i].it].k.rfind("fur-boots",0)==0)for(int j=0;j<o.c[i].nl;j++)o.c[o.c[i].l[j]].warm=true;
 return true;}
const char*const HERO[]={"","Nymphedora","Chana","Mycella","Pepper","Ronan","Morrow","Sage","Harkon","Dorf","Tink","Zahir"};
inline int heroId(const string&h){for(int i=1;i<12;i++)if(h==HERO[i])return i;return 0;}
inline string norm(const string&s){string o;for(char c:s)if(isalnum((unsigned char)c))o+=tolower(c);return o;}
struct Named{string name,kind,patch;Build b;};
#ifndef __wasm__
// "@name id Hero patch kind [transposed]" then "item@row,col[,degrees clockwise]"
inline vector<Named> loadBoards(const char*fn){vector<Named>R;ifstream f(fn);string l;unordered_map<string,int>N;for(size_t i=0;i<IT.size();i++)if(IT[i].k.find_first_of("#+")==string::npos)N.emplace(norm(IT[i].k),i);bool tr=false;
 while(getline(f,l)){if(l.empty()||l[0]=='#')continue;istringstream q(l);string t;if(l[0]=='@'){Named n;string h,id;q>>n.name>>id>>h>>n.patch>>n.kind;n.name=n.name.substr(1);tr=!!(q>>t);n.b.hero=heroId(h);R.push_back(n);continue;}
  while(q>>t){Build&B=R.back().b;size_t a=t.find('@');if(a==string::npos){readToken(B,t);continue;}size_t pl=min(t.find_first_of("+*"),a);auto it=N.find(norm(t.substr(0,pl)));if(it==N.end())continue;int r=0,c=0,d=0;sscanf(t.c_str()+a+1,"%d,%d,%d",&r,&c,&d);if(tr)swap(r,c);readToken(B,IT[it->second].k+t.substr(pl,a-pl)+"@"+to_string(r)+","+to_string(c)+","+to_string(d));}}
 return R;}
#endif
