// Compare and fewest swaps, on the round 16 board the player built.
#include "../src/coach.hpp"
#include "../src/league.hpp"
vector<Item> IT;vector<array<Shape,4>>SH;Par PR;int bad=0,n=0;
void ok(bool c,const string&s){n++;if(!c)bad++;printf("%s %s\n",c?"ok  ":"FAIL",s.c_str());}
int main(){loadAllLevels("data/");mkShapes();useful(0,0);string il;{ifstream f("examples/storage.txt");getline(f,il);getline(f,il);}Build y=parseBuild(readLine("data/yours.txt",1)),m=parseBuild(readLine("data/yours.txt",0));string bg;{istringstream q(readLine("data/yours.txt",1));string t;while(q>>t){size_t a=t.find('@');if(a==string::npos||IT[idOf(t.substr(0,a))].bag)bg+=t+" ";}}Lab L=readLab(bg,il,983);L.foes=foesFor(15);Fight F;
 Sum a=measure(F,L,y,20),b=measure(F,L,m,20);{float bw=measure(F,L,m,200).win,aw=measure(F,L,y,200).win;/* the lead was larger before trigger loops: this board was searched without them */ok(bw>aw+.02f,"the searched board beats the player's: "+to_string(bw)+" vs "+to_string(aw));}ok(b.inf[CURSE]>2*a.inf[CURSE],"and the report shows why: far more curse");ok(a.lost>1&&b.lost<1,"anchor and trident lose swings to stamina");ok(sumJson(a).find("\"admiralty-anchor\"")!=string::npos,"damage by item is in the report");
 ok(fabsf(duel(F,y,m,983,1000)+duel(F,m,y,983,1000)-1)<.04f,"a duel is fair to both sides");
 auto t0=chrono::steady_clock::now();Build c=y;float w0=0,w=0;int steps=0;for(int k=0;k<5;k++){float p,q;Build d=oneStep(F,L,c,k+1,&p,&q);if(!k)w0=p;if(key(d)==key(c))break;steps++;w=q;c=d;}double s=chrono::duration<double>(chrono::steady_clock::now()-t0).count();float f0=winRate(F,L,y,100,5),f1=winRate(F,L,c,100,5);printf("     %d single changes: %.1f%% -> %.1f%% in %.0fs on one core\n",steps,100*f0,100*f1,s);ok(f1>f0+.10f,"a few single changes add at least 10 points");(void)w0;(void)w;
 printf("%d checks, %d FAILED\n",n,bad);return bad>0;}
