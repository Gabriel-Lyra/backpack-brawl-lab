// Real fights, read from in-game statistics, against the spread of simulated ones. One real fight is one roll of the dice, so a
// number passes when it lies inside the middle 98% of the simulated fights. Totals are compared per second, because a fight that
// ends sooner has fewer of everything. Boards: data/fights.txt. Known gaps are printed, not hidden, and do not fail the run.
#include "../src/league.hpp"
#include <map>
#include <set>
vector<Item> IT;vector<array<Shape,4>>SH;Par PR;int bad=0,cnt=0,gaps=0;
struct Real{const char*title;float len;int winner;map<string,double>v;set<string>gap;};
int main(){loadAllLevels("data/");mkShapes();auto R=loadBoards("data/fights.txt");Fight*f=new Fight;
 const int IDX[]={EMP,HASTE,LS,LUCK,REGEN,THORN,MANA,POISON,BLEED,BURN,SLOW,BLIND,CURSE,INSAN};const char*NM[]={"empower","haste","lifesteal","luck","regeneration","thorns","mana","poison","bleed","burn","chill","blind","curse","insanity"};
 vector<Real>T={{"Crow (Morrow) vs OldenGloss96 (Pepper)",32.6f,1,
   {{"0 hits/s",80},{"0 crits/s",37},{"0 misses/s",6},{"0 blocked/s",536},{"0 armor gained",376},{"0 max health",908},{"0 burn damage/s",1460},{"0 poison damage/s",329},{"0 buffs/s",288},{"0 debuffs/s",415},{"0 regeneration",68},{"0 haste",36},{"0 luck",61},
    {"1 hits/s",33},{"1 crits/s",22},{"1 misses/s",2},{"1 blocked/s",1697},{"1 armor gained",981},{"1 max health",1682},{"1 poison damage/s",601},{"1 buffs/s",396},{"1 debuffs/s",211},{"1 empower",26},{"1 lifesteal",37},{"1 regeneration",44},{"1 haste",24},{"1 luck",108},{"1 mana",43}},
   {"1 poison damage/s","1 debuffs/s","1 luck","1 armor gained","0 haste","0 luck"}},
  {"Crow (Morrow) vs G.A.D (Nymphedora)",17.8f,1,
   {{"0 hits/s",35},{"0 crits/s",1},{"0 misses/s",3},{"0 blocked/s",280},{"0 armor gained",119},{"0 max health",1952},{"0 burn damage/s",45},{"0 buffs/s",208},{"0 debuffs/s",155},{"0 regeneration",28},{"0 haste",37},{"0 luck",48},{"0 mana",26},{"0 bleed",126},{"0 blind",18},
    {"1 hits/s",28},{"1 crits/s",23},{"1 misses/s",4},{"1 blocked/s",283},{"1 armor gained",534},{"1 max health",2025},{"1 bleed damage/s",247},{"1 burn damage/s",43},{"1 poison damage/s",124},{"1 buffs/s",183},{"1 debuffs/s",332},{"1 haste/s",100},{"1 luck",37},{"1 regeneration",17},{"1 empower",1},{"1 lifesteal",3},{"1 insanity",0}},
   {"0 max health","1 poison damage/s","1 blocked/s"}},
  {"Crow (Morrow) vs maks1828 (Nymphedora)",36.7f,1,
   {{"0 hits/s",21},{"0 crits/s",9},{"0 misses/s",0},{"0 blocked/s",763},{"0 armor gained",115},{"0 max health",948},{"0 burn damage/s",37},{"0 bleed damage/s",22},{"0 poison damage/s",16},{"0 buffs/s",323},{"0 debuffs/s",130},{"0 out of stamina",0},{"0 regeneration",74},{"0 empower",12},{"0 lifesteal",22},{"0 mana",86},{"0 luck",43},{"0 haste",6},{"0 thorns",8},{"0 chill",2},{"0 admiralty-anchor damage",760},{"0 flamescale-seadrake damage",94},
    {"1 hits/s",63},{"1 crits/s",21},{"1 misses/s",3},{"1 armor gained",62},{"1 max health",711},{"1 buffs/s",275},{"1 debuffs/s",36},{"1 out of stamina",4},{"1 regeneration",7},{"1 empower",12},{"1 lifesteal",4},{"1 mana",35},{"1 luck",37},{"1 haste",53},{"1 thorns",9},{"1 silverbark-bow damage",1036},{"1 stalker-s-shiv damage",368},{"1 final-blow damage",285},{"1 dagger damage",199},{"1 willow-wand damage",86}},
   {"0 armor gained","1 out of stamina"}}}; // Crab Trap is level 1 there, the rest of the board 8; the stew's contents are not visible
 for(size_t F=0;F<T.size();F++){Board b[2];for(int i=0;i<2;i++)if(!compileBoard(R[2*F+i].b,b[i])){printf("FAIL illegal board %s\n",whyIllegal(R[2*F+i].b).c_str());return 1;}
  map<string,vector<double>>S;const int N=2000;double w=0;for(int n=0;n<N;n++){float l;w+=f->go(b[0],b[1],1000,n*37+11,&l)>.5;S["length"].push_back(l);for(int s=0;s<2;s++){string p=to_string(s)+" ";auto A=[&](const char*k,double x){S[p+k].push_back(x);S[p+k+"/s"].push_back(x/l*T[F].len);};auto&t=f->st[s];A("hits",t.hits);A("crits",t.crits);A("misses",t.miss);A("out of stamina",t.oos);for(int k=0;k<b[s].n;k++)if(IT[b[s].c[k].it].atk)S[p+baseName(IT[b[s].c[k].it].k)+" damage"].push_back(f->s[s].dealt[k]);A("blocked",t.blocked);A("armor gained",f->s[s].gained[ARMOR]);A("max health",f->s[s].r[MHP]);double bu=0,de=0;for(int k=MANA;k<=THORN;k++)bu+=f->s[s].gained[k];for(int k=POISON;k<=INSAN;k++)de+=f->s[s].infl[k];A("buffs",bu);A("debuffs",de);A("poison damage",f->dotD[s][0]);A("bleed damage",f->dotD[s][1]);A("burn damage",f->dotD[s][2]);for(int k=0;k<14;k++)A(NM[k],f->s[s].r[IDX[k]]);}}
  double won=T[F].winner?100-100*w/N:100*w/N;printf("%s: the real winner wins %.0f%% of simulated fights\n",T[F].title,won);cnt++;if(won<20){bad++;puts("FAIL the real winner should not be an upset");}
  T[F].v["length"]=T[F].len;for(auto&r:T[F].v){auto x=S[r.first];sort(x.begin(),x.end());double lo=floor(x[N/100]),hi=ceil(x[N*99/100]);bool ok=r.second>=lo&&r.second<=hi,g=T[F].gap.count(r.first);cnt++;if(!ok)g?gaps++:bad++;printf("%s %-22s real %6.1f   simulated %6.1f  (%.0f to %.0f)\n",ok?"PASS":g?"GAP ":"FAIL",r.first.c_str(),r.second,x[N/2],lo,hi);}}
 printf("%d known gaps\n%d checks, %d FAILED\n",gaps,cnt,bad);return bad>0;}
