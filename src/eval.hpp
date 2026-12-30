#pragma once
#include "place.hpp"
#ifndef __wasm__
#include <thread>
#include <atomic>
#endif
struct Foe{Board b;float hp=0;float w=1;};
// mean result vs a field. Same seeds for every candidate, so differences are the board's and not luck.
inline float fightAll(Fight&f,const Board&b,const vector<Board>&O,float hp,int reps,unsigned long long sd,float*win=nullptr){float s=0,w=0;int n=0;for(int r=0;r<reps;r++)for(auto&o:O){bool sw=n&1;float x=sw?1-f.go(o,b,hp,sd+n*977):f.go(b,o,hp,sd+n*977);float m=sw?-f.margin():f.margin();w+=x;s+=x+.5f*m;n++;}if(win)*win=w/n;return s/n;}
// random legal neighbour of a full layout
inline bool nudge(Build&n,const Build&cur,Rng&g,Board&cb){int k=cur.v.size();for(int t=0;t<30;t++){n=cur;int i=g.i(k);if(k>1&&g.i(5)<3){int j=g.i(k);if(i==j)continue;swap(n.v[i].x,n.v[j].x);swap(n.v[i].y,n.v[j].y);if(g.i(2))n.v[i].r=g.i(4);if(g.i(2))n.v[j].r=g.i(4);if(g.i(3)==0){n.v[i].x+=g.i(3)-1;n.v[i].y+=g.i(3)-1;}}else{if(g.i(2)){n.v[i].x+=g.i(3)-1;n.v[i].y+=g.i(3)-1;}else{n.v[i].x=g.i(GW);n.v[i].y=g.i(GH);}n.v[i].r=g.i(4);}if(compileBoard(n,cb))return true;}return false;}
// step 2: a change is kept only if it wins a cheap screen AND a larger confirmation on fresh seeds.
// Judging moves on a handful of fights just learns lucky rolls (see tests/exam_place.cpp).
inline Build refine(Fight&f,const Build&start,const vector<Board>&O,float hp,Rng&g,int iters,int reps=3){Build cur=start,n;Board cb,nb;if(!cur.v.size()||!compileBoard(cur,cb))return start;
 for(int z=0;z<iters;z++){if(!nudge(n,cur,g,nb))continue;unsigned long long sd=g.n()>>8;if(fightAll(f,nb,O,hp,reps,sd)<=fightAll(f,cb,O,hp,reps,sd)+.004f)continue;sd=g.n()>>8;if(fightAll(f,nb,O,hp,reps*6,sd)<=fightAll(f,cb,O,hp,reps*6,sd)+.002f)continue;cur=n;cb=nb;}
 cur.score=fightAll(f,cb,O,hp,20,g.n()>>8);return cur;}
// successive halving: many packings, cheap test, better test, refine the finalists, pick on fresh seeds
inline Build placeBest(Fight&f,int hero,const vector<Placed>&bags,const vector<int>&items,const vector<Board>&O,float hp,Rng&g,int starts=40,int iters=700,int finals=3){vector<pair<float,Build>>C;auto srt=[&]{sort(C.begin(),C.end(),[](auto&a,auto&b){return a.first>b.first;});};
 for(int i=0;i<starts;i++){Packer k(hero,bags,items);Build b=k.run(g,60000);Board x;if(b.v.size()<items.size()||!compileBoard(b,x))continue;C.push_back({fightAll(f,x,O,hp,4,g.n()>>8),b});}
 if(C.empty())return pack(hero,bags,items,g,600000);srt();if(C.size()>10)C.resize(10);for(auto&c:C){Board x;compileBoard(c.second,x);c.first=fightAll(f,x,O,hp,30,31337);}srt();if((int)C.size()>finals)C.resize(finals);size_t m=C.size();
 for(size_t i=0;i<m;i++)C.push_back({0,refine(f,C[i].second,O,hp,g,iters)});unsigned long long sd=g.n()>>8;for(auto&c:C){Board x;compileBoard(c.second,x);c.first=fightAll(f,x,O,hp,60,sd);}srt();C[0].second.score=C[0].first;return C[0].second;}
#ifndef __wasm__
template<class F>void par(int n,F fn){atomic<int>k{0};vector<thread>t;for(int w=0;w<2;w++)t.emplace_back([&]{Fight*f=new Fight;for(int i;(i=k++)<n;)fn(i,*f);delete f;});for(auto&x:t)x.join();}
#endif
inline string ser(const Build&b){ostringstream o;o<<b.hero;for(auto*q:{&b.bags,&b.v})for(auto&p:*q)o<<" "<<baseName(IT[p.it].k)<<"@"<<p.y<<","<<p.x<<","<<p.r*90;if(b.lvl>=0)o<<" level:"<<lvlName(b.lvl)<<(b.lvl2>=0?"/"+lvlName(b.lvl2):"");if(b.hl)o<<" hero-level:"<<b.hl;if(b.hp>0)o<<" health:"<<b.hp;for(auto&z:b.boons)o<<" boon:"<<z.k<<"="<<z.val;return o.str();}
