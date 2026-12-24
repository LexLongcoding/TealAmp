#pragma once
#include "../dsp/Cab.h"
#include <string>
#include <fstream>
#include <filesystem>
#include <iterator>
// Reads a WAV impulse response (16/24/32-bit or float, any channel count: first channel), trims leading silence and levels it.
static inline bool readWav(const std::string&path,UserIR&o,std::string&err){ o=UserIR(); 
   #ifdef _WIN32
    std::ifstream f(std::filesystem::u8path(path),std::ios::binary);
   #else
    std::ifstream f(path,std::ios::binary);
   #endif
    if(!f){ err="Cannot open that file"; return false; } std::vector<unsigned char> d; d.reserve(1<<20); char buf[65536]; while(d.size()<(48u<<20)&&(f.read(buf,sizeof buf)||f.gcount())) d.insert(d.end(),buf,buf+f.gcount());
    auto u16=[&](size_t p){ return (unsigned)d[p]|d[p+1]<<8; }; auto u32=[&](size_t p){ return (uint32_t)u16(p)|(uint32_t)u16(p+2)<<16; };
    if(d.size()<44||std::memcmp(&d[0],"RIFF",4)||std::memcmp(&d[8],"WAVE",4)){ err="That is not a WAV file"; return false; } int fmt=0,ch=0,bits=0; uint32_t sr=0; size_t dp=0,dn=0;
    for(size_t p=12;p+8<=d.size();){ const size_t n=u32(p+4); if(!std::memcmp(&d[p],"fmt ",4)&&n>=16&&p+8+n<=d.size()){ fmt=u16(p+8);ch=u16(p+10);sr=u32(p+12);bits=u16(p+22); if(fmt==0xfffe&&n>=26) fmt=u16(p+32); } else if(!std::memcmp(&d[p],"data",4)){ dp=p+8; dn=std::min(n,d.size()-dp); break; } p+=8+n+(n&1); }
    const int by=bits/8; if(!dp||ch<1||ch>8||sr<8000||sr>384000||!((fmt==1&&(bits==16||bits==24||bits==32))||(fmt==3&&bits==32))){ err="Unsupported WAV format"; return false; }
    const size_t N=std::min<size_t>(dn/(by*ch),sr); std::vector<float> x(N); float pk=0; for(size_t i=0;i<N;i++){ const size_t p=dp+i*by*ch; float s; if(fmt==3){ std::memcpy(&s,&d[p],4); if(!(std::fabs(s)<1e6f)) s=0; } else if(bits==16) s=(int16_t)u16(p)/32768.f; else if(bits==24) s=(int32_t)((uint32_t)u16(p)<<8|(uint32_t)d[p+2]<<24)/2147483648.f; else s=(int32_t)u32(p)/2147483648.f; x[i]=s; pk=std::max(pk,std::fabs(s)); }
    if(pk<1e-6f){ err="That file is silent"; return false; } size_t st=0; while(st<N&&std::fabs(x[st])<pk*.01f) st++; st=st>8?st-8:0; x.erase(x.begin(),x.begin()+st);
    // same loudness weighting as the built-in cabs, on a coarse frequency grid
    double e=0,w=0; const int n=std::min<int>(x.size(),sr/20); for(double fr=80;fr<6000;fr*=1.04){ const double k=2*std::cos(2*M_PI*fr/sr); double a=0,b=0; for(int i=0;i<n;i++){ const double q=x[i]+k*a-b; b=a; a=q; } e+=(a*a+b*b-k*a*b); w+=1; } const float g=(float)(1/std::sqrt(e/w+1e-20)); for(float&s:x) s*=g; o.x=std::move(x); o.rate=sr; o.ok=true; return true; }
