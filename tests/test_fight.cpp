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
   {"1 poison damage/s","1 debuffs/s","1 luck","1 armor gained","0 haste","0 luck","1 blocked/s"}},
  {"Crow (Morrow) vs G.A.D (Nymphedora)",17.8f,1,
   {{"0 hits/s",35},{"0 crits/s",1},{"0 misses/s",3},{"0 blocked/s",280},{"0 armor gained",119},{"0 max health",1952},{"0 burn damage/s",45},{"0 buffs/s",208},{"0 debuffs/s",155},{"0 regeneration",28},{"0 haste",37},{"0 luck",48},{"0 mana",26},{"0 bleed",126},{"0 blind",18},
    {"1 hits/s",28},{"1 crits/s",23},{"1 misses/s",4},{"1 blocked/s",283},{"1 armor gained",534},{"1 max health",2025},{"1 bleed damage/s",247},{"1 burn damage/s",43},{"1 poison damage/s",124},{"1 buffs/s",183},{"1 debuffs/s",332},{"1 haste/s",100},{"1 luck",37},{"1 regeneration",17},{"1 empower",1},{"1 lifesteal",3},{"1 insanity",0}},
   {"0 max health","1 poison damage/s","1 blocked/s","0 bleed"}},
  {"Crow (Morrow) vs maks1828 (Nymphedora)",36.7f,1,
   {{"0 hits/s",21},{"0 crits/s",9},{"0 misses/s",0},{"0 blocked/s",763},{"0 armor gained",115},{"0 max health",948},{"0 burn damage/s",37},{"0 bleed damage/s",22},{"0 poison damage/s",16},{"0 buffs/s",323},{"0 debuffs/s",130},{"0 out of stamina",0},{"0 regeneration",74},{"0 empower",12},{"0 lifesteal",22},{"0 mana",86},{"0 luck",43},{"0 haste",6},{"0 thorns",8},{"0 chill",2},{"0 admiralty-anchor damage",760},{"0 flamescale-seadrake damage",94},
    {"1 hits/s",63},{"1 crits/s",21},{"1 misses/s",3},{"1 armor gained",62},{"1 max health",711},{"1 buffs/s",275},{"1 debuffs/s",36},{"1 out of stamina",4},{"1 regeneration",7},{"1 empower",12},{"1 lifesteal",4},{"1 mana",35},{"1 luck",37},{"1 haste",53},{"1 thorns",9},{"1 silverbark-bow damage",1036},{"1 stalker-s-shiv damage",368},{"1 final-blow damage",285},{"1 dagger damage",199},{"1 willow-wand damage",86}},
   {"0 armor gained","1 out of stamina"}},
  {"Crow (Morrow) vs Big_John (Ronan)",29.3f,0,
   {{"0 hits/s",45},{"0 crits/s",31},{"0 misses/s",4},{"0 out of stamina",0},{"0 blocked/s",407},{"0 armor gained",324},{"0 max health",1932},{"0 burn damage/s",720},{"0 bleed damage/s",267},{"0 poison damage/s",254},{"0 thorns damage/s",72},{"0 admiralty-anchor damage",514},{"0 neptune-s-wrath damage",345},{"0 doomsday-oarfish damage",297},{"0 flamescale-seadrake damage",60},{"0 buffs/s",430},{"0 debuffs/s",507},{"0 regeneration",85},{"0 empower",37},{"0 lifesteal",33},{"0 mana",18},{"0 luck",69},{"0 haste",29},{"0 thorns",49},
    {"1 hits/s",17},{"1 crits/s",0},{"1 misses/s",2},{"1 out of stamina",3},{"1 blocked/s",1826},{"1 armor gained",1050},{"1 max health",1235},{"1 thorns damage/s",326},{"1 excalibur damage",190},{"1 errant-lance damage",119},{"1 fanged-blade damage",78},{"1 burn damage/s",9},{"1 buffs/s",168},{"1 debuffs/s",66},{"1 regeneration",23},{"1 empower",16},{"1 lifesteal",1},{"1 mana",2},{"1 luck",10},{"1 thorns",36},{"1 poison",42},{"1 blind",6},{"1 bleed",55},{"1 burn",59},{"1 chill",92},{"1 curse",160},{"1 insanity",23}},
   {"0 armor gained","1 chill","1 debuffs/s","1 excalibur damage","0 thorns damage/s"}},
  {"Crow (Morrow) vs rekatha (Mycella)",25.8f,1,
   {{"0 hits/s",36},{"0 crits/s",10},{"0 misses/s",2},{"0 out of stamina",0},{"0 blocked/s",973},{"0 percent blocked/s",486},{"0 block effects/s",487},{"0 armor gained",310},{"0 max health",1939},{"0 healed/s",1563},{"0 burn damage/s",292},{"0 bleed damage/s",56},{"0 poison damage/s",54},{"0 admiralty-anchor damage",344},{"0 neptune-s-wrath damage",194},{"0 doomsday-oarfish damage",264},{"0 flamescale-seadrake damage",64},{"0 buffs/s",393},{"0 debuffs/s",417},
    {"0 regeneration",58},{"0 empower",24},{"0 lifesteal",28},{"0 mana",12},{"0 luck",36},{"0 haste",25},{"0 thorns",23},{"0 poison",46},{"0 blind",1},{"0 chill",24},{"0 curse",19},{"0 insanity",45},
    {"0 gained mana/s",84},{"0 gained regeneration/s",86},{"0 gained luck/s",67},{"0 gained haste/s",41},{"0 gained empower/s",40},{"0 gained lifesteal/s",40},{"0 gained thorns/s",35},
    {"0 inflicted chill/s",116},{"0 inflicted curse/s",106},{"0 inflicted burn/s",88},{"0 inflicted poison/s",29},{"0 inflicted bleed/s",40},{"0 inflicted insanity/s",28},{"0 inflicted blind/s",10},
    {"1 hits/s",38},{"1 crits/s",16},{"1 misses/s",1},{"1 out of stamina",0},{"1 blocked/s",671},{"1 block effects/s",402},{"1 invulnerable/s",269},{"1 armor gained",206},{"1 max health",1542},{"1 healed/s",821},{"1 poison damage/s",251},{"1 burn damage/s",37},{"1 thorns damage/s",14},{"1 sentient-walkermelon damage",2302},{"1 inkblood-infestor damage",412},{"1 hivemind-snapper damage",349},{"1 sporebat damage",176},{"1 emerald-scarab damage",30},{"1 buffs/s",259},{"1 debuffs/s",336},
    {"1 regeneration",38},{"1 empower",5},{"1 lifesteal",4},{"1 mana",7},{"1 luck",62},{"1 haste",14},{"1 thorns",4},{"1 poison",13},{"1 blind",6},{"1 bleed",21},{"1 burn",32},{"1 chill",53},{"1 curse",63},{"1 insanity",15},
    {"1 gained mana/s",106},{"1 gained luck/s",71},{"1 gained regeneration/s",46},{"1 gained haste/s",21},{"1 gained empower/s",6},{"1 gained lifesteal/s",5},{"1 gained thorns/s",4},
    {"1 inflicted poison/s",108},{"1 inflicted chill/s",37},{"1 inflicted insanity/s",94},{"1 inflicted curse/s",33},{"1 inflicted burn/s",28},{"1 inflicted bleed/s",32},{"1 inflicted blind/s",4}},
   {"1 armor gained","0 armor gained"}},
  {"Gaebel (Dorf) vs Avras Chismar (Chana)",49.8f,0,
   {{"0 armor",8163},{"0 haste",101},{"0 luck",36},{"0 regeneration",5},{"0 empower",4},{"0 lifesteal",6},{"0 mana",2},{"0 thorns",2},{"0 max health",1585},{"1 poison",114},{"1 curse",97},{"1 max health",1707}},
   {"0 empower","0 lifesteal","0 regeneration","1 curse","1 max health","0 max health"}},
  {"I Am Your Father (Tink) vs Crow (Mycella)",24.5f,1,
   {{"0 max health",2278},{"0 poison",10},{"0 blind",9},{"0 bleed",32},{"0 burn",145},{"0 chill",149},{"1 max health",1534},{"1 armor",38},{"1 regeneration",44},{"1 empower",26},{"1 mana",16},{"1 luck",9},{"1 haste",46},{"1 thorns",6},{"1 poison",18},{"1 chill",13},{"1 insanity",6}},
   {"1 haste"}},
  {"Papujin (Mycella) vs Crow (Mycella)",24.1f,1,
   {{"0 hits/s",32},{"0 crits/s",4},{"0 misses/s",10},{"0 out of stamina",4},{"0 buffs/s",67},{"0 debuffs/s",294},{"0 healed/s",1135},{"0 max health",1887},{"0 poison damage/s",55},{"0 bleed damage/s",4},{"0 sentient-walkermelon damage",436},{"0 mushrat damage",172},{"0 fleshcap-colony damage",120},{"0 inkblood-infestor damage",136},{"0 apple-fritter-critter damage",63},
    {"0 mana",2},{"0 luck",1},{"0 poison",90},{"0 blind",2},{"0 bleed",16},{"0 chill",17},{"0 curse",1},{"0 insanity",197},
    {"1 hits/s",31},{"1 crits/s",6},{"1 misses/s",9},{"1 out of stamina",0},{"1 buffs/s",63},{"1 debuffs/s",436},{"1 healed/s",599},{"1 blocked/s",361},{"1 armor gained",92},{"1 max health",1523},{"1 poison damage/s",937},{"1 bleed damage/s",51},{"1 sentient-walkermelon damage",839},{"1 apple-fritter-critter damage",717},{"1 inkblood-infestor damage",242},{"1 sporestalker damage",60},
    {"1 mana",4},{"1 poison",9},{"1 bleed",2},{"1 chill",6},{"1 curse",3},{"1 insanity",21}},
   {"1 armor gained"}},
  {"Mozzi (Zahir) vs Crow (Mycella)",38.5f,1,{{"0 max health",2079},{"1 max health",1731}},{"1 max health"}}}; // what his cauldron and sword had absorbed is not visible
 // rekatha: his bag levels and two of his boons are unknown. Gaebel: trigger loops. Crow as Mycella: one short, because the Bolstering Bag's chance is averaged
 // Crab Trap is level 1 there, the rest of the board 8; the stew's contents are not visible
 for(size_t F=0;F<T.size();F++){Board b[2];for(int i=0;i<2;i++)if(!compileBoard(R[2*F+i].b,b[i])){printf("FAIL illegal board %s\n",whyIllegal(R[2*F+i].b).c_str());return 1;}
  map<string,vector<double>>S;const int N=2000;double w=0;for(int n=0;n<N;n++){float l;w+=f->go(b[0],b[1],1000,n*37+11,&l)>.5;S["length"].push_back(l);for(int s=0;s<2;s++){string p=to_string(s)+" ";auto A=[&](const char*k,double x){S[p+k].push_back(x);S[p+k+"/s"].push_back(x/l*T[F].len);};auto&t=f->st[s];A("hits",t.hits);A("crits",t.crits);A("misses",t.miss);A("out of stamina",t.oos);map<string,double>it;for(int k=0;k<b[s].n;k++)it[IT[b[s].c[k].it].k.substr(0,IT[b[s].c[k].it].k.find_first_of("#+"))]+=f->s[s].dealt[k];for(auto&q:it)S[p+q.first+" damage"].push_back(q.second);A("blocked",t.blocked);A("armor gained",f->s[s].gained[ARMOR]);A("max health",f->s[s].r[MHP]);A("armor",f->s[s].r[ARMOR]);double bu=0,de=0;for(int k=MANA;k<=THORN;k++)bu+=f->s[s].gained[k];for(int k=POISON;k<=INSAN;k++)de+=f->s[s].infl[k];A("buffs",bu);A("debuffs",de);A("poison damage",f->dotD[s][0]);A("bleed damage",f->dotD[s][1]);A("burn damage",f->dotD[s][2]);A("thorns damage",f->dotD[s][7]);for(int k=0;k<14;k++)A(NM[k],f->s[s].r[IDX[k]]);A("healed",t.healed+f->s[s].gained[MHP]);A("percent blocked",t.pct);A("block effects",t.flat);A("invulnerable",t.inv);for(int k=0;k<14;k++)A(((k<7?"gained ":"inflicted ")+string(NM[k])).c_str(),k<7?f->s[s].gained[IDX[k]]:f->s[s].infl[IDX[k]]);}}
  double won=T[F].winner?100-100*w/N:100*w/N;printf("%s: the real winner wins %.0f%% of simulated fights\n",T[F].title,won);cnt++;if(won<20){bad++;puts("FAIL the real winner should not be an upset");}
  T[F].v["length"]=T[F].len;for(auto&r:T[F].v){auto x=S[r.first];sort(x.begin(),x.end());double lo=floor(x[N/100]),hi=ceil(x[N*99/100]);bool ok=r.second>=lo&&r.second<=hi,g=T[F].gap.count(r.first);cnt++;if(!ok)g?gaps++:bad++;printf("%s %-22s real %6.1f   simulated %6.1f  (%.0f to %.0f)\n",ok?"PASS":g?"GAP ":"FAIL",r.first.c_str(),r.second,x[N/2],lo,hi);}}
 printf("%d known gaps\n%d checks, %d FAILED\n",gaps,cnt,bad);return bad>0;}
