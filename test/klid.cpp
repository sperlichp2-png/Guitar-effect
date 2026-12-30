// Žádný aparát nesmí bez signálu sám znít: klid jméno jméno… (soubory z assets/amp bez přípony)
#include <cstdio>
#include <fstream>
#include <vector>
#include <cmath>
#include <string>
#include <complex>
#include "../app/src/main/cpp/engine.h"
using namespace gtr;
static std::vector<uint8_t> slurp(const std::string&p){std::ifstream f(p,std::ios::binary);std::vector<char>v((std::istreambuf_iterator<char>(f)),{});return {v.begin(),v.end()};}
int main(int c,char**v){int bad=0;for(int k=1;k<c;k++)for(int lite:{0,1}){auto e=std::make_unique<Engine>();e->g[G_LITE]=lite;auto b=slurp(std::string("app/src/main/assets/amp/")+v[k]+".bin");e->addAsset(v[k],b.data(),b.size(),0);e->setRig(std::string("0\n1|amp|1|")+v[k]+"||0.5,0.5,0.5,0.5,0.5,0.5,0.2\n");float in[96],L[96],R[96];double q=0;std::vector<float>x;
 for(int i=0;i<1500;i++){for(int j=0;j<96;j++)in[j]=i<300?.3f*sinf((i*96+j)*.05f):0;e->process(in,L,R,96);if(i>1200)for(float y:L){x.push_back(y);}}
 double m=0,dc=0;for(float y:x)dc+=y;dc/=x.size();for(float y:x)m=std::max(m,(double)fabs(y-dc));int zc=0;for(size_t i=1;i<x.size();i++)zc+=(x[i-1]-dc<0)!=(x[i]-dc<0);if(m>1e-4)bad++,printf("%-40s lite %d ac %.1e dc %.1e ~%.0f Hz\n",v[k],lite,m,dc,zc*48000./2/x.size());}printf("%s\n",bad?"CHYBA":"vsude ticho");return bad>0;}
