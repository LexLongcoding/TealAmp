// Two cabinets baked into one stereo impulse response (filters, distance, pan, alignment, blend), then convolved
// directly in the time domain so there is no added latency.
#pragma once
#include "Cabs.h"
#include "Amp.h"
#include <vector>
#include <atomic>
static_assert(kUserCab==139,"update the cab range in Params.h");
struct CabParams{ int a=0,b=1; double blend=0; double lo[2]={0,0},hi[2]={10,10},dist[2]={0,0},pan[2]={5,5}; bool align=true; int userGen=0;
    bool operator==(const CabParams&o) const { return a==o.a&&b==o.b&&blend==o.blend&&lo[0]==o.lo[0]&&lo[1]==o.lo[1]&&hi[0]==o.hi[0]&&hi[1]==o.hi[1]&&dist[0]==o.dist[0]&&dist[1]==o.dist[1]&&pan[0]==o.pan[0]&&pan[1]==o.pan[1]&&align==o.align&&userGen==o.userGen; } };
static inline double lowCutHz(double k){ return k<=0?0:20*std::pow(25.,k/10); }          // 20..500 Hz
static inline double highCutHz(double k){ return k>=10?0:2000*std::pow(10.,k/10); }       // 2..20 kHz
enum{ kMaxTaps=4096 };
struct UserIR{ std::vector<float> x; double rate=48000; bool ok=false; };                 // mono, any rate

struct CabBuilder{ double fs=48000; int taps=2048; float raw[2][kMaxTaps]; int have[2]={-9,-9}; int gen=-1; int lag=0; double sign=1; int lagA=-9,lagB=-9,lagGen=-1;
    float L[kMaxTaps],R[kMaxTaps]; bool stereo=false;
    void rate(double f){ fs=std::min(400000.,std::max(8000.,f)); taps=std::min<int>(kMaxTaps,((int)(kCabLen*f/48000)+15)&~15); have[0]=have[1]=-9; lagA=-9; }
    static double sinc(double x){ return std::fabs(x)<1e-9?1:std::sin(M_PI*x)/(M_PI*x); }
    void fetch(int s,int idx,const UserIR&u){
        const bool us=idx>=kUserCab; if(us&&!u.ok){ std::memset(raw[s],0,sizeof raw[s]); raw[s][0]=1; have[s]=idx; return; }   // no file yet: straight through
        const double sr=us?u.rate:48000; const int n=us?(int)u.x.size():(int)kCabLen; const float sc=us?1:kCabs[idx].scale; auto at=[&](int i)->double{ return i<0||i>=n?0:us?u.x[i]:kCabData[idx][i]*sc; };
        const double r=sr/fs, bw=std::min(1.,1/r); if(std::fabs(r-1)<1e-9){ for(int i=0;i<taps;i++) raw[s][i]=(float)at(i); }
        else { // windowed sinc from a small phase table: this can run on the audio thread, so it has to be quick
            enum{PH=128,MW=120}; const int hw=std::min((int)MW,(int)(12/bw)),W=2*hw; static thread_local float tb[(PH+1)*2*MW]; for(int q=0;q<=PH;q++) for(int j=0;j<W;j++){ const double d=(double)q/PH+hw-1-j; tb[q*W+j]=(float)(sinc(d*bw)*bw*(.5+.5*std::cos(M_PI*d/hw))*r); }
            for(int i=0;i<taps;i++){ const double p=i*r; const int c=(int)p; const double q=(p-c)*PH; const int qi=(int)q; const float f=(float)(q-qi),*t0=tb+qi*W,*t1=t0+W; double v=0; if(c-hw+1<n) for(int j=0;j<W;j++) v+=at(c-hw+1+j)*(t0[j]+f*(t1[j]-t0[j])); raw[s][i]=(float)v; } }
        for(int i=0;i<128;i++) raw[s][taps-1-i]*=i/128.f; have[s]=idx; }
    void shape(const float*in,double*o,double lo,double hi,double dist){ Biquad h,h2,l,ps,air; const double a=dist/10; if(lo>0){ h.hp(lo,fs,.5412); h2.hp(lo,fs,1.3066); } if(hi>0) l.lp(std::min(hi,fs*.45),fs); ps.loshelf(180,-5*a,fs); air.hishelf(5000,-4*a,fs);
        for(int i=0;i<taps;i++){ double v=in[i]; if(lo>0) v=h2.tick(h.tick(v)); if(hi>0) v=l.tick(v); o[i]=a>0?air.tick(ps.tick(v)):v; }
        if(a>0){ const int d=(int)(fs*(.0004+.0021*a)), d2=(int)(fs*(.0031+.0052*a)); for(int i=taps-1;i>=0;i--){ if(i>=d2) o[i]+=.22*a*o[i-d2]; if(i>=d) o[i]+=.38*a*o[i-d]; o[i]*=1-.22*a; } } }
    void build(const CabParams&p,const UserIR*u){
        if(have[0]!=p.a||(p.a>=kUserCab&&gen!=p.userGen)) fetch(0,p.a,u[0]); if(have[1]!=p.b||(p.b>=kUserCab&&gen!=p.userGen)) fetch(1,p.b,u[1]); gen=p.userGen;
        if(lagA!=p.a||lagB!=p.b||lagGen!=gen){ lagA=p.a;lagB=p.b;lagGen=gen; const int M=(int)(fs*.002),n=std::min(taps-M,512); double best=0; lag=0; sign=1;
            for(int d=-M;d<=M;d++){ double c=0; for(int i=std::max(0,-d);i<n;i++) c+=raw[0][i+(d>0?0:0)]*(i+d>=0?raw[1][i+d]:0); if(std::fabs(c)>std::fabs(best)*1.02){ best=c; lag=d; sign=c<0?-1:1; } } }
        static thread_local double a[kMaxTaps],b[kMaxTaps]; const double w=p.blend/10; const bool ua=w<.999,ub=w>.001;
        if(ua) shape(raw[0],a,lowCutHz(p.lo[0]),highCutHz(p.hi[0]),p.dist[0]); else std::memset(a,0,sizeof a);
        if(ub) shape(raw[1],b,lowCutHz(p.lo[1]),highCutHz(p.hi[1]),p.dist[1]); else std::memset(b,0,sizeof b);
        const int d=p.align&&ua&&ub?lag:0; const double s=p.align&&ua&&ub?sign:1; const double ga=std::cos(w*M_PI/2),gb=std::sin(w*M_PI/2)*s;
        auto pl=[](double k){ return std::cos(k/10*M_PI/2)*1.41421356; }; auto pr=[](double k){ return std::sin(k/10*M_PI/2)*1.41421356; };
        const double al=ga*pl(p.pan[0]),ar=ga*pr(p.pan[0]),bl=gb*pl(p.pan[1]),br=gb*pr(p.pan[1]); stereo=(ua&&std::fabs(al-ar)>1e-6)||(ub&&std::fabs(bl-br)>1e-6);
        const int da=d<0?-d:0,db=d>0?d:0; for(int i=0;i<taps;i++){ const double x=i>=0&&i+0-da>=0?a[i-da]:0,y=i+db<taps?b[i+db]:0; const double y2=d<0?(b[i]):y; L[i]=(float)(x*al+y2*bl); R[i]=(float)(x*ar+y2*br); } }
};
struct Convolver{ float hist[kMaxTaps*2]={}; int pos=0,taps=2048; float h[2][2][kMaxTaps]={}; bool st[2]={false,false}; int act=0; double xf=1,step=.001;
    void rate(double fs,int t){ taps=t; std::memset(hist,0,sizeof hist); pos=0; xf=1; step=1/(fs*.018); }
    void load(const CabBuilder&b,bool now){ const int n=now?act:1-act; for(int i=0;i<taps;i++){ h[n][0][i]=b.L[taps-1-i]; h[n][1][i]=b.R[taps-1-i]; } st[n]=b.stereo; if(!now){ act=n; xf=0; } }
    static inline float dot(const float*__restrict a,const float*__restrict b,int n){ float s[8]={}; for(int i=0;i<n;i+=8) for(int k=0;k<8;k++) s[k]+=a[i+k]*b[i+k]; return s[0]+s[1]+s[2]+s[3]+s[4]+s[5]+s[6]+s[7]; }
    inline void tick(float x,float&l,float&r){ hist[pos]=hist[pos+taps]=x; const float*w=hist+pos+1; if(++pos==taps) pos=0;
        l=dot(w,h[act][0],taps); r=st[act]?dot(w,h[act][1],taps):l; if(xf<1){ const float ol=dot(w,h[1-act][0],taps),orr=st[1-act]?dot(w,h[1-act][1],taps):ol; xf=std::min(1.,xf+step); const float k=(float)(.5-.5*std::cos(M_PI*xf)); l=ol+(l-ol)*k; r=orr+(r-orr)*k; } } };
