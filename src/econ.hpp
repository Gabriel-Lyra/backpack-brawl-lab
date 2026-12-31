#pragma once
// Shared economy facts: shop odds, recipes, free items. Published numbers unless marked ASSUMED.
#include "board.hpp"
#include <map>
struct Round{float hp;int gold;float r[5];};
struct Econ{vector<Round>R;vector<int>shop[9],freeI[9],start[9],uniq[9],relic,fish[3];vector<vector<int>>craft,leaf,absorb;vector<int>inShop[9];
 int rerolls=2;            // ASSUMED average rerolls a round when estimating luck (the run simulator decides for itself)
 float fishRate[3]={.8f,.4f,.1f}; // ASSUMED catches per round for a Morrow running nets: shallow, deep, abyssal
 int nRar[9][5];
 void load(const char*fn){craft.assign(IT.size(),{});leaf.assign(IT.size(),{});absorb.assign(IT.size(),{});for(auto&a:nRar)for(int&x:a)x=0;ifstream f(fn);string l;while(getline(f,l)){istringstream q(l);string t,h;q>>t;auto rest=[&]{vector<int>v;string k;while(q>>k){int i=idOf(k);if(i>=0)v.push_back(i);}return v;};
   if(t=="ROUND"){int n;Round r;q>>n>>r.hp>>r.gold;r.hp*=HPX;for(float&x:r.r)q>>x;R.push_back(r);}else if(t=="RELIC")relic=rest();else if(t=="FISH"){q>>h;fish[h=="Shallow"?0:h=="Deep"?1:2]=rest();}else if(t=="CRAFT"||t=="LEAF"||t=="ABSORB"){q>>h;int i=idOf(h);auto v=rest();if(i>=0)(t=="CRAFT"?craft:t=="LEAF"?leaf:absorb)[i]=v;}else{q>>h;int i=heroId(h);auto v=rest();(t=="SHOP"?shop:t=="FREE"?freeI:t=="START"?start:uniq)[i]=v;}}
  for(int h=1;h<7;h++){inShop[h].assign(IT.size(),0);for(int i:shop[h]){inShop[h][i]=1;if(IT[i].rar<5)nRar[h][IT[i].rar]++;}}}
 // boards may hold variants ("skewer+coconut", "dagger#max"): their parts are those of the plain item
 const vector<int>&leafOf(int it)const{if(it<(int)leaf.size())return leaf[it];int b=idOf(IT[it].k.substr(0,IT[it].k.find_first_of("#+")));return leaf[b];}
 int goldBy(int round)const{int g=0;for(int i=0;i<round&&i<(int)R.size();i++)g+=R[i].gold;return g;}
 // expected copies of a basic item offered to this hero by the end of a round
 float offers(int hero,int it,int round)const{float l=0;const int r=IT[it].rar;if(r<5&&inShop[hero][it])for(int i=0;i<round&&i<(int)R.size();i++)l+=5*(1+rerolls)*R[i].r[r]/100/nRar[hero][r];
  if(IT[it].bag&&r<5&&inShop[hero][it]){ // published pity rule: a bag at least every 11th item, at the replaced item's rarity
   int same=0;for(int x:shop[hero])same+=IT[x].bag&&IT[x].rar==r;for(int i=0;i<round&&i<(int)R.size();i++){float nat=0;for(int x:shop[hero])if(IT[x].bag&&IT[x].rar<5)nat+=R[i].r[IT[x].rar]/100/nRar[hero][IT[x].rar];l+=5*(1+rerolls)*max(0.f,1/11.f-nat)*R[i].r[r]/100/same;}}
  for(int x:freeI[hero])if(x==it)l+=hero==3&&IT[x].k!="spore"?round/3.f:round;/* one Spore a shop becomes one of three mushrooms */if(hero==6)for(int w=0;w<3;w++)for(int x:fish[w])if(x==it)l+=fishRate[w]*max(0,round-(w?4:0))/fish[w].size();return l;}
 // -ln(chance of having been offered every part needed). Relic and unique are choices, not shop items.
 float luck(const Build&b,int round,string*worst=nullptr,float*hardest=nullptr)const{map<int,int>need;for(auto*q:{&b.bags,&b.v})for(auto&p:*q){if(IT[p.it].rar==6)continue;for(int l:leafOf(p.it))need[l]++;}for(int s:start[b.hero])if(need.count(s))need[s]--;
  float L=0,w=0;for(auto&n:need){if(n.second<=0)continue;float l=offers(b.hero,n.first,round),t=expf(-l),c=t;for(int i=1;i<n.second;i++){t*=l/i;c+=t;}float p=max(1e-6f,1-c),x=-logf(p);L+=x;if(x>w){w=x;if(hardest)*hardest=x;if(worst)*worst=IT[n.first].k+"x"+to_string(n.second);}}return L;}
 int cost(const Build&b)const{int g=0;for(auto*q:{&b.bags,&b.v})for(auto&p:*q)if(IT[p.it].rar!=6)for(int l:leafOf(p.it)){bool fr=false;for(int x:freeI[b.hero])fr|=x==l;for(auto&w:fish)for(int x:w)fr|=x==l&&b.hero==6;if(!fr)g+=IT[l].gold;}for(int s:start[b.hero])if(IT[s].rar<5)g-=IT[s].gold;return max(0,g);}
};
