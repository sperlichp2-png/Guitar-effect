// Změří každý model: srovnání hlasitosti (dB), míra zkreslení 0–10, zátěž v %, jas
#include "../app/src/main/cpp/engine.h"
#include <cstdio>
#include <fstream>
#include <iterator>
using namespace gtr;
static std::vector<uint8_t> slurp(const std::string&p){std::ifstream f(p,std::ios::binary);std::vector<char>v((std::istreambuf_iterator<char>(f)),{});return {v.begin(),v.end()};}
int main(int c,char**v){std::string D=v[1];auto w=slurp(D+"demo/riff.wav");std::vector<float>x;float sr;parseWav(w.data(),w.size(),x,sr);x.resize(48000*4/NB*NB);
 auto lev=[&](Net&n,float g,float*br){std::vector<float>i(x),o(x.size());for(float&q:i)q*=g;for(size_t k=0;k<x.size();k+=NB)n.run(&i[k],&o[k],NB);double e=0,h=0;Biquad a,b,d;a.hp(90,.7,SR);b.lp(5000,.7,SR);d.hp(1800,.7,SR);for(float s:o){float y=b.run(a.run(s));e+=y*y;y=d.run(y);h+=y*y;}if(br)*br=10*log10(h/e+1e-9);return 10*log10(e/o.size()+1e-14);};
 for(int k=2;k<c;k++){auto b=slurp(D+"amp/"+v[k]+".bin");auto m=parseModel(b.data(),b.size());auto n=m?Net::make(*m,false):nullptr;if(!n){fprintf(stderr,"nejde: %s\n",v[k]);return 1;}float br;auto t=std::chrono::steady_clock::now();double a=lev(*n,1,&br);double s=std::chrono::duration<double>(std::chrono::steady_clock::now()-t).count()/4*100;double lo=lev(*n,.1f,nullptr);// 20 dB na vstupu
 printf("%s %.2f %.2f %.1f %.1f\n",v[k],-20-a,std::max(0.,(20-(a-lo))/2),s,br);}}
