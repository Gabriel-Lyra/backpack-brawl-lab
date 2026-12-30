// The game draws bags much darker than their shop pictures. This averages how each bag really looks over screenshots with known boards
// and stores that in data/icons.bin. usage: learn_bags <list>, where a line is "<raw rgb file> <width> <height> <board top y> <board text>"
#include "../src/read.hpp"
#include "../src/fill.hpp"
vector<Item> IT;vector<array<Shape,4>>SH;Par PR;
vector<unsigned char> slurp(const string&f){ifstream q(f,ios::binary);return vector<unsigned char>((istreambuf_iterator<char>(q)),{});}
int main(int c,char**v){loadItems("data/items.txt");mkShapes();auto ib=slurp("data/icons.bin");Reader R;R.init(ib.data(),ib.size());int P=IP();struct Acc{vector<double>s;vector<int>n;};map<int,Acc>M;ifstream q(v[1]);string f;int w,h;float y0;while(q>>f>>w>>h>>y0){string l;getline(q,l);Build b=parseBuild(l);auto raw=slurp(f);Shot S{w,h,raw.data(),3};float u=w/1080.f;Img I=R.grab(S,{8*u,y0,118.2f*u});vector<Found>F;for(auto&p:b.v){string k=IT[p.it].k;F.push_back({idOf(k.substr(0,k.find_first_of("+#"))),p.y,p.x,p.r,1});}auto m=R.cover(I,F);
  for(auto&p:b.bags){int id=idOf(baseName(IT[p.it].k));Icon*ic=nullptr;for(auto&i:R.ic)if(i.it==id)ic=&i;if(!ic)continue;Acc&a=M[id];a.s.resize(ic->w*ic->h*3);a.n.resize(ic->w*ic->h);int W=p.r%2?ic->h:ic->w,H=p.r%2?ic->w:ic->h;for(int y=0;y<ic->h;y++)for(int x=0;x<ic->w;x++){int X=x,Y=y;if(p.r==1){X=W-1-y;Y=x;}else if(p.r==2){X=W-1-x;Y=H-1-y;}else if(p.r==3){X=y;Y=H-1-x;}int at=(p.y*P+R.PAD+Y)*I.w+p.x*P+R.PAD+X;
     bool own=false;for(auto&z:SH[id][0].c)own|=y/P==z.first&&x/P==z.second;if(!own||m[at])continue;for(int k=0;k<3;k++)a.s[(y*ic->w+x)*3+k]+=I.v[at*3+k];a.n[y*ic->w+x]++;}}}
 // write back
 size_t z=4;int n=ib[2]|ib[3]<<8;for(int i=0;i<n;i++){int k=ib[z++];string s((char*)&ib[z],k);z+=k;int W=ib[z++]*P,H=ib[z++]*P;int id=idOf(s);if(M.count(id)){Acc&a=M[id];int have=0,all=IT[id].cells.size()*P*P;for(int x:a.n)have+=x>0;printf("%-20s %3d%% of its picture seen\n",s.c_str(),100*have/all);if(have>.9*all)for(int q=0;q<W*H;q++){if(!a.n[q]){ib[z+q*2]&=~1;continue;}int r[3];for(int j=0;j<3;j++)r[j]=min(255.,a.s[q*3+j]/a.n[q]);int p=(r[0]>>3)<<11|(r[1]>>3)<<6|(r[2]>>3)<<1|1;ib[z+q*2]=p;ib[z+q*2+1]=p>>8;}}z+=W*H*2;}
 ofstream("data/icons.bin",ios::binary).write((char*)ib.data(),ib.size());}
