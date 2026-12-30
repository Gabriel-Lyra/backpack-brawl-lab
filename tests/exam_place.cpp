// Exam: same items, same bags, scrambled. Is the optimizer's layout at least as good as the player's, on unseen fights?
#include "../src/eval.hpp"
vector<Item> IT;vector<array<Shape,4>>SH;Par PR;
int main(){loadItems("data/items.txt");mkShapes();auto R=loadBoards("data/boards.txt");vector<Board>B(R.size());for(size_t i=0;i<R.size();i++)compileBoard(R[i].b,B[i]);vector<string>out(R.size());atomic<int>ok{0};
 useful(0,0);for(size_t a=0;a<IT.size();a++)for(size_t b=0;b<IT.size();b++)useful(a,b);
 par(R.size(),[&](int i,Fight&f){vector<Board>O;for(size_t j=0;j<B.size();j++)if((int)j!=i)O.push_back(B[j]);vector<int>it;for(auto&p:R[i].b.v)it.push_back(p.it);Rng g(i*7+3);Build b=placeBest(f,R[i].b.hero,R[i].b.bags,it,O,460,g);Board x;compileBoard(b,x);float h,o,p;fightAll(f,B[i],O,460,200,99991,&h);fightAll(f,x,O,460,200,99991,&o);Build pk=pack(R[i].b.hero,R[i].b.bags,it,g,120000);Board y;compileBoard(pk,y);fightAll(f,y,O,460,200,99991,&p);bool full=b.v.size()==it.size();ok+=full&&o>=h-.02f;char q[200];snprintf(q,200,"%-16s human %5.1f%%  links-only %5.1f%%  optimized %5.1f%%  %s",R[i].name.c_str(),100*h,100*p,100*o,full&&o>=h-.02f?"PASS":"FAIL");out[i]=q;});
 for(auto&s:out)puts(s.c_str());printf("matches or beats the human layout: %d/%zu\n",ok.load(),R.size());return ok<(int)R.size();}
