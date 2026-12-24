#pragma once
// Pomiar płynności, automatyczny dobór rozdzielczości, dziennik FPS i zapamiętane ustawienia.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>
struct Settings{std::string path;int raster=0;float scale[2]={.75f,1.f};int fps=0,music=1;float volume=.7f;
  void load(const std::string&p){path=p;std::ifstream f(p);std::string k;float v;while(f>>k>>v){if(k=="raster")raster=v>.5f;else if(k=="scale_rt")scale[0]=std::clamp(v,.5f,1.f);else if(k=="scale_raster")scale[1]=std::clamp(v,.5f,1.f);else if(k=="show_fps")fps=v>.5f;else if(k=="music")music=v>.5f;else if(k=="volume")volume=std::clamp(v,.1f,1.f);}}
  void save()const{std::ofstream f(path);f<<"raster "<<raster<<"\nscale_rt "<<scale[0]<<"\nscale_raster "<<scale[1]<<"\nshow_fps "<<fps<<"\nmusic "<<music<<"\nvolume "<<volume<<"\n";}};
// Skala renderowania tak dobrana, by GPU mieściło się w budżecie klatki.
struct AutoRes{float target=60,budgetK=.80f,sum=0,wall=0;int n=0,skip=0,level=0,calm=0;bool on=true;
  float budget()const{return 1000/target*budgetK;}
  void restart(){sum=wall=0;n=0;skip=8;}
  // zwraca true po zmianie skali; level 1 = tańszy path tracing przy najniższej skali
  bool add(float gpu,float frameMs,float&scale){if(!on)return false;if(skip>0){skip--;return false;}sum+=gpu;wall+=frameMs;
    bool panic=n>=2&&sum/(n+1)>1000/target*1.15f;if(++n<20&&!panic)return false;float g=sum/n,w=wall/n;sum=wall=0;n=0;
    // klatki się gubią mimo zapasu w GPU (inne programy, sterownik): zostaw większy margines
    if(w>1000/target*1.04f&&g<budget())budgetK=std::max(.65f,budgetK-(w>1300/target?.08f:.03f));else if(w<1000/target*1.01f)budgetK=std::min(.80f,budgetK+.002f);
    float b=budget(),s=scale;if(g>b*1.03f)s*=std::max(.80f,std::sqrt(b/g)*.99f);else if(g<b*.84f&&++calm>=6){calm=0;s*=std::min(1.08f,std::sqrt(b*.95f/g));}else return false;
    int lv=level;if(s<.5f){s=.5f;if(g>b*1.03f)level=std::min(2,level+1);}else if(level&&g<b*.70f){level--;s=scale;}
    s=std::min(s,1.f);if(std::fabs(s-scale)<.03f&&lv==level)return false;scale=s;skip=4;return true;}};
struct FrameStats{std::vector<float> ft,gp;size_t k=0;static constexpr size_t N=360;
  void add(float f,float g){if(ft.size()<N){ft.push_back(f);gp.push_back(g);}else{ft[k%N]=f;gp[k%N]=g;}k++;}
  float at(size_t back)const{return ft[(k-1-back)%N%ft.size()];} // back=0: najnowsza
  static float low(std::vector<float> v){if(v.empty())return 0;std::sort(v.begin(),v.end());size_t n=std::max<size_t>(1,v.size()/100);float s=0;for(size_t i=0;i<n;i++)s+=v[v.size()-1-i];return 1000*n/s;}
  static float mean(const std::vector<float>&v){float s=0;for(float x:v)s+=x;return v.empty()?0:s/v.size();}};
struct FpsLog{std::ofstream f;double t0=0;void open(const std::string&dir){namespace fs=std::filesystem;std::error_code e;fs::create_directories(dir,e);std::vector<fs::path> old;for(auto&x:fs::directory_iterator(dir,e)){auto n=x.path().filename().string();if(n.rfind("fps-",0)==0&&x.path().extension()==".csv")old.push_back(x.path());}
    std::sort(old.begin(),old.end());for(size_t i=0;i+9<old.size();i++)fs::remove(old[i],e);char b[64];std::time_t t=std::time(0);std::strftime(b,sizeof b,"/fps-%Y%m%d-%H%M%S.csv",std::localtime(&t));f.open(dir+b);f<<"czas_s,tryb,okno,render,skala,fps,fps_1proc_najgorszych,gpu_ms\n";}
  void row(double t,bool ras,int W,int H,int w,int h,float sc,float fps,float low,float gpu){if(!f)return;char b[200];snprintf(b,sizeof b,"%.0f,%s,%dx%d,%dx%d,%.3f,%.1f,%.1f,%.2f\n",t,ras?"bez_rt":"rt",W,H,w,h,sc,fps,low,gpu);f<<b<<std::flush;}};
