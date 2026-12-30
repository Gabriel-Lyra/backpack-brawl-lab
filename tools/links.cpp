#include "../src/board.hpp"
vector<Item> IT;vector<array<Shape,4>>SH;Par PR;
int main(int c,char**v){loadItems("data/items.txt");mkShapes();for(auto&r:loadBoards("data/boards.txt"))if(r.name==v[1]){Board b;compileBoard(r.b,b);for(int i=0;i<b.n;i++){printf("%-20s bag%s ->",IT[b.c[i].it].k.c_str(),b.c[i].inside?"*":" ");for(int j=0;j<b.c[i].nl;j++)printf(" %s",IT[b.c[b.c[i].l[j]].it].k.c_str());puts("");}}}
