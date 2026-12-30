// Writes data/foes.txt: the opponents that boards are judged against, one per line as "<4|9|15> <board text>".
#include "../src/league.hpp"
#include <set>
vector<Item> IT;vector<array<Shape,4>>SH;Par PR;
int main(){loadAllLevels("data/");mkShapes();ofstream o("data/foes.txt");set<string>seen;int n=0;auto add=[&](int r,Build b,const char*lv){if(lv)readToken(b,lv);b.hp=0;Board x;if(!compileBoard(b,x))return;Build k=b;k.lvl=k.lvl2=-1;string id=ser(b);if(!seen.insert(id).second)return;o<<r<<" "<<id<<"\n";n++;};
 for(auto&r:loadBoards("data/fights.txt"))if(r.name.find("crow")==string::npos)add(15,r.b,nullptr);for(auto&r:loadBoards("data/boards.txt"))add(15,r.b,"level:10/5");
 for(auto z:{make_pair(4,"level:3/1"),make_pair(9,"level:7/3"),make_pair(15,"level:10/5")}){ifstream q("data/field_"+to_string(z.first)+".txt");string l;while(getline(q,l))add(z.first,parseBuild(l),z.second);}printf("%d opponents\n",n);}
