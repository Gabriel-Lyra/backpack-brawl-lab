// Real fights, read from in-game statistics, against the simulator's average. One real fight is one roll of the
// dice, so the bands are wide. They catch broken rules, not small errors. Counts are scaled to the real length, because a
// simulated fight that ends sooner has fewer of everything. Boards: data/fights.txt
#include "../src/league.hpp"
#include <map>
vector<Item> IT;vector<array<Shape,4>>SH;Par PR;int bad=0,cnt=0;
void ck(const string&n,double g,double real,double rel,double abs_=0){double tol=max(rel*fabs(real),abs_);bool ok=fabs(g-real)<=tol;bad+=!ok;cnt++;printf("%s %-46s real %6.0f   simulated %6.0f\n",ok?"PASS":"FAIL",n.c_str(),real,g);}
int main(){loadAllLevels("data/");mkShapes();auto R=loadBoards("data/fights.txt");map<string,double>h;double m[2][NR]={},t[2][5]={},burn=0,len=0,win=0;int N=0;Fight*f=new Fight;
 // the block totals put Crow's items between level 1 and mid, and Olden's between mid and max; base health is inferred, not known
 for(const char*a:{"1","mid"})for(const char*b:{"mid","max"}){Build x=R[0].b,y=R[1].b;readToken(x,string("level:")+a);readToken(y,string("level:")+b);Board p,q;if(!compileBoard(x,p)||!compileBoard(y,q)){puts("illegal board");return 1;}
  for(int i=0;i<250;i++){float l;win+=f->go(p,q,1100,i*37+11,&l);len+=l;N++;for(int s=0;s<2;s++){for(int k=0;k<NR;k++)m[s][k]+=f->s[s].r[k];double z[5]={(double)f->st[s].hits,(double)f->st[s].crits,(double)f->st[s].miss,(double)f->st[s].oos,f->st[s].blocked};for(int k=0;k<5;k++)t[s][k]+=z[k];}for(int k=0;k<p.n;k++)h[baseName(IT[p.c[k].it].k)]+=max(0,f->s[0].x[k].hits);burn+=f->dotD[0][2];}}
 auto A=[&](double v){return v/N;};printf("Crow (Morrow) vs OldenGloss96 (Pepper), 8.1.2. Olden won; simulated Olden win chance %.0f%%\n",100-100*A(win));
 ck("fight length (s)",A(len),32.6,.2);
 ck("Dragon's Tail Jelly hits per 32.6s",A(h["dragon-s-tail-jelly"])*32.6/A(len),17,.25);ck("Admiralty Anchor hits per 32.6s",A(h["admiralty-anchor"])*32.6/A(len),13,.25);ck("Frost Cleaver hits per 32.6s",A(h["frost-cleaver"])*32.6/A(len),13,.25);ck("Firestarter hits per 32.6s",A(h["firestarter"])*32.6/A(len),10,.35);ck("Slithering Lobster hits per 32.6s",A(h["slithering-lobster"])*32.6/A(len),10,.25);ck("Flamescale Seadrake hits per 32.6s",A(h["flamescale-seadrake"])*32.6/A(len),9,.35);ck("Nebula Jelly hits per 32.6s",A(h["nebula-jelly"])*32.6/A(len),8,.25);
 ck("Crow total hits per 32.6s",A(t[0][0])*32.6/A(len),80,.2);ck("Crow crits per 32.6s",A(t[0][1])*32.6/A(len),37,.35);ck("Crow misses per 32.6s",A(t[0][2])*32.6/A(len),6,.6);ck("Crow max health at the end",A(m[0][MHP]),908,.3);ck("Crow burn damage per 32.6s",A(burn)*32.6/A(len),1460,.35);
 ck("Olden total hits per 32.6s",A(t[1][0])*32.6/A(len),33,.2);ck("Olden crits per 32.6s",A(t[1][1])*32.6/A(len),22,.35);ck("Olden misses per 32.6s",A(t[1][2])*32.6/A(len),2,0,2);ck("Olden max health at the end",A(m[1][MHP]),1682,.3);ck("Olden blocked per 32.6s",A(t[1][4])*32.6/A(len),1697,.35);ck("Olden empower at the end",A(m[1][EMP]),26,.35);ck("Olden lifesteal at the end",A(m[1][LS]),37,.35);ck("Olden regeneration at the end",A(m[1][REGEN]),44,.35);ck("Olden haste at the end",A(m[1][HASTE]),24,.45);
 printf("%d checks, %d FAILED\n",cnt,bad);return bad>0;}
