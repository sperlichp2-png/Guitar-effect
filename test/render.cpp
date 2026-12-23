// render <presety.txt> [výstupní složka] : "#id ukázka", pak popis řetězce, prázdný řádek
#include "../app/src/main/cpp/engine.h"
#include <cstdio>
#include <fstream>
#include <iterator>
#include <filesystem>
#include <set>
using namespace gtr; namespace fs=std::filesystem;
static std::vector<uint8_t> slurp(const std::string&p){std::ifstream f(p,std::ios::binary);std::vector<char>v((std::istreambuf_iterator<char>(f)),{});return {v.begin(),v.end()};}
static double loud(const std::vector<float>&L,const std::vector<float>&R){double e=0;int c=0;std::vector<double>b;for(auto*v:{&L,&R}){Biquad s,h;s.highshelf(1500,4,48000);h.hp(60,.6,48000);double a=0;int k=0;for(float x:*v){float y=h.run(s.run(x));a+=y*y;if(++k==19200){b.push_back(a/k);a=0;k=0;}}}double m=0;for(double q:b)m=std::max(m,q);for(double q:b)if(q>m*.05){e+=q;c++;}return 10*log10(e/std::max(1,c)+1e-14);}
int main(int a,char**v){std::string A="app/src/main/assets/";if(getenv("ASSETS"))A=getenv("ASSETS");std::map<std::string,std::vector<uint8_t>>as;std::map<std::string,float>tr;{std::ifstream t(A+"trims.txt");std::string n;float x;while(t>>n>>x)tr[n]=x;}
 std::map<std::string,std::vector<float>>demo;std::ifstream f(v[1]);std::string ln;
 while(std::getline(f,ln)){if(ln.empty()||ln[0]!='#')continue;std::stringstream s(ln.substr(1));std::string id,di;s>>id>>di;std::string rig;while(std::getline(f,ln)&&!ln.empty())rig+=ln+"\n";
  if(!demo.count(di)){auto b=slurp(A+"demo/"+di+".wav");std::vector<float>x;float sr;parseWav(b.data(),b.size(),x,sr);demo[di]=x;}
  auto e=std::make_unique<Engine>();e->g[G_LITE]=0;std::stringstream q(rig);std::getline(q,ln);while(std::getline(q,ln)){std::vector<std::string>p;std::stringstream z(ln);std::string t;while(std::getline(z,t,'|'))p.push_back(t);for(int k:{3,4})if(!p[k].empty()&&!e->hasAsset(p[k])){auto b=slurp(A+(p[1]=="cab"?"cab/":"amp/")+p[k]+(p[1]=="cab"?".wav":".bin"));if(!e->addAsset(p[k],b.data(),b.size(),tr.count(p[k])?tr[p[k]]:0)){fprintf(stderr,"chybi %s\n",p[k].c_str());return 1;}}}
  e->setRig(rig);auto&d=demo[di];int n=d.size();int tail=48000;std::vector<float>L(n+tail),R(n+tail),z(96,0);std::vector<float>in(d);in.resize(n+tail,0);float w[96],u[96];for(int i=0;i<40;i++)e->process(z.data(),w,u,96);auto t0=std::chrono::steady_clock::now();for(int i=0;i<n+tail;i+=96)e->process(&in[i],&L[i],&R[i],std::min(96,n+tail-i));double dt=std::chrono::duration<double>(std::chrono::steady_clock::now()-t0).count();float pk=0;for(float x:L)pk=std::max(pk,fabsf(x));
  double q1=0;for(int i=0;i<2000;i++){e->process(z.data(),w,u,96);if(i>1900)for(float x:w)q1=std::max(q1,(double)fabsf(x));}
  printf("%s %.2f %.3f %.1f %.1e %d\n",id.c_str(),loud(std::vector<float>(L.begin(),L.begin()+n),std::vector<float>(R.begin(),R.begin()+n)),pk,100*dt/((n+tail)/48000.),q1,e->broken.load());
  if(a>2){fs::create_directories(v[2]);FILE*o=fopen((std::string(v[2])+"/"+id+".f32").c_str(),"wb");for(size_t i=0;i<L.size();i++){fwrite(&L[i],4,1,o);fwrite(&R[i],4,1,o);}fclose(o);}}}
