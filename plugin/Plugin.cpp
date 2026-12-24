#include "DistrhoPlugin.hpp"
#include "../dsp/Processor.h"
#include "../dsp/Presets.h"
#include "../ui/Wav.h"
START_NAMESPACE_DISTRHO
class Teal : public Plugin {
    std::unique_ptr<TealProcessor> p{new TealProcessor}; String path[2];
public:
    Teal() : Plugin(pCount,0,2) { float v[pCount]; factoryValues(0,v); for(int i=0;i<pCount;i++) p->par[i]=v[i]; p->prepare(getSampleRate()); }
protected:
    const char*getLabel() const override { return "Teal"; } const char*getDescription() const override { return "Guitar amplifier and cabinet, from clean to death metal."; } const char*getMaker() const override { return "LexLongcoding"; } const char*getLicense() const override { return "ISC"; } uint32_t getVersion() const override { return d_version(1,0,0); }
    void initAudioPort(bool in,uint32_t i,AudioPort&q) override { q.groupId=kPortGroupStereo; Plugin::initAudioPort(in,i,q); }
    void initParameter(uint32_t i,Parameter&q) override { const ParamInfo&k=kParams[i]; if(i==pBypass){ q.initDesignation(kParameterDesignationBypass); return; } q.name=k.name; q.symbol=k.sym; float v[pCount]; factoryValues(0,v); q.ranges.def=v[i]; q.ranges.min=k.min; q.ranges.max=k.max; q.hints=kParameterIsAutomatable; if(i==pInMeter||i==pOutMeter){ q.hints=kParameterIsOutput; q.ranges.def=0; } if(i==pInTrim||i==pOutTrim) q.unit="dB"; if(i==pAlign||i==pPedalOn) q.hints|=kParameterIsBoolean|kParameterIsInteger;
        auto en=[&](int n,auto f){ q.hints|=kParameterIsInteger; auto*e=new ParameterEnumerationValue[n]; for(int j=0;j<n;j++){ e[j].value=j; e[j].label=f(j); } q.enumValues.count=n; q.enumValues.restrictedMode=true; q.enumValues.values=e; };
        if(i==pVoice) en(kNumVoices,[](int j){ return String(kVoiceNames[j]); }); if(i==pPedal) en(kNumPedals,[](int j){ return String(kPedalNames[j]); }); if(i==pCabA||i==pCabB) en(kNumCabs+1,[](int j){ return j<kNumCabs?String(kCabs[j].group)+" "+kCabs[j].name:String("User WAV"); }); }
    void initState(uint32_t i,State&s) override { s.key=i?"userb":"usera"; s.label=i?"Cab B file":"Cab A file"; s.hints=kStateIsFilenamePath; s.defaultValue=""; }
    void setState(const char*k,const char*v) override { const int s=std::strcmp(k,"userb")==0; path[s]=v; UserIR u; std::string e; if(v[0]) readWav(v,u,e); p->setUser(s,std::move(u)); }
    String getState(const char*k) const override { return path[std::strcmp(k,"userb")==0]; }
    float getParameterValue(uint32_t i) const override { if(i==pInMeter) return std::min(4.f,p->inPk.load()); if(i==pOutMeter) return std::min(4.f,p->outPk.load()); return p->par[i]; }
    void setParameterValue(uint32_t i,float v) override { if(i<pInMeter) p->par[i]=std::min(kParams[i].max,std::max(kParams[i].min,v)); }
    void activate() override { p->prepare(getSampleRate()); } void sampleRateChanged(double r) override { p->prepare(r); }
    void run(const float**in,float**out,uint32_t n) override { p->run(in,out,(int)n); }
    DISTRHO_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(Teal)
};
Plugin*createPlugin(){ return new Teal(); }
END_NAMESPACE_DISTRHO
