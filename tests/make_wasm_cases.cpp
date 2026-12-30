#include "../src/eval.hpp"
vector<Item> IT;vector<array<Shape,4>>SH;Par PR;
int main(){loadItems("data/items.txt");mkShapes();auto R=loadBoards("data/boards.txt");ofstream o("/tmp/ser.txt"),j("/tmp/ser.json");vector<Board>B(R.size());for(size_t i=0;i<R.size();i++){compileBoard(R[i].b,B[i]);o<<R[i].name<<"|"<<ser(R[i].b)<<"\n";}Fight f;j<<"[";bool c=0;for(size_t a=0;a<R.size();a++)for(size_t b=a+1;b<R.size();b+=3){float w=0;for(int i=0;i<3000;i++)w+=f.go(B[a],B[b],460,i*13+1);j<<(c?",":"")<<"["<<a<<","<<b<<","<<w/3000<<"]";c=1;}j<<"]";}
