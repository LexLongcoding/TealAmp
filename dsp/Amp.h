// Teal amp: 12AX7 stages from the Koren tube model, passive tone stacks solved from their parts,
// push-pull power stage with sag, and a loudspeaker-impedance curve driven by Presence and Depth.
#pragma once
#include <cmath>
#include <algorithm>
#include <cstring>
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif
struct OnePole{ double g=0,s=0; void set(double fc,double fs){ const double w=std::tan(M_PI*std::min(fc,fs*.45)/fs); g=w/(1+w); } inline double lp(double x){ const double v=(x-s)*g,y=v+s; s=y+v; return y; } inline double hp(double x){ return x-lp(x); } };
struct Biquad{ double b0=1,b1=0,b2=0,a1=0,a2=0,z1=0,z2=0;
    inline double tick(double x){ const double y=b0*x+z1; z1=b1*x-a1*y+z2; z2=b2*x-a2*y; return y; }
    void nrm(double B0,double B1,double B2,double A0,double A1,double A2){ b0=B0/A0;b1=B1/A0;b2=B2/A0;a1=A1/A0;a2=A2/A0; }
    void peak(double f,double q,double db,double fs){ const double A=std::pow(10,db/40),w=2*M_PI*f/fs,al=std::sin(w)/(2*q),c=std::cos(w); nrm(1+al*A,-2*c,1-al*A,1+al/A,-2*c,1-al/A); }
    void hishelf(double f,double db,double fs){ const double A=std::pow(10,db/40),w=2*M_PI*f/fs,al=std::sin(w)/2*std::sqrt(2.),c=std::cos(w),r=2*std::sqrt(A)*al; nrm(A*((A+1)+(A-1)*c+r),-2*A*((A-1)+(A+1)*c),A*((A+1)+(A-1)*c-r),(A+1)-(A-1)*c+r,2*((A-1)-(A+1)*c),(A+1)-(A-1)*c-r); }
    void loshelf(double f,double db,double fs){ const double A=std::pow(10,db/40),w=2*M_PI*f/fs,al=std::sin(w)/2*std::sqrt(2.),c=std::cos(w),r=2*std::sqrt(A)*al; nrm(A*((A+1)-(A-1)*c+r),2*A*((A-1)-(A+1)*c),A*((A+1)-(A-1)*c-r),(A+1)+(A-1)*c+r,-2*((A-1)+(A+1)*c),(A+1)+(A-1)*c-r); }
    void hp(double f,double fs,double q=.7071){ const double w=2*M_PI*f/fs,al=std::sin(w)/(2*q),c=std::cos(w); nrm((1+c)/2,-(1+c),(1+c)/2,1+al,-2*c,1-al); }
    void lp(double f,double fs,double q=.7071){ const double w=2*M_PI*f/fs,al=std::sin(w)/(2*q),c=std::cos(w); nrm((1-c)/2,1-c,(1-c)/2,1+al,-2*c,1-al); } };

// Plate voltage against grid voltage for a 12AX7 with a plate load, solved once with Koren's equations.
struct TubeTable{ enum{N=4096}; float t[N+1]; static constexpr double LO=-14,HI=6;
    static double plate(double vg,double vk,double Vb,double Rp){ double lo=0,hi=Vb; for(int i=0;i<50;i++){ const double vp=.5*(lo+hi),vpk=std::max(1.,vp-vk),vgk=vg-vk; const double e=vpk/600*std::log1p(std::exp(std::min(200.,600*(1/100.+vgk/std::sqrt(300+vpk*vpk))))); const double ip=2*std::pow(std::max(0.,e),1.4)/1060; if((Vb-vp)/Rp>ip) lo=vp; else hi=vp; } return .5*(lo+hi); }
    TubeTable(double Vb,double Rp,double Rk){ double lo=0,hi=8; for(int i=0;i<50;i++){ const double vk=.5*(lo+hi),vp=plate(0,vk,Vb,Rp); if((Vb-vp)/Rp*Rk>vk) lo=vk; else hi=vk; } const double vk=.5*(lo+hi),v0=plate(0,vk,Vb,Rp);
        for(int i=0;i<=N;i++){ const double x=LO+(HI-LO)*i/N, over=x-vk, vg= over>-1? vk-1+ (1-std::exp(-(over+1)))*1.02+.02*(over+1) : x;   // grid current clamps positive swings
            t[i]=(float)((plate(vg,vk,Vb,Rp)-v0)*.8); } }
    inline double operator()(double x) const { const double p=std::min(std::max((x-LO)*(N/(HI-LO)),0.),N-1e-3); const int i=(int)p; return t[i]+(t[i+1]-t[i])*(p-i); } };
inline const TubeTable&tubeTable(int k){ static const TubeTable a(300,100e3,1500),b(300,100e3,10000),c(300,100e3,820),d(250,100e3,2700); return k==1?b:k==2?c:k==3?d:a; }

struct TubeStage{ OnePole in,out; double bias=0,att=1,ca=0,cr=0; const TubeTable*t=nullptr;
    void set(int table,double atten,double hpf,double lpf,double fs){ t=&tubeTable(table); att=atten; in.set(hpf,fs); out.set(lpf,fs); ca=1-std::exp(-1/(.004*fs)); cr=1-std::exp(-1/(.035*fs)); }
    inline double tick(double x){ x=in.hp(x)*att-bias; const double over=std::min(3.,std::max(0.,x-1.2)); bias+=(over*.35-bias)*(over*.35>bias?ca:cr); return out.lp((*t)(x)); } };

// Fender / Marshall / Vox style bass-middle-treble network as a third-order filter
struct ToneStack{ double B[4]={1,0,0,0},A[4]={1,0,0,0},z[3]={0,0,0};
    struct Parts{ double R1,R2,R3,R4,C1,C2,C3; };
    static void analog(const Parts&p,double l,double m,double t,double*b,double*a){ const double R1=p.R1,R2=p.R2,R3=p.R3,R4=p.R4,C1=p.C1,C2=p.C2,C3=p.C3,C123=C1*C2*C3;
        b[0]=0; b[1]=t*C1*R1+m*C3*R3+l*(C1*R2+C2*R2)+(C1*R3+C2*R3);
        b[2]=t*(C1*C2*R1*R4+C1*C3*R1*R4)-m*m*(C1*C3*R3*R3+C2*C3*R3*R3)+m*(C1*C3*R1*R3+C1*C3*R3*R3+C2*C3*R3*R3)+l*(C1*C2*R1*R2+C1*C2*R2*R4+C1*C3*R2*R4)+l*m*(C1*C3*R2*R3+C2*C3*R2*R3)+(C1*C2*R1*R3+C1*C2*R3*R4+C1*C3*R3*R4);
        b[3]=C123*(l*m*(R1*R2*R3+R2*R3*R4)-m*m*(R1*R3*R3+R3*R3*R4)+m*(R1*R3*R3+R3*R3*R4)+t*R1*R3*R4-t*m*R1*R3*R4+t*l*R1*R2*R4);
        a[0]=1; a[1]=(C1*R1+C1*R3+C2*R3+C2*R4+C3*R4)+m*C3*R3+l*(C1*R2+C2*R2);
        a[2]=m*(C1*C3*R1*R3-C2*C3*R3*R4+C1*C3*R3*R3+C2*C3*R3*R3)+l*m*(C1*C3*R2*R3+C2*C3*R2*R3)-m*m*(C1*C3*R3*R3+C2*C3*R3*R3)+l*(C1*C2*R2*R4+C1*C2*R1*R2+C1*C3*R2*R4+C2*C3*R2*R4)+(C1*C2*R1*R4+C1*C3*R1*R4+C1*C2*R3*R4+C1*C2*R1*R3+C1*C3*R3*R4+C2*C3*R3*R4);
        a[3]=C123*(l*m*(R1*R2*R3+R2*R3*R4)-m*m*(R1*R3*R3+R3*R3*R4)+m*(R3*R3*R4+R1*R3*R3-R1*R3*R4)+l*R1*R2*R4+R1*R3*R4); }
    void set(const Parts&p,double l,double m,double t,double fs){ double b[4],a[4]; analog(p,l,m,t,b,a); const double c=2*fs,c2=c*c,c3=c2*c; auto bil=[&](double*k,double*o){ o[0]=k[0]+k[1]*c+k[2]*c2+k[3]*c3; o[1]=3*k[0]+k[1]*c-k[2]*c2-3*k[3]*c3; o[2]=3*k[0]-k[1]*c-k[2]*c2+3*k[3]*c3; o[3]=k[0]-k[1]*c+k[2]*c2-k[3]*c3; }; bil(b,B); bil(a,A); const double n=1/A[0]; for(int i=0;i<4;i++){ B[i]*=n; A[i]*=n; } }
    inline double tick(double x){ const double y=B[0]*x+z[0]; z[0]=B[1]*x-A[1]*y+z[1]; z[1]=B[2]*x-A[2]*y+z[2]; z[2]=B[3]*x-A[3]*y; return y; } };

struct StageDef{ int table; double att,hp,lp; };
struct VoiceDef{ int n,gainAt,stackAt; StageDef s[5]; double gLo,gHi,bright; ToneStack::Parts ts; double midFix; double pDrive,pSag,pAsym,pKnee,res,resF,presLo,presHi,depHi; double level; double emph,emphF; };
// gainAt / stackAt: number of tube stages before that control
static const ToneStack::Parts kFender={250e3,250e3,10e3,100e3,250e-12,100e-9,47e-9},kMarshall={220e3,1e6,25e3,33e3,470e-12,22e-9,22e-9},kModern={250e3,250e3,25e3,47e3,500e-12,20e-9,20e-9},kVox={1e6,1e6,10e3,100e3,50e-12,22e-9,22e-9},kDoomTS={250e3,1e6,25e3,56e3,250e-12,47e-9,47e-9};
static const VoiceDef kVoices[6]={
 /*CLEAN */{2,1,1,{{0,.75,12,11000},{0,1.0,14,12000}},.02,2.2,.35,kFender,0, .020,.10,.03,2.6,2.0,95,-3,5,6, .72, 0,700},
 /*CHIME */{3,1,2,{{0,.8,25,14000},{0,.18,170,14000},{0,.9,60,13000}},.03,1.0,.5,kVox,0, .020,.26,.10,1.7,2.0,110,-1,8,5, .25, 5,900},
 /*CRUNCH*/{3,1,3,{{0,.8,30,12000},{1,.45,190,11000},{0,.24,110,10000}},.03,1.0,.6,kMarshall,0, .055,.16,.06,2.2,1.5,105,-1,8,7, .184, 6,650},
 /*LEAD  */{4,1,4,{{0,.8,45,10000},{0,.44,200,9500},{1,.21,170,8500},{0,.16,60,7500}},.03,1.0,.3,kMarshall,.1, .040,.10,.03,2.6,1.8,100,-1.5,8.5,8, .172, 7,600},
 /*DOOM  */{3,1,2,{{2,.9,8,8000},{0,.45,18,7000},{3,.80,15,6500}},.05,1.0,.12,kDoomTS,.15, .045,.34,.12,1.9,5.0,80,-3,6,9, .190, 1.5,800},
 /*DEATH */{5,1,5,{{0,.8,95,9500},{0,.42,170,9000},{1,.25,150,8000},{0,.16,120,7500},{0,.12,60,7000}},.05,1.0,.25,kModern,0, .038,.06,.02,3.2,4.5,92,-3,8,10, .174, 8,650}};

struct PowerAmp{ double e=0,ca=0,cr=0; Biquad res,pres; OnePole ot,ot2;
    void rate(double fs){ ca=1-std::exp(-1/(.006*fs)); cr=1-std::exp(-1/(.11*fs)); ot.set(28,fs); ot2.set(14000,fs); }
    inline double tick(double x,const VoiceDef&v,double drive){ x=x*drive+v.pAsym*.5; const double head=1-v.pSag*std::min(1.,e); const double u=std::fabs(x)/head; double y=x/std::pow(1+std::pow(u,v.pKnee),1/v.pKnee); const double a=std::fabs(y); e+=(a-e)*(a>e?ca:cr); y=ot2.lp(ot.hp(y)); return pres.tick(res.tick(y)); } };

struct AmpKnobs{ double gain,bass,mid,treble,pres,depth,master; };
struct Amp{ int voice=-1; double fs=192000; TubeStage st[5]; ToneStack ts; PowerAmp pa; OnePole br; Biquad em; double g=0,gB=0,mast=0,mk=1; AmpKnobs k{-1,0,0,0,0,0,0};
    static double taper(double x){ return (std::pow(30.,x)-1)/29; }
    void setVoice(int v,double rate){ voice=v; fs=rate; const VoiceDef&d=kVoices[v]; for(int i=0;i<5;i++){ st[i]=TubeStage(); if(i<d.n) st[i].set(d.s[i].table,d.s[i].att,d.s[i].hp,d.s[i].lp,fs); } ts=ToneStack(); pa=PowerAmp(); pa.rate(fs); br=OnePole(); br.set(1600,fs); em=Biquad(); em.hishelf(d.emphF,d.emph,fs); k.gain=-1; }
    void knobs(const AmpKnobs&n){ if(!std::memcmp(&n,&k,sizeof n)) return; k=n; const VoiceDef&d=kVoices[voice];
        const double x=n.gain/10; g=d.gLo+(d.gHi-d.gLo)*taper(x); gB=d.bright*(1-x)*std::sqrt(g)*.35;
        ts.set(d.ts,std::exp((n.bass/10-1)*3.4),std::min(1.,d.midFix+n.mid/10*(1-d.midFix)),std::min(.98,std::max(.02,n.treble/10)),fs);
        pa.res.peak(d.resF,.9,d.res+(n.depth/10-.5)*2*d.depHi*.6,fs); pa.pres.hishelf(2600,d.presLo+(d.presHi-d.presLo)*n.pres/10,fs);
        const double m=n.master/10; mast=.12+m*m*2.6; mk=1/std::pow(.25+mast,.62)*(.25+m*1.5); }
    // two halves so the gate can sit between preamp and power amp
    inline double pre(double x){ const VoiceDef&d=kVoices[voice]; for(int i=0;i<d.n;i++){ if(i==d.gainAt) x=x*g+br.hp(x)*gB; if(i==d.stackAt) x=ts.tick(x); x=st[i].tick(x); if(i==0) x=em.tick(x)*.8; } if(d.stackAt==d.n) x=ts.tick(x); return x; }
    inline double power(double x){ const VoiceDef&d=kVoices[voice]; return pa.tick(x,d,d.pDrive*mast)*mk; } };
