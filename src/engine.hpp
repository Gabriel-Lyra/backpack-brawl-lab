#pragma once
#ifdef __wasm__
#define PERTHREAD static
#else
#define PERTHREAD static thread_local
#endif
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cmath>
#include <vector>
#include <string>
#include <algorithm>
#include <array>
#include <fstream>
#include <iostream>
using namespace std;
enum{HP,MHP,ARMOR,STAM,MANA,EMP,HASTE,LS,LUCK,REGEN,THORN,DODGE,RESIST,POISON,BLEED,BURN,SLOW,BLIND,CURSE,INSAN,BUFF,DEBUFF,SOUL,STUN,DISABLE,NR};
enum{TPHASE,TEVERY,THIT,TCRIT,TATTACK,TWHENHIT,TWHENCRIT,TSTARHIT,TSTARCRIT,TSTARACT,TSTARCONS,TCONSUME,THPBELOW,TCOUNTER,TAFTER,TAFTERHITS,TONSTUN,TOPPHEAL,TREGENACT,TBURNACT,TFATACT,TSELFHEAL,TPASSIVE,TBAGHIT,TBAGACT,TTHROW,TX,TWHILE,TABS=50};
struct Act{int op,res;float lo,hi;int sk,sm;float sd;int sw;float a;int b;};
struct Trig{int t;float p[4];vector<Act>a;};
struct Item{string k;int pool,rar,gold,comp,tm,mult;float lo,hi,cd,acc,st,cc,cdm;int uses,food,imm,bag;vector<pair<int,int>>cells,stars;vector<Trig>tr;vector<Act>ab,ing;int atk;int trm=0;}; // trm: which kinds of trigger it has, one bit each
extern vector<Item> IT;
inline void loadItemsFrom(istream&f,const string&suffix=""){int n;f>>n;if(suffix.empty())IT.clear();size_t z0=IT.size();IT.resize(z0+n);for(size_t zi=z0;zi<IT.size();zi++){Item&x=IT[zi];f>>x.k>>x.pool>>x.rar>>x.gold>>x.comp>>x.tm>>x.mult>>x.lo>>x.hi>>x.cd>>x.acc>>x.st>>x.cc>>x.cdm>>x.uses>>x.food>>x.imm>>x.bag;int m;f>>m;x.cells.resize(m);for(auto&c:x.cells)f>>c.first>>c.second;f>>m;x.stars.resize(m);for(auto&c:x.stars)f>>c.first>>c.second;f>>m;for(int i=0;i<m;i++){Trig t;f>>t.t;for(int j=0;j<4;j++)f>>t.p[j];int q;f>>q;for(int j=0;j<q;j++){Act a;float v[10];for(int z=0;z<10;z++)f>>v[z];a.op=v[0];a.res=v[1];a.lo=v[2];a.hi=v[3];a.sk=v[4];a.sm=(int)v[5];a.sd=v[6];a.sw=v[7];a.a=v[8];a.b=(int)v[9];t.a.push_back(a);}if(t.t==TABS)x.ab=t.a;else if(t.t==TABS+1)x.ing=t.a;else x.tr.push_back(t);}x.atk=x.hi>0;x.k+=suffix;}}
#ifndef __wasm__
inline void loadItems(const char*fn){ifstream f(fn);loadItemsFrom(f);}
// all three item levels side by side: "dagger", "dagger#mid", "dagger#max"
inline void loadAllLevels(const string&dir){loadItems((dir+"items.txt").c_str());for(const char*l:{"mid","max"}){ifstream f(dir+"items_"+l+".txt");loadItemsFrom(f,string("#")+l);}}
#endif
const int GW=9,GH=6,MAXI=40;
struct Placed{int it,x,y,r;};
// boons the simulator knows; `val` is the number shown on the boon (armor, %, count...)
enum{BO_FOLDED,BO_ENDUR,BO_FORT,BO_EDGES,BO_KILL,BO_METAB,BO_TRANS,BO_SILENT,BO_RIME,BO_FLASH,NBOON};
struct Boon{string k;float val;};
struct Build{int hero=0;vector<Placed>v;float score=0;vector<Placed>bags;vector<Boon>boons;float lvl=-1,lvl2=-1;int hl=0;float hp=0;}; // lvl -1: use the global Par.lvl
// compiled board
struct CI{int it;int nl;short l[24];int inside;int empt;float sp,cc;bool bol,trawl,warm;}; // warm: beside Fur Boots, ignores chill
struct Board{int hero,n;CI c[MAXI];int gold,cells;float stamMax;float dArmor,dLuck,dMhp,dBlind;float lvHeal,lvRec,lvMhp,lvHaste,lvLuck,lvArmor,lvMana;float bo[NBOON];float hp0,hRec;};
struct Rng{unsigned long long s;Rng(unsigned long long x=1):s(x*0x9E3779B97F4A7C15ULL+0x1234567){}inline unsigned long long n(){s^=s<<13;s^=s>>7;s^=s<<17;return s;}inline float u(){return (n()>>40)*(1.f/16777216.f);}inline int i(int k){return (n()>>20)%k;}};
// Fights run at 1.5 times the published health, hero bonus included: (280+10)*1.5=435 at round 9, 570 at 11, 1545 at 21, 1695 at 22 (real fights).
const float HPX=1.5f;
#ifndef DRSTACK
#define DRSTACK false // OPEN: does "reduce damage taken by 5% for 3 seconds" add up when it fires again? Gaebel's fight fits both
#endif
#ifndef CHAIN
#define CHAIN .1f
#endif
struct Par{float critBase=50,luckK=.04f,luckCap=50,stamMax=5,fatA=2,fatG=1.27f,fatPct=.1f;float lvl=0;};
extern Par PR;
// damage of the k-th fatigue tick (one a second from 30s): flat or by max health, whichever is worse.
// Sized on a real fight: 3 and 8 damage after three ticks. The growth rate is still a guess.
inline float fatigueHit(float mhp,int k){return max(PR.fatA,mhp*PR.fatPct/100)*powf(PR.fatG,k);}
struct RT{float prog,cdBase,dB,ccB,cdB,acB,asB,blB,stB,actT;float disT;int uses;int hits;float cdSkip;int kc,kn,u0;float pend,eB;int hpm;float wait;bool rime;int pas;};
struct Sched{float t;int who,it;int kind;int a;float v;const Act*act;int left;};
struct Counter{int i;const Trig*t;float acc,need;};
struct Side{const Board*b;float r[NR];RT x[MAXI];float dr,cdr,invT,stunT,srec;float drT,drV;vector<Counter>cn;float gained[NR],infl[NR];vector<pair<short,short>>inv[MAXI];bool noDecay;float bleedP;float tBleed;float poiP,tPoi,dbAcc;bool regBusy;float dealt[MAXI];float fatEarly;float useOnce;int wq;float metab,trans;int any;}; // any: trigger kinds present on this side
struct Stats{int hits,crits,miss,oos;float blocked,pct,flat,inv,healed,strip,clean,stun;}; // healed: health really restored; strip: buffs taken from the other side; clean: own debuffs removed; stun: seconds inflicted
struct Fight{
 Side s[2];Stats st[2];Rng g;float T;vector<Sched>q;int depth;float curBlock;int curAtk,curDef;bool over;
 inline float U(float a,float b){return a==b?a:a+(b-a)*g.u();}
 static inline bool match(int m,int tm){return (m&(1<<30))||(m&tm);}
 float starCount(int w,int i,int m){Side&S=s[w];const CI&c=S.b->c[i];if(m&(1<<29))return c.empt;if((m&(1<<27)))  {int n=0;for(int j=0;j<c.nl;j++)n+=IT[S.b->c[c.l[j]].it].pool>0;return n;}if(m&(1<<26))return 0;
  float n=0;bool diff=m&(1<<28);int cm=m&((1<<16)|(1<<17)|(1<<18));for(int j=0;j<c.nl;j++){const Item&t=IT[S.b->c[c.l[j]].it];if(!match(m,t.tm))continue;if(diff){bool d=false;for(int k=0;k<j;k++)if(S.b->c[c.l[k]].it==S.b->c[c.l[j]].it)d=true;if(d)continue;}n+=(cm&&(t.tm&cm))?t.mult:1;}return n;}
 float debTot(int w){Side&S=s[w];return S.r[POISON]+S.r[BLEED]+S.r[BURN]+S.r[SLOW]+S.r[BLIND]+S.r[CURSE];}
 float scl(int w,int i,const Act&a){switch(a.sk){case 0:return 1;case 1:return starCount(w,i,a.sm)/a.sd;case 2:{int o=a.sw?1-w:w;float v=a.sm==DEBUFF?debTot(o):a.sm==BUFF?bufKinds(o):s[o].r[a.sm];return max(0.f,v)/a.sd;}case 3:{float v=a.sm==DEBUFF?s[w].infl[POISON]+s[w].infl[BLEED]+s[w].infl[BURN]+s[w].infl[SLOW]+s[w].infl[BLIND]+s[w].infl[CURSE]:s[w].infl[a.sm];return v/a.sd;}case 4:return s[w].gained[a.sm]/a.sd;case 5:return max(0.f,floorf((s[w].r[MHP]-s[1-w].r[MHP])/a.sd));}return 1;}
 float bufKinds(int w){int n=0;for(int r=EMP;r<=THORN;r++)n+=s[w].r[r]>=1;return n;}
 float bufTot(int w){float n=0;for(int r=EMP;r<=THORN;r++)n+=s[w].r[r];return n;}
 void bump(int w,int res,int kind,int src,float amt){Side&S=s[w];if(amt<=0||depth>7)return;for(size_t z=0;z<S.cn.size();z++){Counter&c=S.cn[z];if((int)c.t->p[0]!=res||(int)c.t->p[2]!=kind)continue;int sr=c.t->p[3];if(sr){bool own=src==c.i,st=false;const CI&ci=S.b->c[c.i];for(int j=0;j<ci.nl&&!st;j++)st=ci.l[j]==src;if(sr==1&&!own)continue;if(sr==2&&!st)continue;if(sr==3&&!own&&!st)continue;}
   c.acc+=amt;int lim=0;while(c.acc>=c.need&&lim++<6){c.acc-=c.need;c.need+=(res==ARMOR&&kind==2)?5:(res==ARMOR&&kind==0&&sr==2)?2:(res==MANA||res==BURN)?1:0;trig(w,c.i,c.t->a);}}}
 void heal(int w,float a,int src,bool trig=true){if(a<=0)return;Side&S=s[w];a*=max(0.f,1-S.r[CURSE]/100);float b=S.r[HP];S.r[HP]=min(S.r[MHP],b+a);st[w].healed+=S.r[HP]-b;if(!trig||depth>5)return;
   if(s[1-w].any>>TOPPHEAL&1)for(int i=0;i<s[1-w].b->n;i++)for(auto&t:IT[s[1-w].b->c[i].it].tr)if(t.t==TOPPHEAL&&s[1-w].x[i].uses>0)consume(1-w,i);
   if(!S.regBusy&&(S.any>>TSELFHEAL&1)){S.regBusy=true;for(int i=0;i<S.b->n;i++)for(auto&t:IT[S.b->c[i].it].tr)if(t.t==TSELFHEAL)for(auto&z:t.a)S.r[HP]=min(S.r[MHP],S.r[HP]+z.lo);S.regBusy=false;}}
 int rndBuff(){return MANA+g.i(7);} int rndDeb(){return POISON+g.i(7);}
 void gain(int w,int res,float a,int src,float dur=0){if(a<=0)return;Side&S=s[w];
   if(res==HP){heal(w,a,src);return;} if(res==BUFF){int n=(int)(a+g.u());if(n>40)n=40;for(int i=0;i<n;i++)gain(w,rndBuff(),1,src);return;}
   if(res==MHP){a*=max(0.f,1-S.r[CURSE]/100);S.r[MHP]+=a;S.r[HP]+=a;}
   else if(res==STAM){S.r[STAM]=min(S.b->stamMax,S.r[STAM]+a);if(S.b->bo[BO_METAB]>0){S.metab+=a;while(S.metab>=S.b->bo[BO_METAB]){S.metab-=S.b->bo[BO_METAB];gain(w,REGEN,1,-1);}}}
   else S.r[res]+=a;
   if(dur>0)q.push_back({T+dur,w,src,1,res,a,nullptr,0});
   S.gained[res]+=a;bump(w,res,0,src,a);if(res==HASTE)bump(1-w,HASTE,4,-1,a);}
 void inflict(int w,int res,float a,int src,float dur=0){// w inflicts on 1-w
   if(a<=0)return;Side&O=s[1-w];
   if(res==STUN){st[w].stun+=a;O.stunT=max(O.stunT,T)+a;for(int i=0;i<s[w].b->n;i++)for(auto&t:IT[s[w].b->c[i].it].tr)if(t.t==TONSTUN&&depth<5)attack(w,i,true);return;}
   if(res==DEBUFF){int n=(int)(a+g.u());if(n>40)n=40;for(int i=0;i<n;i++)inflict(w,rndDeb(),1,src);return;}
   if(res!=INSAN&&O.r[RESIST]>0){float k=min(a,O.r[RESIST]);O.r[RESIST]-=k;a-=k;if(a<=0)return;}
   O.r[res]+=a;if(dur>0)q.push_back({T+dur,1-w,src,1,res,a,nullptr,0});
   s[w].infl[res]+=a;bump(w,res,1,src,a);if(res==SLOW&&s[w].b->bo[BO_SILENT]>0)gain(w,MHP,a,-1);if(O.b->bo[BO_TRANS]>0){O.trans+=a;while(O.trans>=O.b->bo[BO_TRANS]){O.trans-=O.b->bo[BO_TRANS];removeRand(1-w,POISON,INSAN,1);heal(1-w,3,-1);}}if(s[w].b->hero==7&&src>=0&&(s[w].b->c[src].inside&1)&&res>=POISON&&res<=CURSE&&(IT[s[w].b->c[src].it].tm&7)){Side&S=s[w];S.dbAcc+=a;while(S.dbAcc>=4){S.dbAcc-=4;gain(w,MANA,1,-1);}}if(res==BURN&&depth<6)for(int i=0;i<s[w].b->n;i++)if(s[w].x[i].uses>0)for(auto&t:IT[s[w].b->c[i].it].tr)if(t.t==TCONSUME&&t.p[0]==6){consume(w,i);break;}}
 // cleansing, stealing or transferring "1 debuff" (or buff) takes a random stack, so the tallest pile loses most. Picking a random TYPE instead
 // wiped small piles first, which two real fights rule out (rekatha: chill 24 and curse 19 left; Tink: poison 10, chill 13 and insanity 6 left)
 float removeRand(int w,int lo,int hi,float n){Side&S=s[w];float tot=0;int k=(int)(n+g.u());if(k>=150){for(int r=lo;r<=hi;r++){tot+=S.r[r];S.r[r]=0;}return tot;}for(int z=0;z<k;z++){float sum=0;for(int r=lo;r<=hi;r++)if(S.r[r]>=1)sum+=S.r[r];if(sum<=0)break;float u=g.u()*sum;lastR=-1;for(int r=lo;r<=hi;r++)if(S.r[r]>=1){lastR=r;u-=S.r[r];if(u<0)break;}S.r[lastR]-=1;tot++;}return tot;}
 int lastR;
 void lose(int w,int res,float a){Side&S=s[w];if(res==BUFF){st[1-w].strip+=removeRand(w,MANA,THORN,a);return;}if(res==MHP){S.r[MHP]=max(1.f,S.r[MHP]-a);S.r[HP]=min(S.r[HP],S.r[MHP]);return;}float k=min(S.r[res],a);if(k<=0)return;S.r[res]-=k;if(res==ARMOR){bump(w,ARMOR,2,-1,k);bump(1-w,ARMOR,3,-1,k);}if(res==MANA)bump(w,MANA,2,-1,k);}
 float hurt(int w,float d,bool ign,int src,bool dot=false){Side&S=s[w];if(d<=0)return 0;d*=1+S.r[INSAN]/100;if(T<S.invT){st[w].blocked+=d;st[w].inv+=d;return 0;}float dr=S.dr+(T<S.drT?S.drV:0);if(dr>80)dr=80;if(!dot){st[w].pct+=d*dr/100;st[w].blocked+=d*dr/100;d*=1-dr/100;}float full=d;if(!ign&&S.r[ARMOR]>0){float k=min(d,S.r[ARMOR]);S.r[ARMOR]-=k;d-=k;bump(w,ARMOR,2,-1,k);bump(1-w,ARMOR,3,src,k);}S.r[HP]-=d;if(src>=0)s[1-w].dealt[src]+=full;if(S.r[HP]<=0){over=true;}else{hpTrig(w);}return full;}
 void hpTrig(int w){Side&S=s[w];float f=100*S.r[HP]/S.r[MHP];if(S.b->hero==8&&f<20&&S.dbAcc==0){S.dbAcc=1;int n=0;for(int i=0;i<S.b->n;i++)n+=S.b->c[i].inside>0;S.invT=max(S.invT,T)+.3f*n;}if(!(S.any>>THPBELOW&1))return;for(int i=0;i<S.b->n;i++){if(!(IT[S.b->c[i].it].trm>>THPBELOW&1))continue;RT&x=S.x[i];int b=0;for(auto&t:IT[S.b->c[i].it].tr){if(t.t==THPBELOW){if(f<t.p[0]&&!(x.hpm>>b&1)){x.hpm|=1<<b;run(w,i,t.a);}b++;}}}}
 void consume(int w,int i){Side&S=s[w];RT&x=S.x[i];if(x.uses<=0||depth>5)return;x.uses--;x.disT=max(x.disT,T);x.cdSkip=T+0.4f;depth++;const Item&it=IT[S.b->c[i].it];for(auto&t:it.tr)if(t.t==TCONSUME||t.t==TOPPHEAL)run(w,i,t.a);for(auto&z:S.inv[i]){for(auto&t:IT[S.b->c[z.first].it].tr)if(t.t==TSTARCONS&&match((int)t.p[0],it.tm))run(w,z.first,t.a);}depth--;}
 void starMod(int w,int i,int stat,float v,int tgt,int mask,float dur){Side&S=s[w];auto ap=[&](int j){RT&x=S.x[j];float*f=stat==0?&x.dB:stat==1?&x.ccB:stat==2?&x.cdB:stat==3?&x.acB:stat==4?&x.asB:stat==6?&x.blB:&x.stB;*f+=v;if(dur>0)q.push_back({T+dur,w,j,2,stat,v,nullptr,0});};
   if(tgt==4){if(curHit>=0)ap(curHit);return;}if(tgt==0||tgt==2||tgt==3)ap(i);if(tgt==1||tgt==3){const CI&c=S.b->c[i];for(int j=0;j<c.nl;j++)if(match(mask,IT[S.b->c[c.l[j]].it].tm))ap(c.l[j]);}}
 // Trigger loops: an effect that goes off because of something else ("when a star item activates", "per 30 armor gained", "when hit") is itself
 // an activation, and sets off whatever stars this item. Patch v0.6.0 on Iron Bar: "Allow other items to trigger off this activation".
 // ASSUMED: each link takes one step (0.1 s) and an item passes on at most one activation a step; nothing else limits a loop
 bool fired=false;
 void trig(int w,int i,const vector<Act>&A){bool f0=fired;fired=false;run(w,i,A);if(fired&&!over&&s[w].x[i].actT<T+.05f&&!S_noInv(w,i)){s[w].x[i].actT=T+CHAIN;q.push_back({T+CHAIN,w,i,6,0,0,nullptr,0});}fired=f0;}
 bool S_noInv(int w,int i){return s[w].inv[i].empty()&&!s[w].b->c[i].inside&&!s[w].b->c[i].trawl&&s[1-w].b->bo[BO_SILENT]<=0;} // nobody is listening
 void run(int w,int i,const vector<Act>&A){if(depth>8||over)return;depth++;Side&S=s[w];
  for(size_t z=0;z<A.size();z++){const Act&a=A[z];float v=0;if(a.op>=2&&a.op!=19&&a.op!=24){v=U(a.lo,a.hi);if(a.sk)v*=scl(w,i,a);}
   if(a.op>1&&a.op!=19&&a.op!=21&&a.op!=53&&a.op!=54&&a.op!=59&&a.op!=61&&a.op!=62&&a.op!=65)fired=true;
   switch(a.op){
   case 0:if(g.u()*100>=a.lo)z+=(int)a.a;break;
   case 1:{int o=(a.b&1)?1-w:w;if((a.b&2)&&S.x[i].hits>=5000){z+=(int)a.a;break;}if(s[o].r[a.res]>=a.lo){if(a.b&2)S.x[i].hits+=5000;lose(o,a.res,a.lo);}else z+=(int)a.a;break;}
   case 2:gain(w,a.res,v,i,a.a);break;
   case 3:inflict(w,a.res,v,i,a.a);break;
   case 4:lose(1-w,a.res,v);break;
   case 5:{if(a.res==HP){v+=S.x[i].stB;float d=hurt(1-w,v,false,i,true)/* like poison, stolen health is not reduced by a percentage: Platemail 486 blocked in a real fight */;heal(w,d,i);}else if(a.res==MHP){lose(1-w,MHP,v);gain(w,MHP,v,i);}else if(a.res==BUFF){int k=(int)(v+g.u());for(int q=0;q<k;q++)if(removeRand(1-w,MANA,THORN,1)>0){st[w].strip++;gain(w,lastR,1,i);}}else{float k=min(s[1-w].r[a.res],v);if(k>0){lose(1-w,a.res,k);gain(w,a.res,k,i);}}break;}
   case 6:if(a.res==DEBUFF)st[w].clean+=removeRand(w,POISON,INSAN,v);else S.r[a.res]=max(0.f,S.r[a.res]-v);break;
   case 7:if(a.res==DEBUFF){int k=(int)(v+g.u());for(int q=0;q<k&&q<30;q++)if(removeRand(w,POISON,INSAN,1)>0)inflict(w,lastR,1,i);}else{float k=min(S.r[a.res],v);S.r[a.res]-=k;inflict(w,a.res,k,i);}break;
   case 8:hurt(1-w,v,false,i);break;
   case 9:{int tgt=((int)a.a)%10;float dur=((int)a.a)/10;starMod(w,i,a.res,v,tgt,a.b,dur);break;}
   case 10:for(int k=0;k<(int)a.lo;k++){if(a.res==REGEN)regen(w);else dot(1-w,a.res,i);}break;
   case 11:curBlock+=v+S.x[i].blB;break;
   case 12:{if(a.a>0){const CI&c=S.b->c[i];for(int j=0;j<c.nl;j++)if(match(a.b,IT[S.b->c[c.l[j]].it].tm))S.x[c.l[j]].prog+=v;}else S.x[i].prog+=v;break;}
   case 13:if(depth<5)attack(w,i,true);break;
   case 14:{const CI&c=S.b->c[i];int o[24],m=0;for(int j=0;j<c.nl;j++)if(IT[S.b->c[c.l[j]].it].atk&&match(a.b,IT[S.b->c[c.l[j]].it].tm))o[m++]=c.l[j];for(int k=0;k<(int)a.lo&&m&&depth<5;k++){int z=g.i(m),j=o[z];o[z]=o[--m];attack(w,j,true);}break;} // distinct targets
   case 15:S.invT=max(S.invT,T)+v;break;
   case 16:if(a.a>0){S.drT=T+a.a;if(DRSTACK){S.drV+=v;q.push_back({T+a.a,w,i,7,0,v,nullptr,0});}else S.drV=v;}else S.dr=100-(100-S.dr)*(1-v/100);break;
   case 17:S.cdr=100-(100-S.cdr)*(1-v/100);break;
   case 19:if(g.u()<.5f){/*first block, then skip second*/orSkipAt=z+(int)a.a;orSkipN=a.b;size_t e=z+1+(int)a.a;vector<Act>t(A.begin()+z+1,A.begin()+e);run(w,i,t);z=e-1+a.b;}else z+=(int)a.a;break;
   case 20:S.x[i].cdBase=max(.4f,S.x[i].cdBase-v);break;
   case 21:if(s[w].gained[a.res]<a.lo)z+=(int)a.a;break;
   case 22:S.srec+=v;q.push_back({T+max(1.f,a.a),w,i,3,0,v,nullptr,0});break;
   case 24:{int k=(int)a.a;for(int j=1;j<=k;j++){const Act*p=&A[z+j];run1(w,i,*p);q.push_back({T+1,w,i,4,0,0,p,(int)a.lo-1});}z+=k;break;}
   case 25:{Side&O=s[1-w];int o[MAXI],m=0;for(int j=0;j<O.b->n;j++)if(IT[O.b->c[j].it].cd>0&&match(a.b,IT[O.b->c[j].it].tm))o[m++]=j;if(m){int j=o[g.i(m)];O.x[j].disT=max(O.x[j].disT,T)+v*(O.b->c[j].bol?.5f:1);}break;}
   case 26:S.r[a.res]+=v;break;
   case 27:{const CI&c=S.b->c[i];for(int j=0;j<c.nl;j++)if(IT[S.b->c[c.l[j]].it].tm&128)S.x[c.l[j]].uses++;break;}
   case 28:s[1-w].noDecay=true;break;
   case 60:if(hitBy>=0)s[1-w].x[hitBy].asB-=a.lo;break; // slow the attacker
   case 61:if(++S.x[i].kc<(int)a.lo)z=A.size();else S.x[i].kc=0;break; // every N-th time
   case 62:if(debTot(w)<a.lo)z=A.size();break; // only with this many debuffs on you
   case 63:{const CI&c=S.b->c[i];int k=(int)a.lo;for(int j=0;j<c.nl&&k>0;j++){int q=c.l[j];if((IT[S.b->c[q].it].tm&128)&&S.x[q].uses<=0){S.x[q].uses=1;k--;}}break;} // one use back to an empty potion
   case 65:if(!((int)a.lo&curPh))z+=(int)a.a;break; // only at this time of day
   case 66:{int k=(int)a.a;if(k==2)phT[2]+=v,phT[3]+=v;else{float d=min(v,phT[1]-.5f);phT[1]-=d;phT[2]-=d;phT[3]-=d;if(k==1){d=min(v,phT[2]-phT[1]-.5f);phT[2]-=d;phT[3]-=d;}}break;} // the clock: dawn and day shorter, or day longer
   case 67:if(hitBy>=0)s[1-w].x[hitBy].disT=max(s[1-w].x[hitBy].disT,T)+v*(s[1-w].b->c[hitBy].bol?.5f:1);break; // disable the attacker
   case 68:S.fatEarly+=v;break;
   case 69:S.x[i].asB-=v;break;
   case 70:s[1-w].poiP=max(1.f,s[1-w].poiP-v);break;
   case 30:if(a.a>0){const CI&c=S.b->c[i];for(int j=0;j<c.nl;j++){const Item&t=IT[S.b->c[c.l[j]].it];if(!t.ab.empty())run(w,c.l[j],t.ab);}}else run(w,i,IT[S.b->c[i].it].ab);break;
   case 31:consume(w,i);break;
   case 33:q.push_back({T+1,w,i,5,HASTE,1,nullptr,59});break;
   case 34:s[1-w].bleedP=a.lo;break;
   case 35:S.x[i].stB+=a.lo;break;
   case 39:break;
   case 53:if(s[1-w].r[ARMOR]<1)z=A.size();break;
   case 54:if(s[1-w].r[ARMOR]>=1)z=A.size();break;
   case 55:{const CI&c=S.b->c[i];for(int j=0;j<c.nl;j++)S.x[c.l[j]].eB+=a.lo/100;break;}
   case 56:{const CI&c=S.b->c[i];for(int j=0;j<c.nl;j++)if((IT[S.b->c[c.l[j]].it].tm&(1<<13))&&IT[S.b->c[c.l[j]].it].atk)S.x[c.l[j]].uses+=99;break;}
   case 58:S.x[i].asB+=a.lo*starCount(w,i,4096);break;
   case 59:if(T<a.lo)z=A.size();break;
   case 57:if(S.r[STAM]>=1){S.r[STAM]-=1;const Item&t=IT[S.b->c[i].it];hurt(1-w,.5f*(U(t.lo,t.hi)+S.x[i].dB+S.r[EMP]),false,i);}break;
   case 40:{const CI&c=S.b->c[i];int o[24],m=0;for(int j=0;j<c.nl;j++)if((IT[S.b->c[c.l[j]].it].tm&(1<<24))&&S.x[c.l[j]].uses>0)o[m++]=c.l[j];if(m&&depth<7){int j=o[g.i(m)];S.x[j].uses--;float bn=a.lo,bc=a.b;if(a.a>0&&S.r[MANA]>=a.a){lose(w,MANA,a.a);bn*=2;bc*=2;}S.x[j].dB+=bn;S.x[j].ccB+=bc;attack(w,j,true);S.x[j].dB-=bn;S.x[j].ccB-=bc;}break;}
   case 41:{const CI&c=S.b->c[i];for(int j=0;j<c.nl;j++)if(IT[S.b->c[c.l[j]].it].tm&(1<<24))S.x[c.l[j]].uses+=(int)a.lo;break;}
   case 42:{const CI&c=S.b->c[i];for(int j=0;j<c.nl;j++)S.x[c.l[j]].kn=max(1,S.x[c.l[j]].kn-1);break;}
   case 43:{const CI&c=S.b->c[i];for(int j=0;j<c.nl;j++)kat(w,c.l[j]);break;}
   case 44:s[1-w].poiP=max(1.f,s[1-w].poiP-.1f);break;
   case 45:inflict(w,a.res,s[1-w].r[a.res],i);break;
   case 46:{const CI&c=S.b->c[i];for(int k=0;k<(int)a.lo;k++)for(int j=0;j<c.nl&&!over;j++)if(IT[S.b->c[c.l[j]].it].atk&&depth<6)attack(w,c.l[j],true);break;}
   case 47:heal(w,(S.r[MHP]-S.r[HP])*a.lo/100,i);break;
   case 48:{const CI&c=S.b->c[i];for(int j=0;j<c.nl;j++){RT&y=S.x[c.l[j]];int tm=IT[S.b->c[c.l[j]].it].tm;if(tm&(1<<24))y.uses=max(y.uses,y.u0);else if(tm&128)y.uses+=1;}break;}
   case 49:S.x[i].pend+=a.lo;break;
   case 50:if(S.x[i].pend>0){float q=S.x[i].pend;S.x[i].pend=0;inflict(w,POISON,q,i);}break;
   case 51:{int k=(int)starCount(w,i,7);for(int q=0;q<k&&!over;q++)dot(1-w,BLEED,i);break;}
   case 52:{Side&O=s[1-w];int o[MAXI],m=0;for(int j=0;j<O.b->n;j++)if(IT[O.b->c[j].it].cd>0&&(IT[O.b->c[j].it].tm&3))o[m++]=j;if(m){int j=o[g.i(m)];O.x[j].disT=max(O.x[j].disT,T)+1.25f*starCount(w,i,7)*(O.b->c[j].bol?.5f:1);}break;}
   case 36:s[1-w].fatEarly+=a.lo*starCount(w,i,2);break;
   }
   if(over)break;}
  depth--;}
 bool isKat(int w,int j){for(auto&t:IT[s[w].b->c[j].it].tr)if(t.t==28)return true;return false;}
 void kat(int w,int j){if(over||depth>5||!isKat(w,j))return;RT&x=s[w].x[j];if(T<x.disT)return;if(++x.kc>=x.kn){x.kc=0;x.kn=max(1,x.kn-1);attack(w,j,true);}}
 size_t orSkipAt;int orSkipN;int ordB=0;
 void run1(int w,int i,const Act&a){float v=U(a.lo,a.hi);if(a.sk)v*=scl(w,i,a);if(a.op==2)gain(w,a.res,v,i);else if(a.op==3)inflict(w,a.res,v,i);else if(a.op==6){if(a.res==DEBUFF)removeRand(w,POISON,INSAN,v);else s[w].r[a.res]=max(0.f,s[w].r[a.res]-v);}else if(a.op==4)lose(1-w,a.res,v);}
 void dot(int w,int res,int src=-1){Side&S=s[w];float k=S.r[res];if(k<=0)return;{float d=hurt(w,k,res==BLEED,src>=0?src:-1,true);dotD[1-w][res-POISON]+=d;} /* as dealt: insanity makes it more, invulnerability stops it */if(res==BURN){if(!S.noDecay)S.r[BURN]=max(0.f,S.r[BURN]-1);if(S.any>>TBURNACT&1)for(int i=0;i<S.b->n;i++)for(auto&t:IT[S.b->c[i].it].tr)if(t.t==TBURNACT)run(w,i,t.a);}}
 float dotD[2][8];vector<float>*trace=nullptr;
 void rec(){if(!trace)return;trace->push_back(T);for(int w=0;w<2;w++){Side&S=s[w];trace->push_back(max(0.f,S.r[HP]));trace->push_back(S.r[MHP]);for(int r:{ARMOR,MANA,EMP,HASTE,LUCK,REGEN,THORN,POISON,BLEED,BURN,SLOW,BLIND,CURSE,INSAN})trace->push_back(roundf(S.r[r]));}}
 void regen(int w){Side&S=s[w];if(S.r[REGEN]<=0)return;heal(w,S.r[REGEN],-1);if(depth<4&&(S.any>>TREGENACT&1))for(int i=0;i<S.b->n;i++)for(auto&t:IT[S.b->c[i].it].tr)if(t.t==TREGENACT)run(w,i,t.a);}
 float passive(int w,int j,int stat){Side&S=s[w];if(!(S.x[j].pas>>stat&1))return 0;float v=0;const Item&it=IT[S.b->c[j].it];
   for(auto&t:it.tr){if(t.t==TPASSIVE){for(auto&a:t.a)if(a.op==9&&a.res==stat&&((int)a.a)%10!=1)v+=a.lo*scl(w,j,a);}else if(t.t==TWHILE){int o=t.p[2]?1-w:w;if(s[o].r[(int)t.p[0]%100]>=t.p[1])for(auto&a:t.a)if(a.op==9&&a.res==stat&&((int)a.a)%10!=1)v+=a.lo;}}
   for(auto&z:S.inv[j]){if(!z.second)continue;for(auto&t:IT[S.b->c[z.first].it].tr){if(t.t==TPASSIVE){for(auto&a:t.a)if(a.op==9&&a.res==stat&&(((int)a.a)%10==1||((int)a.a)%10==3)&&match(a.b,it.tm))v+=a.lo*scl(w,z.first,a);}else if(t.t==TWHILE){int o=t.p[2]?1-w:w;if(s[o].r[(int)t.p[0]%100]>=t.p[1])for(auto&a:t.a)if(a.op==9&&a.res==stat&&(((int)a.a)%10&1)&&match(a.b,it.tm))v+=a.lo;}}}
   return v;}
 bool attack(int w,int i,bool free){if(depth>6||over)return false;depth++;Side&S=s[w];Side&O=s[1-w];const Item&it=IT[S.b->c[i].it];RT&x=S.x[i];bool weap=it.tm&3;int kind=it.tm&7;
   for(auto&t:it.tr)if(t.t==TATTACK)run(w,i,t.a);
   float lb=S.r[LUCK]-S.r[BLIND];float ab=PR.luckCap*(1-expf(-PR.luckK*fabsf(lb)));if(lb<0)ab=-ab;
   float acc=max(5.f,it.acc+x.acB+ab+passive(w,i,3));
   if(O.r[DODGE]>=1){O.r[DODGE]-=1;depth--;return false;}
   if(g.u()*100>=acc){st[w].miss++;depth--;return false;}
   float d=U(it.lo,it.hi)+x.dB+passive(w,i,0)+(weap?S.r[EMP]*(1+x.eB):0);if(d<0)d=0;
   float cc=it.cc+S.b->c[i].cc+x.ccB+S.r[LUCK]-S.r[CURSE]+passive(w,i,1);float bcd=0;if((it.tm&4)&&S.b->bo[BO_KILL]>0&&O.r[HP]<.5f*O.r[MHP]){cc+=S.b->bo[BO_KILL];bcd=S.b->bo[BO_KILL];}bool crit=g.u()*100<cc;st[w].hits++;st[w].crits+=crit;if(crit&&O.b->bo[BO_RIME]>0&&!x.rime){x.rime=true;x.disT=max(x.disT,T)+O.b->bo[BO_RIME];}
   if(crit)d*=1+max(0.f,(PR.critBase+it.cdm+bcd+x.cdB+passive(w,i,2)+O.r[BLEED]))*(1-O.cdr/100)/100;
   // block
   float sv=curBlock;curBlock=0;int hb0=hitBy;hitBy=i;
   for(int j=0;j<O.b->n&&!over;j++)if(IT[O.b->c[j].it].trm&(1<<TWHENHIT|1<<TWHENCRIT|1<<TCONSUME))for(auto&t:IT[O.b->c[j].it].tr){if(t.t==TWHENHIT&&((int)t.p[0]&(kind|(1<<30))))trig(1-w,j,t.a);else if(crit&&t.t==TWHENCRIT)trig(1-w,j,t.a);else if(t.t==TCONSUME&&crit&&t.p[0]==7)consume(1-w,j);}
   hitBy=hb0;st[1-w].blocked+=curBlock;st[1-w].flat+=curBlock;d=max(0.f,d-curBlock);curBlock=sv;
   if((kind&3)&&(O.any>>28&1))for(int j=0;j<O.b->n&&!over;j++)kat(1-w,j);
   if(over){curBlock=sv;depth--;return true;}
   float dealt=hurt(1-w,d,false,i);
   if(over){depth--;return true;}
   if(weap&&S.r[LS]>0)heal(w,min(S.r[LS],dealt),i,false);
   if((it.tm&1)&&O.r[THORN]>0){hurt(w,min(O.r[THORN],dealt),false,-1);dotD[1-w][7]+=min(O.r[THORN],dealt);}
   if(over){depth--;return true;}
   if(x.hits>=0&&x.hits<5000)x.hits++;
   for(auto&t:it.tr){if(t.t==THIT)run(w,i,t.a);else if(t.t==TCRIT&&crit)run(w,i,t.a);else if(t.t==TAFTERHITS&&x.hits==(int)t.p[0])run(w,i,t.a);else if((t.t==TSTARHIT||(t.t==TSTARCRIT&&crit))&&t.p[1]>0)run(w,i,t.a);}
   for(auto&z:S.inv[i]){for(auto&t:IT[S.b->c[z.first].it].tr){if((t.t==TSTARHIT||(t.t==TSTARCRIT&&crit))&&match((int)t.p[0],it.tm)){int h=curHit;curHit=i;trig(w,z.first,t.a);curHit=h;}else if(crit&&t.t==TCONSUME&&t.p[0]==3)consume(w,z.first);}}
   if(crit&&S.b->hero==7)for(int j=0;j<S.b->n;j++)if(S.x[j].uses>0)for(auto&t:IT[S.b->c[j].it].tr)if(t.t==TCONSUME&&t.p[0]==5){consume(w,j);break;}
   if(S.b->c[i].inside){if(S.b->hero==1&&g.u()<.6f)gain(w,HASTE,1,i);if(S.b->hero==4&&g.u()<.4f)gain(w,MHP,insideFood[w],i);if(S.b->hero==10&&(it.tm&(1<<14))&&g.u()<.2f)gain(w,ARMOR,2*partsIn[w],i);if(S.b->hero==11&&g.u()<.2f)inflict(w,curPh<4?BURN:POISON,3,i);}
   depth--;return true;}
 float insideFood[2],partsIn[2];int curHit=-1,hitBy=-1;
 void activated(int w,int i){Side&S=s[w];const Item&it=IT[S.b->c[i].it];if(s[1-w].b->bo[BO_SILENT]>0&&!(it.tm&8)&&g.u()*100<s[1-w].b->bo[BO_SILENT])inflict(1-w,SLOW,1,-1);if(S.b->c[i].trawl&&g.u()<.3f){int r[4]={HASTE,LUCK,REGEN,MANA};gain(w,r[g.i(4)],1,i);}if(S.b->c[i].inside){int h=S.b->hero;if(h==6&&(it.tm&4096)&&g.u()<.5f)gain(w,MHP,3,i);if(h==2&&g.u()<.35f)gain(w,MANA,1,i);else if(h==5&&g.u()<.4f)gain(w,ARMOR,2,i);else if(h==3&&(it.tm&2048)&&g.u()<.25f){float d=hurt(1-w,2,false,i);heal(w,d,i);}}
   for(auto&z:S.inv[i])for(auto&t:IT[S.b->c[z.first].it].tr)if(t.t==TSTARACT&&match((int)t.p[0],it.tm))trig(w,z.first,t.a);}
 int curPh=1;float phT[4]={0,10,20,30}; // when day, dusk and night start; items can move them
 void phase(int m){curPh=m;for(int w=0;w<2;w++){const float*b=s[w].b->bo;if(m>1&&b[BO_EDGES]>0)for(int i=0;i<s[w].b->n;i++)if(IT[s[w].b->c[i].it].tm&3)s[w].x[i].cdB+=b[BO_EDGES];if(b[BO_FLASH]>0)for(int v=0;v<2;v++){float n=m>=4?50:25;if(m==1||m==4)gain(v,HASTE,n,-1,10);else{s[v].r[SLOW]+=n;q.push_back({T+10,v,-1,1,SLOW,n,nullptr,0});}}}if(m>1)for(int w=0;w<2;w++){const Board&q=*s[w].b;heal(w,q.lvHeal,-1);s[w].srec+=q.lvRec;gain(w,MHP,q.lvMhp,-1);gain(w,HASTE,q.lvHaste,-1);gain(w,LUCK,q.lvLuck,-1);gain(w,ARMOR,q.lvArmor,-1);gain(w,MANA,q.lvMana,-1);}if(m>1)for(int w=0;w<2;w++)if(s[w].b->hero==7)for(int i=0;i<s[w].b->n;i++)if((s[w].b->c[i].inside&1)&&s[w].x[i].u0>0&&(IT[s[w].b->c[i].it].tm&((1<<24)|128)))s[w].x[i].uses++;int o=g.n()>>40&1;for(int ps=0;ps<2;ps++)for(int k=0;k<2;k++){int w=k^o;Side&S=s[w];for(int i=0;i<S.b->n;i++)for(auto&t:IT[S.b->c[i].it].tr)if(t.t==TPHASE&&((int)t.p[0]&m)){bool gn=t.a.empty()||(t.a[0].op!=3);if(gn==(ps==0))run(w,i,t.a);}}}
 // returns score for side 0 in [0,1]+margin
 float go(const Board&A,const Board&B,float hp,unsigned long long seed,float*len=nullptr){g=Rng(seed);T=0;q.clear();depth=0;curBlock=0;over=false;memset(dotD,0,sizeof dotD);
  for(int w=0;w<2;w++){Side&S=s[w];S.b=w?&B:&A;memset(S.r,0,sizeof S.r);memset(S.gained,0,sizeof S.gained);memset(S.infl,0,sizeof S.infl);memset(S.dealt,0,sizeof S.dealt);S.r[HP]=S.r[MHP]=S.b->hp0>0?S.b->hp0:hp;S.r[STAM]=S.b->stamMax;S.dr=S.cdr=0;S.invT=S.stunT=-1;S.srec=1;S.drT=-1;S.drV=0;S.cn.clear();S.noDecay=false;S.bleedP=3;S.tBleed=0;S.poiP=2;S.tPoi=0;S.dbAcc=0;S.regBusy=false;S.fatEarly=0;S.wq=-1;S.metab=S.trans=0;insideFood[w]=partsIn[w]=0;S.srec+=S.b->bo[BO_ENDUR]+S.b->hRec;st[w]={};
   S.any=0;for(int i=0;i<S.b->n;i++){S.inv[i].clear();Item&t=IT[S.b->c[i].it];if(!t.trm){t.trm=1<<30;for(auto&q:t.tr)if(q.t<30)t.trm|=1<<q.t;}S.any|=t.trm;}
   for(int i=0;i<S.b->n;i++){const CI&c=S.b->c[i];const Item&it=IT[c.it];RT&x=S.x[i];memset(&x,0,sizeof x);x.cdBase=it.cd;x.uses=it.uses;x.u0=it.uses;x.kn=8-((S.b->hero==7&&(c.inside&2))?1:0);x.disT=-1;if(c.inside&&(it.tm&16))insideFood[w]++;if(c.inside&&it.tm<0)partsIn[w]++;bool pv=false;for(auto&t:it.tr){if(t.t==TPASSIVE||t.t==TWHILE)pv=true;if(t.t==TCOUNTER)S.cn.push_back({i,&t,0,t.p[1]});}for(int j=0;j<c.nl;j++)S.inv[c.l[j]].push_back({(short)i,(short)pv});
     if(it.food){int d=0;for(int j=0;j<c.nl;j++){int o=S.b->c[c.l[j]].it;if((IT[o].tm&16)&&o!=c.it){bool dup=false;for(int k=0;k<j;k++)if(S.b->c[c.l[k]].it==o)dup=true;if(!dup)d++;}}x.asB+=10*d;}}
   
  }
  for(int w=0;w<2;w++){const Board&q=*s[w].b;gain(w,ARMOR,q.dArmor,-1);gain(w,LUCK,q.dLuck,-1);gain(w,MHP,q.dMhp,-1);inflict(w,BLIND,q.dBlind,-1);}
  for(int w=0;w<2;w++)for(int i=0;i<s[w].b->n;i++){int q=0;auto look=[&](int it){for(auto&t:IT[it].tr)if(t.t==TPASSIVE||t.t==TWHILE)for(auto&a:t.a)if(a.op==9)q|=1<<a.res;};look(s[w].b->c[i].it);for(auto&z:s[w].inv[i])if(z.second)look(s[w].b->c[z.first].it);s[w].x[i].pas=q;}
  phT[1]=10;phT[2]=20;phT[3]=30;phase(1);
  const float dt=.1f;int step=0;int nextPh=1;float fat=0;
  while(!over&&T<75){if(step%5==0)rec();step++;T=step*dt;
   for(size_t z=0;z<q.size();){if(q[z].t<=T+1e-4){Sched e=q[z];q[z]=q.back();q.pop_back();Side&S=s[e.who];if(e.kind==1)S.r[e.a]=max(0.f,S.r[e.a]-e.v);else if(e.kind==2){RT&x=S.x[e.it];(e.a==1?x.ccB:e.a==2?x.cdB:e.a==4?x.asB:e.a==0?x.dB:x.acB)-=e.v;}else if(e.kind==3)S.srec-=e.v;else if(e.kind==7)S.drV=max(0.f,S.drV-e.v);else if(e.kind==6){activated(e.who,e.it);if(over)break;}else if(e.kind==4){if(e.left>0){run1(e.who,e.it,*e.act);e.t+=1;e.left--;q.push_back(e);}}else if(e.kind==5){if(e.left>0){gain(0,HASTE,1,-1);gain(1,HASTE,1,-1);e.t+=1;e.left--;q.push_back(e);}}}else z++;}
   if(nextPh<4&&T>=phT[nextPh]-1e-3){phase(1<<nextPh);nextPh++;}
   for(int ww=0;ww<2&&!over;ww++){if(!ww)ordB=g.n()>>40&1;int w=ordB?ww:1-ww;Side&S=s[w];Side&O=s[1-w];
    S.r[STAM]=min(S.b->stamMax,S.r[STAM]+S.srec*dt);
    bool stunned=T<S.stunT;float hs=S.r[HASTE],sl=S.r[SLOW];
    for(int i=0;i<S.b->n&&!over;i++){const Item&it=IT[S.b->c[i].it];RT&x=S.x[i];
     if(it.trm&(1<<TAFTER|1<<TCONSUME))for(auto&t:it.tr){if(t.t==TAFTER&&fabsf(T-t.p[0])<.05f)run(w,i,t.a);
       if(t.t==TCONSUME&&x.uses>0&&T>=x.cdSkip){int c=t.p[0];float f=100*S.r[HP]/S.r[MHP];bool go=false;if(c==1||c==7)go=f<t.p[1];else if(c==2)go=100*S.r[STAM]/S.b->stamMax<t.p[1];else if(c==4){int r=(int)t.p[3];go=f<t.p[1]||(r>=100?O.r[r-100]:S.r[r])>=t.p[2];}if(go)consume(w,i);}}
     if(it.cd<=0||T<x.disT)continue;if(stunned&&!(it.tm&4))continue;if(it.uses&&it.atk&&x.uses<=0)continue;
     if((it.tm&128)&&!it.atk){bool ev=false;for(auto&t:it.tr)ev|=t.t==TEVERY;if(!ev||x.uses<=0)continue;}
     float sp=hs+S.b->c[i].sp+x.asB-(it.imm||S.b->c[i].warm?0:sl);bool dyn=it.atk||it.pool==6;if((dyn||(it.tm&16))&&(x.pas>>4&1))sp+=passive(w,i,4);
     sp=sp>=0?1+sp/100:1/(1-sp/100);if(sp>10)sp=10;
     x.prog+=dt*sp;
     int lim=0;while(x.prog>=x.cdBase&&lim++<3&&!over){
      if(it.atk&&(it.tm&3)&&it.st>0){bool turn=S.wq<0||S.wq==i||T<S.x[S.wq].disT; // whoever has waited longest is served first
       if(S.r[STAM]<it.st||!turn){x.prog=x.cdBase;if(x.wait<=0){x.wait=T;st[w].oos++;if(S.wq<0&&it.st<=S.b->stamMax)S.wq=i;}break;}
       S.r[STAM]-=it.st;x.wait=0;if(S.wq==i){S.wq=-1;for(int j=0;j<S.b->n;j++)if(S.x[j].wait>0&&IT[S.b->c[j].it].st<=S.b->stamMax&&(S.wq<0||S.x[j].wait<S.x[S.wq].wait))S.wq=j;}}
      x.prog-=x.cdBase;if(x.prog<0)x.prog=0;
      if(it.uses&&it.atk)x.uses--;
      if(it.atk)attack(w,i,false);
      for(auto&t:it.tr)if(t.t==TEVERY)run(w,i,t.a);
      activated(w,i);}
    }
    if(over)break;
    if(step%20==0)regen(w);
    S.tPoi+=dt;if(S.tPoi>=S.poiP-1e-3){S.tPoi=0;dot(w,POISON);}if(over)break;
    if(step%10==0)dot(w,BURN);if(over)break;
    S.tBleed+=dt;if(S.tBleed>=S.bleedP-1e-3){S.tBleed=0;dot(w,BLEED);}if(over)break;
    if(step%30==0&&S.r[INSAN]>0)lose(w,MHP,S.r[INSAN]);
    if(step%10==0&&T>30-S.fatEarly-.05f){float k=T-30+S.fatEarly;float d=T<S.invT-1e-3f?0:fatigueHit(S.r[MHP],(int)roundf(k));S.r[HP]-=d;if(S.r[HP]<=0)over=true;if(S.any>>TFATACT&1)for(int i=0;i<S.b->n;i++)for(auto&t:IT[S.b->c[i].it].tr)if(t.t==TFATACT)run(w,i,t.a);}
    if(S.r[HP]<=0)over=true;
   }
  }
  rec();if(len)*len=T;
  float a=max(0.f,s[0].r[HP]/s[0].r[MHP]),b=max(0.f,s[1].r[HP]/s[1].r[MHP]);
  return a>b?1:(a<b?0:.5f);}
 float margin(){float a=max(0.f,s[0].r[HP]/s[0].r[MHP]),b=max(0.f,s[1].r[HP]/s[1].r[MHP]);return a-b;}
};
// geometry -----------------------------------------------------------
struct Shape{vector<pair<int,int>>c,s;int w,h;};
extern vector<array<Shape,4>> SH;
inline void mkShapes(size_t from=0){SH.resize(IT.size());for(size_t i=from;i<IT.size();i++){auto c=IT[i].cells,s=IT[i].stars;for(int r=0;r<4;r++){int mr=99,mc=99,Mr=-99,Mc=-99;for(auto&p:c){mr=min(mr,p.first);mc=min(mc,p.second);Mr=max(Mr,p.first);Mc=max(Mc,p.second);}Shape&q=SH[i][r];q.c.clear();q.s.clear();for(auto&p:c)q.c.push_back({p.first-mr,p.second-mc});for(auto&p:s)q.s.push_back({p.first-mr,p.second-mc});q.h=Mr-mr+1;q.w=Mc-mc+1;for(auto&p:c)p={p.second,-p.first};for(auto&p:s)p={p.second,-p.first};}}}
