// presets [write]: checks every factory preset; "write" re-measures and stores the level match in dsp/PresetLevels.h
#include "../dsp/Processor.h"
#include "../dsp/Presets.h"
#define main tmain
#include "t.cpp"
#undef main
int main(int c,char**a){ auto p=std::make_unique<TealProcessor>(); const double fs=48000; V l,r; std::string o="// loudness match for the factory presets, written by test/presets.cpp\nstatic const float kFactoryLevel["+std::to_string((int)kNumFactory)+"]={"; bool bad=false;
 for(int i=0;i<kNumFactory;i++){ float v[pCount]; factoryValues(i,v); if(v[pCabA]<0||v[pCabB]<0){ printf("MISSING CAB in %s\n",kFactory[i].name); bad=true; continue; } for(int j=0;j<i;j++) if(!strcmp(kFactory[j].name,kFactory[i].name)){ printf("DUPLICATE %s\n",kFactory[i].name); bad=true; } if(c>1) v[pOutTrim]=0; for(int k=0;k<pInMeter;k++) p->par[k]=v[k]; p->prepare(fs); const bool bass=!strcmp(kFactory[i].cat,"Bass"); V x=pluck(fs,4,.16,bass?41.2:82.4); go(*p,x,l,r); const double L=loud(l,r,fs); double pk=0; for(size_t k=0;k<l.size();k++) pk=std::max<double>(pk,std::max(fabs(l[k]),fabs(r[k])));
  double trim=-18-L; if(20*log10(pk)+trim>-1.5) trim=-1.5-20*log10(pk); double bd[4]={}; OnePole f1,f2,f3; f1.set(200,fs);f2.set(1000,fs);f3.set(4500,fs); for(float s:l){ double A=f1.lp(s),B=f2.lp(s),C=f3.lp(s); bd[0]+=A*A; bd[1]+=(B-A)*(B-A); bd[2]+=(C-B)*(C-B); bd[3]+=(s-C)*(s-C);} double t=bd[0]+bd[1]+bd[2]+bd[3];
  printf("%-20s %-13s loud %6.1f peak %5.1f trim %+5.1f | %% low %2.0f lowmid %2.0f mid %2.0f high %2.0f\n",kFactory[i].name,kFactory[i].cat,L,20*log10(pk),trim,100*bd[0]/t,100*bd[1]/t,100*bd[2]/t,100*bd[3]/t); char b[24]; snprintf(b,24,"%s%.1ff",i?",":"",std::max(-24.,std::min(24.,trim))); o+=b; }
 if(c>1&&!bad){ FILE*f=fopen(a[1],"w"); fputs((o+"};\n").c_str(),f); fclose(f); } return bad; }
