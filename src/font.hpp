#pragma once
#include "stb/stb_truetype.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <iterator>
#include <memory>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <vector>
struct TypeFont{
  std::vector<unsigned char> d;stbtt_fontinfo f;std::vector<float> adv;
  struct Glyph{int w=0,h=0,x=0,y=0;std::vector<uint8_t> a;};std::unordered_map<uint64_t,Glyph> cache;
  explicit TypeFont(const std::string&p):adv(65536,-1.f){std::ifstream s(p,std::ios::binary);d.assign(std::istreambuf_iterator<char>(s),{});if(d.empty()||!stbtt_InitFont(&f,d.data(),0))throw std::runtime_error("font "+p);}
  TypeFont(const TypeFont&)=delete;
  static int next(const char*&s,const char*e){unsigned c=(unsigned char)*s++;if(c<0x80)return int(c);int n=c>=0xF0?3:c>=0xE0?2:1;c&=n==3?7:n==2?15:31;while(n--&&s<e)c=c<<6|((unsigned char)*s++&63);return int(c);}
  float advance(int c){if(c<0||c>65535)c='?';if(adv[c]<0){int a,l;stbtt_GetCodepointHMetrics(&f,c,&a,&l);adv[c]=float(a);}return adv[c];}
  float width(const char*s,const char*e,float px,float sp=0){float sc=stbtt_ScaleForPixelHeight(&f,px),w=0;while(s<e)w+=advance(next(s,e))*sc+sp;return w;}
  float width(const std::string&t,float px,float sp=0){return width(t.data(),t.data()+t.size(),px,sp);}
  // plot(x,y,pokrycie)
  template<class P>void draw(const char*s,const char*e,float x,float y,float px,float sp,float space,P plot){float sc=stbtt_ScaleForPixelHeight(&f,px);
    while(s<e){int c=next(s,e);int sub=int((x-std::floor(x))*4);uint64_t k=uint64_t(c)|uint64_t(sub)<<24|uint64_t(px*8)<<32;auto it=cache.find(k);
      if(it==cache.end()){Glyph g;int w,h;unsigned char*b=stbtt_GetCodepointBitmapSubpixel(&f,sc,sc,sub*.25f,0,c,&w,&h,&g.x,&g.y);if(b){g.w=w;g.h=h;g.a.assign(b,b+w*h);stbtt_FreeBitmap(b,0);}it=cache.emplace(k,std::move(g)).first;}
      const Glyph&g=it->second;for(int j=0;j<g.h;j++)for(int i=0;i<g.w;i++)if(g.a[j*g.w+i])plot(int(std::floor(x))+g.x+i,int(y)+g.y+j,g.a[j*g.w+i]);x+=advance(c)*sc+sp+(c==' '?space:0);}}
  void draw(std::vector<uint8_t>&im,int W,int H,const std::string&t,float x,float y,float px,float sp=0){draw(t.data(),t.data()+t.size(),x,y,px,sp,0,[&](int X,int Y,uint8_t a){if(X>=0&&Y>=0&&X<W&&Y<H)im[size_t(Y)*W+X]=std::max(im[size_t(Y)*W+X],a);});}
};
