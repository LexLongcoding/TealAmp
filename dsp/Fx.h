#pragma once
#include "Amp.h"
#include "Engine.h"
#include <vector>
// ---- pedals, at the oversampled rate, before the amp
struct Pedals{ OnePole h1,l1,l2,h2,dc; Biquad m1,m2,m3,lp; Engine puff; double fs=0,dr=-1; int type=0;
    void rate(double f){ fs=f; h1.set(720,f); l1.set(3200,f); l2.set(4200,f); h2.set(110,f); dc.set(12,f); m1.peak(95,.9,9,f); m2.peak(960,1.1,13,f); m3.peak(1450,1.4,8,f); lp.lp(6500,f); }
    void setup(int t,double d){ if(t!=type||dr<0){ type=t; if(t==2) puff.configure(2,false,fs,d/10,.5,.6); } dr=d; }
    void knob(double d){ dr=d; if(type==2) puff.setPots(d/10,.5,.6); }
    inline double tick(double x){ switch(type){
        case 1: { const double u=h1.hp(x)*(12+std::pow(dr/10,1.6)*100); const double c=.32*std::asinh(u/.32*.6)*.42; return l1.lp(x*.75+c)*1.7; }     // mid-pushed overdrive
        case 2: return puff.tick(x)*.42;                                                                                                            // Ram's Head circuit from Big Puff
        case 3: { double y=h2.hp(x)*(25+std::pow(dr/10,1.5)*900); y=y/std::sqrt(1+y*y); y=l2.lp(y*2.2); y=y/std::sqrt(1+y*y); return lp.tick(m3.tick(m2.tick(m1.tick(y*.05)))); }  // buzzsaw
        } return x; } };
struct Gate{ double env=0,g=1,ca=0,cr=0,ga=0,gr=0; bool open=true; void rate(double fs){ ca=1-std::exp(-1/(.0004*fs)); cr=1-std::exp(-1/(.025*fs)); ga=1-std::exp(-1/(.0008*fs)); gr=1-std::exp(-1/(.045*fs)); }
    inline double tick(double x,double k){ if(k<=0) return g+=(1-g)*ga; const double a=std::fabs(x); env+=(a-env)*(a>env?ca:cr); const double th=std::pow(10,(-78+k*4.6)/20); if(open?env<th*.6:env>th) open=!open; const double t=open?1:0; return g+=(t-g)*(open?ga:gr); } };
// ---- effects after the cab, at the host rate
struct Delay{ std::vector<float> b; int w=0; void size(int n){ b.assign(n,0); w=0; } inline void put(float x){ b[w]=x; if(++w==(int)b.size()) w=0; } inline float at(double d) const { const int n=b.size(); double p=w-1-d; if(p<0) p+=n; const int i=(int)p; const float f=(float)(p-i); return b[i%n]+(b[(i+1)%n]-b[i%n])*f; } };
struct Fx{ double fs=48000; Delay ch,dl,dr; double lfo=0,tp=0,dt=20000; OnePole fl,fr,hl; 
    enum{NL=8}; std::vector<float> rb[NL]; int rp[NL]={},rn[NL]={}; float rd[NL]={}; Delay pre; OnePole rin,rhp; float apb[4][1200]={}; int ap[4]={};
    float dg[NL]={}; double lastSize=-1;
    double wT=0,wC=0,wD=0,wR=0;
    void rate(double f){ fs=f; ch.size((int)(f*.05)); dl.size((int)(f*1.3)); dr.size((int)(f*1.3)); pre.size((int)(f*.06)); fl=fr=hl=rin=rhp=OnePole(); fl.set(3800,f); fr.set(3800,f); hl.set(140,f); rin.set(6500,f); rhp.set(160,f); static const double ms[NL]={29.7,37.1,41.1,43.7,53.3,61.9,68.3,79.1}; for(int i=0;i<NL;i++){ rn[i]=((int)(ms[i]*f/1000))|1; rb[i].assign(rn[i],0); rp[i]=0; rd[i]=0; } lastSize=-1; std::memset(apb,0,sizeof apb); }
    static double timeMs(double k){ return 60*std::pow(1100/60.,k/10); } static double rateHz(double k){ return .8*std::pow(12.,k/10); }
    inline double tremolo(double x,double amt,double rate){ wT+=(amt-wT)*.002; tp+=rate/fs; if(tp>=1) tp-=1; return x*(1-wT*.9*(.5-.5*std::cos(2*M_PI*tp))); }
    inline void tick(float&l,float&r,double chor,double rep,double del,double dms,double rev,double size){
        const double a=.0008; wC+=(chor-wC)*a; wD+=(del-wD)*a; wR+=(rev-wR)*a;
        lfo+=.55/fs; if(lfo>=1) lfo-=1; const float m=.5f*(l+r); ch.put(m); if(wC>1e-4){ const double s=std::sin(2*M_PI*lfo),c=std::cos(2*M_PI*lfo); const float k=(float)wC*.85f; l=l*(1-.25f*k)+k*.75f*ch.at(fs*(.0095+.0026*s)); r=r*(1-.25f*k)+k*.75f*ch.at(fs*(.0095+.0026*c)); }
        dt+=(dms*fs/1000-dt)*.00012; { const float e1=dl.at(dt),e2=dr.at(dt); const double fb=rep*.092; dl.put((float)(hl.hp(m)*(wD>1e-4)+fl.lp(e2)*fb)); dr.put((float)(fr.lp(e1)*(.35+.65*fb))); if(wD>1e-4){ l+=(float)wD*.75f*e1; r+=(float)wD*.75f*e2; } }
        if(wR>1e-4){ pre.put((float)rhp.hp(rin.lp(.5*(l+r)))); float x=pre.at(fs*(.004+.03*size)); static const int an[4]={241,557,743,1051}; for(int i=0;i<4;i++){ float&z=apb[i][ap[i]]; const float y=z-.62f*x; z=x+.62f*y; x=y; if(++ap[i]>=an[i]) ap[i]=0; }
            if(size!=lastSize){ lastSize=size; const double t60=.35*std::pow(16.,size); for(int i=0;i<NL;i++) dg[i]=(float)std::pow(10,-3*rn[i]/(t60*fs)); } float v[NL],s=0; for(int i=0;i<NL;i++){ v[i]=rb[i][rp[i]]; rd[i]+=(v[i]-rd[i])*(.62f-.22f*(float)size); v[i]=rd[i]*dg[i]; s+=v[i]; } s*=2.f/NL; float ol=0,orr=0; for(int i=0;i<NL;i++){ rb[i][rp[i]]=v[i]-s+x*.35f; if(++rp[i]>=rn[i]) rp[i]=0; if(i&1) orr+=v[i]*(i&2?1:-1); else ol+=v[i]*(i&2?1:-1); } l+=(float)wR*1.3f*ol; r+=(float)wR*1.3f*orr; } } };
