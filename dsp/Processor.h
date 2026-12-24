#pragma once
#include "Params.h"
#include "Oversample.h"
#include "Amp.h"
#include "Cab.h"
#include "Fx.h"
#include <atomic>
#include <mutex>
struct TealProcessor{
    std::atomic<float> par[pCount]; std::atomic<float> inPk{0},outPk{0}; double fs=48000; int os=4;
    Amp amp[2]; int act=0; double xf=1; Pedals ped; double pedMix=1; int pedType=0; Gate gate; Fx fx; CabBuilder cb; Convolver cv; CabParams cp;
    HalfBand<8> u1{.04},d1{.04},g1{.04}; HalfBand<3> u2{.25},d2{.25};
    double ig=1,og=1,wet=1,gKnob=0; int cabWait=0; UserIR user[2]; std::mutex um; std::atomic<int> userGen{0};
    TealProcessor(){ for(int i=0;i<pCount;i++) par[i]=kParams[i].def; }
    double P(int i) const { return par[i].load(std::memory_order_relaxed); }
    AmpKnobs target() const { return {P(pGain),P(pBass),P(pMid),P(pTreble),P(pPresence),P(pDepth),P(pMaster)}; } AmpKnobs cur{};
    CabParams cabs() const { CabParams c; c.a=std::min((int)std::lround(P(pCabA)),(int)kUserCab); c.b=std::min((int)std::lround(P(pCabB)),(int)kUserCab); c.blend=P(pBlend); c.lo[0]=P(pLowCutA);c.lo[1]=P(pLowCutB);c.hi[0]=P(pHighCutA);c.hi[1]=P(pHighCutB);c.dist[0]=P(pDistA);c.dist[1]=P(pDistB);c.pan[0]=P(pPanA);c.pan[1]=P(pPanB);c.align=P(pAlign)>.5; c.userGen=userGen; return c; }
    static double dB(double x){ return std::pow(10,x/20); }
    void setUser(int s,UserIR&&u){ std::lock_guard<std::mutex> l(um); user[s]=std::move(u); userGen++; }
    int pedalNow() const { return P(pPedalOn)>.5f?1+(int)std::lround(P(pPedal)):0; }
    void prepare(double rate){ fs=rate; os=rate<80000?4:(rate<160000?2:1); const double f=fs*os; u1=HalfBand<8>(.04); d1=u1; u2=HalfBand<3>(.25); d2=u2;
        for(int i=0;i<6;i++) (void)tubeTable(i); cur=target(); act=0; xf=1; amp[0].setVoice((int)std::lround(P(pVoice)),f); amp[0].knobs(cur); ped.rate(f); ped.dr=-1; ped.setup(pedalNow(),P(pDrive)); pedType=ped.type; pedMix=1; gate.rate(f); fx.rate(fs);
        ig=dB(P(pInTrim)); og=dB(P(pOutTrim)); wet=P(pBypass)>.5?0:1; std::lock_guard<std::mutex> l(um); cb.rate(fs); cp=cabs(); cb.build(cp,user); cv.rate(fs,cb.taps); cv.load(cb,true); }
    inline double core(double x){ const double k=gate.tick(x,gKnob);
        if(pedType!=ped.type||pedMix<1){ if(pedType!=ped.type){ pedMix-=1./(fs*os*.004); if(pedMix<=0){ pedMix=0; ped.dr=-1; ped.setup(pedType,P(pDrive)); } } else pedMix=std::min(1.,pedMix+1./(fs*os*.004)); }
        const double p=ped.tick(x)*pedMix; double y=amp[act].power(amp[act].pre(p)*k)*kVoices[amp[act].voice].level;
        if(xf<1){ const double z=amp[1-act].power(amp[1-act].pre(p)*k)*kVoices[amp[1-act].voice].level; xf+=1/(fs*os*.03); y=z+(y-z)*std::min(1.,xf); } return y; }
    void run(const float*const*in,float**out,int n){ NoDenormals nd; if(n<=0) return;
        const int v=(int)std::lround(P(pVoice)); if(xf>=1&&v!=amp[act].voice){ act=1-act; amp[act].setVoice(v,fs*os); amp[act].knobs(cur); xf=0; } pedType=pedalNow(); gKnob=P(pGate);
        cabWait-=n; if(cv.xf>=1&&cabWait<=0){ const CabParams c=cabs(); if(!(c==cp)){ std::unique_lock<std::mutex> l(um,std::try_to_lock); if(l.owns_lock()){ cp=c; cb.build(cp,user); cv.load(cb,false); cabWait=(int)(fs*.012); } } }
        const double ti=dB(P(pInTrim)),to=dB(P(pOutTrim)),tw=P(pBypass)>.5?0:1,s=1-std::exp(-1/(fs*.005)); const AmpKnobs t=target(); const double tre=P(pTrem)/10,rate=Fx::rateHz(P(pRate)),cho=P(pChorus)/10,rep=P(pRepeats),del=P(pDelay)/10,ms=Fx::timeMs(P(pTime)),rev=P(pReverb)/10,siz=P(pSize)/10; float a=0,b=0; bool bad=false;
        for(int i=0;i<n;i++){
            if((i&31)==0){ double*c=(double*)&cur; const double*g=(const double*)&t; for(int k=0;k<7;k++){ c[k]+=(g[k]-c[k])*.08; if(std::fabs(g[k]-c[k])<2e-3) c[k]=g[k]; } amp[act].knobs(cur); if(xf<1) amp[1-act].knobs(cur); if(ped.dr!=P(pDrive)&&pedMix>0) ped.knob(ped.dr+(P(pDrive)-ped.dr)*(std::fabs(P(pDrive)-ped.dr)<.01?1:.1)); }
            float il=in[0][i],ir=in[1][i]; if(!(std::fabs(il)<100)) il=0; if(!(std::fabs(ir)<100)) ir=0; ig+=(ti-ig)*s; og+=(to-og)*s; wet+=(tw-wet)*s; if(std::fabs(tw-wet)<1e-5) wet=tw;
            const double x=.5*(il+ir)*ig; a=std::max(a,(float)std::fabs(x)); double y;
            if(os==1) y=core(x); else if(os==2){ double q,r; u1.up(x,q,r); q=core(q); r=core(r); y=d1.down(q,r); } else { double q,r,q1,q2,r1,r2; u1.up(x,q,r); u2.up(q,q1,q2); u2.up(r,r1,r2); q1=core(q1);q2=core(q2);r1=core(r1);r2=core(r2); q=d2.down(q1,q2); r=d2.down(r1,r2); y=d1.down(q,r); }
            if(!(std::fabs(y)<1e4)){ bad=true; y=0; }
            y=fx.tremolo(y,tre,rate); float l,r; cv.tick((float)y,l,r); fx.tick(l,r,cho,rep,del,ms,rev,siz); const float w=(float)wet; l=il+((float)(l*og)-il)*w; r=ir+((float)(r*og)-ir)*w; if(!(std::fabs(l)<1e4&&std::fabs(r)<1e4)){ bad=true; l=r=0; } out[0][i]=l; out[1][i]=r; b=std::max(b,std::max(std::fabs(l),std::fabs(r))); }
        if(bad) prepare(fs);
        auto up=[&](std::atomic<float>&m,float q){ m=std::max(q,m.load()*std::exp(-n/(float)(fs*.18))); }; up(inPk,a); up(outPk,b); }
};
