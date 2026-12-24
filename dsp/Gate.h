// Noise gate: listens at the input, acts between preamp and power amp
#pragma once
#include <cmath>
struct Gate{ double env=0,g=1,ca=0,cr=0,ga=0,gr=0; bool open=true; void rate(double fs){ ca=1-std::exp(-1/(.0004*fs)); cr=1-std::exp(-1/(.025*fs)); ga=1-std::exp(-1/(.0008*fs)); gr=1-std::exp(-1/(.045*fs)); }
    inline double tick(double x,double k){ if(k<=0) return g+=(1-g)*ga; const double a=std::fabs(x); env+=(a-env)*(a>env?ca:cr); const double th=std::pow(10,(-78+k*4.6)/20); if(open?env<th*.6:env>th) open=!open; const double t=open?1:0; return g+=(t-g)*(open?ga:gr); } };
