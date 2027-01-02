// Builds data/pool_<round>.txt: who is in the pool, how each fights, how strong each is, and how much every probe moves the average build.
// usage: pool <round 9|15>
#include "../src/profile.hpp"
#include "../src/league.hpp"
#include <set>
#include <chrono>
vector<Item> IT;vector<array<Shape,4>>SH;Par PR;
int main(int c,char**v){int round=atoi(v[1]);loadAllLevels("data/");mkShapes();useful(0,0);Econ E;E.load("data/econ.txt");Pool P;P.round=round;vector<vector<float>>PX;P.hp=E.R[round-1].hp;auto t0=chrono::steady_clock::now();auto el=[&]{return chrono::duration<double>(chrono::steady_clock::now()-t0).count();};
 const string lv=round>=15?"level:10/5":"level:7/3";set<string>seen;map<string,int>num;auto add=[&](string nm,Build b,bool own){if(!own||b.lvl<0)readToken(b,lv);b.hp=0;for(auto&p:b.v){size_t w=IT[p.it].k.find('*');if(w!=string::npos)p.it=grown(idOf(IT[p.it].k.substr(0,w)),6);}/* late fights bring items that grew for longer than a round 15 board can have */Member m;m.b.n=0;if(!compileBoard(b,m.b)||b.v.size()<4)return;m.text=ser(b);if(!seen.insert(m.text).second)return;m.hero=b.hero;int k=++num[nm];m.name=nm+(k>1?"-"+to_string(k):"");P.m.push_back(m);};
 if(round>=15){for(auto&r:loadBoards("data/fights.txt"))if(r.name.find("crow4")==string::npos&&r.name.find("maks")==string::npos)add("real:"+r.name.substr(0,r.name.find(' ')),r.b,true);for(auto&r:loadBoards("data/boards.txt"))if(r.kind=="strong")add("player:"+r.name.substr(0,r.name.find(' ')),r.b,false);}
 {ifstream q("data/field_"+to_string(round)+".txt");string l;while(getline(q,l)){Build b=parseBuild(l);add(string("evolved:")+HERO[b.hero],b,false);}}
 // the four best plans of each hero by wins a run (made-up ones only: player boards are in already)
 for(int h=1;h<7;h++){ifstream q("data/plans_"+to_string(h)+".txt");string l;vector<vector<string>>L;while(getline(q,l)){vector<string>p;istringstream z(l);string t;while(getline(z,t,'|'))p.push_back(t);if(p.size()>=9&&p[0].compare(0,7,"player:"))L.push_back(p);}stable_sort(L.begin(),L.end(),[](auto&a,auto&b){return atof(a[1].c_str())>atof(b[1].c_str());});for(size_t k=0;k<L.size()&&k<8;k++)add(string("plan:")+HERO[h],parseBuild(L[k][round>=15?8:7]),false);}
 int N=P.m.size();printf("%d members\n",N);vector<vector<float>>M(N,vector<float>(N,0));vector<pair<int,int>>J;for(int i=0;i<N;i++)for(int j=i+1;j<N;j++)J.push_back({i,j});par(J.size(),[&](int k,Fight&f){int i=J[k].first,j=J[k].second;float a=edge(f,P.m[i].b,P.m[j].b,P.hp,4),b=edge(f,P.m[j].b,P.m[i].b,P.hp,4);M[i][j]=(a-b)/2;M[j][i]=-M[i][j];});printf("edges %.0fs\n",el());
 for(int i=0;i<N;i++){for(float x:M[i])P.m[i].rating+=x/N;}auto O=P.foes();par(N,[&](int i,Fight&f){P.m[i].t=traitsOf(f,P.m[i].b,O,M[i],P.hp,3);});P.cuts();
 // each probe gets the dose that moves the average build by 15 points
 P.p=newProbes();for(auto&p:P.p)arm(p,1);vector<vector<int>>S(N);vector<vector<Board>>Q(N);vector<vector<float>>e(N);for(int i=0;i<N;i++){S[i]=sample(P,M[i],13);for(int j:S[i])if(j!=i){Q[i].push_back(O[j]);e[i].push_back(M[i][j]);}}
 for(auto&p:P.p){auto mean=[&](float amt,int reps,vector<float>&x){arm(p,amt);x.assign(N,0);par(N,[&](int i,Fight&f){x[i]=probe(f,P.m[i].b,Q[i],e[i],p,P.hp,reps,909+reps);});float s=0;for(float z:x)s+=z/N;return s;};
  vector<float>x;float lo=.02f,hi=60;for(int k=0;k<9;k++){float mid=sqrtf(lo*hi);if(fabsf(mean(mid,4,x))<15)lo=mid;else hi=mid;}float amt=sqrtf(lo*hi);p.mean=mean(amt,40,x);PX.push_back(x);arm(p,amt);printf("%-10s dose %6.2f  average %+.1f  %.0fs\n",p.id,amt,p.mean,el());fflush(stdout);}
 for(size_t k=0;k<P.p.size();k++)P.p[k].sd=0;for(int i=0;i<N;i++){vector<float>x;for(auto&q:PX)x.push_back(q[i]);x=centred(P.p,x);for(size_t k=0;k<x.size();k++)P.p[k].sd+=x[k]*x[k]/N;}for(auto&p:P.p)p.sd=sqrtf(p.sd);
 ofstream("data/pool_"+to_string(round)+".txt")<<P.save();
 // one ready-made profile a member, for the overview
 {ofstream o("data/pool_"+to_string(round)+".json");o.precision(3);o<<"[";for(int i=0;i<N;i++){Profile r;r.edges=M[i];rate(P,r);auto&m=P.m[i];o<<(i?",\n":"")<<"{\"n\":\""<<m.name<<"\",\"h\":"<<m.hero<<",\"r\":"<<m.rating<<",\"p\":"<<r.pctStrong<<",\"k\":"<<m.kinds<<",\"vs\":[";for(size_t k=0;k<r.kindsVs.size();k++){auto&q=r.kindsVs[k];o<<(k?",":"")<<"["<<q.kind<<","<<q.v<<","<<q.se<<"]";}o<<"],\"pr\":[";for(size_t k=0;k<P.p.size();k++)o<<(k?",":"")<<PX[k][i];o<<"],\"tr\":[";for(int k=0;k<NTR;k++)o<<(k?",":"")<<m.t.v[k];o<<"],\"t\":\""<<m.text<<"\"}";}o<<"]\n";}
 for(auto&m:P.m){printf("%-22s %-10s %+.2f ",m.name.c_str(),HERO[m.hero],m.rating);for(size_t k=0;k<KINDS.size();k++)if(m.kinds>>k&1)printf(" %s",KINDS[k].id);puts("");}printf("%.0fs\n",el());}
