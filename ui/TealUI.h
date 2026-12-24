// Teal front panel. Artwork comes from assets/panel.png (ui/gen_ui.py); everything that moves is drawn here.
#pragma once
#include "NanoVG.hpp"
#include "OpenGL-include.hpp"
#include "Layout.h"
#include "Assets.h"
#include "Wav.h"
#include "../dsp/Cab.h"
#include "../dsp/Presets.h"
#include <string>
#include <vector>
#include <fstream>
#include <filesystem>
#include <memory>
USE_NAMESPACE_DGL
struct TealHost{ virtual ~TealHost(){} virtual void uiBegin(int){} virtual void uiSet(int,float)=0; virtual void uiEnd(int){}
    virtual void uiPickFile(int slot)=0; virtual void uiUserCab(int slot,const std::string&path)=0;
    virtual bool standalone() const { return false; } virtual int rows(){ return 0; } virtual std::string label(int){ return ""; } virtual std::string value(int){ return ""; } virtual void step(int,int){} virtual std::string status(){ return ""; } virtual bool live(){ return true; } virtual void setLive(bool){} };
struct TealUI{
    typedef NanoVG G; enum Page{MAIN,PRESETS,CABS,SAVE,SETUP}; TealHost&host; float v[pCount]; Page page=MAIN; int tab=0,cabSlot=0,scroll=0,hot=-1,press=-1,drag=-1,askDel=-1; float dragV=0,lastX=0,lastY=0; bool fine=false; double now=0,lastClick=-9; int lastTgt=-1;
    float mx=-1,my=-1,sc=1,ox=0,oy=0; int img=0; NanoImage panel; bool ready=false; std::string cabPath[2]; std::string msg; double msgT=-9; std::string edit;
    const Color TEAL{4,196,199},PUR{161,45,178},LILAC{213,139,227},INK{36,26,77},DEEP{58,38,133},WHITE{255,255,255},DARK{14,8,32},DIM{150,140,185};
    struct Pre{ std::string name,cat; int factory=-1; std::filesystem::path file; }; std::vector<Pre> pre; int cur=0,mine=0; float snap[pCount]; std::string snapPath[2];
    std::unique_ptr<CabBuilder> cb{new CabBuilder}; CabParams shown; bool curveOk=false; float curve[180]; UserIR uir[2]; int ugen=0;
    explicit TealUI(TealHost&h):host(h){ for(int i=0;i<pCount;i++) v[i]=kParams[i].def; factoryValues(0,v); std::memcpy(snap,v,sizeof v); scan(); cb->rate(48000); }
    void say(const std::string&s){ msg=s; msgT=now+2.5; }
    // ------------------------------------------------ presets
    static std::filesystem::path dir(){ namespace fs=std::filesystem; fs::path b;
       #ifdef _WIN32
        if(const wchar_t*a=_wgetenv(L"APPDATA")) b=a;
       #elif defined(__APPLE__)
        if(const char*h=getenv("HOME")) b=fs::path(h)/"Library"/"Application Support";
       #else
        if(const char*x=getenv("XDG_CONFIG_HOME")) b=x; else if(const char*h=getenv("HOME")) b=fs::path(h)/".config";
       #endif
        return b/"Teal"/"Presets"; }
    void scan(){ pre.clear(); for(int i=0;i<kNumFactory;i++) pre.push_back({kFactory[i].name,kFactory[i].cat,i,{}}); std::vector<Pre> u; std::error_code ec; for(std::filesystem::directory_iterator it(dir(),ec),e; !ec&&it!=e; it.increment(ec)) if(it->path().extension()==".teal"){ std::ifstream f(it->path()); std::string k,n; if(f>>k&&k=="name"){ std::getline(f>>std::ws,n); while(!n.empty()&&(n.back()=='\r'||n.back()==' ')) n.pop_back(); for(char&c:n) if((unsigned char)c<32||(unsigned char)c>126) c='?'; if(n.size()>24) n.resize(24); if(!n.empty()) u.push_back({n,"My Presets",-1,it->path()}); } }
        std::sort(u.begin(),u.end(),[](const Pre&a,const Pre&b){ return a.name<b.name; }); mine=u.size(); pre.insert(pre.end(),u.begin(),u.end()); if(cur>=(int)pre.size()) cur=0; }
    void set(int i,float x){ v[i]=x; host.uiSet(i,x); } void once(int i,float x){ host.uiBegin(i); set(i,x); host.uiEnd(i); }
    void loadCabFile(int s,const std::string&p,bool tell){ cabPath[s]=p; UserIR u; std::string err; if(!p.empty()&&!readWav(p,u,err)&&tell) say(err); uir[s]=std::move(u); ugen++; curveOk=false; }
    void load(int i){ const int n=pre.size(); if(!n) return; i=((i%n)+n)%n; float t[pCount]; std::string up[2]; const Pre p=pre[i]; if(p.factory>=0) factoryValues(p.factory,t); else { for(int k=0;k<pCount;k++) t[k]=kParams[k].def; std::ifstream f(p.file); std::string k,val; while(f>>k){ std::getline(f>>std::ws,val); if(!val.empty()&&val.back()=='\r') val.pop_back(); if(k=="usera") up[0]=val; else if(k=="userb") up[1]=val; else if(k=="caba"||k=="cabb"){ const int slot=k=="cabb"; const size_t b=val.find('|'); int id=0; if(val=="USER") id=kUserCab; else if(b!=std::string::npos) for(int c=0;c<kNumCabs;c++) if(val.substr(0,b)==kCabs[c].group&&val.substr(b+1)==kCabs[c].name) id=c; t[slot?pCabB:pCabA]=id; } else for(int q=0;q<pInMeter;q++) if(k==kParams[q].sym) t[q]=std::min(kParams[q].max,std::max(kParams[q].min,parse(val))); } }
        for(int s=0;s<2;s++) if(!up[s].empty()){ loadCabFile(s,up[s],true); host.uiUserCab(s,up[s]); }
        for(int k=0;k<pInMeter;k++) if(k!=pInTrim&&k!=pBypass&&v[k]!=t[k]) once(k,t[k]); cur=i; std::memcpy(snap,v,sizeof v); }
    static float parse(const std::string&s){ double r=0,d=0; bool neg=false; for(char c:s){ if(c=='-') neg=true; else if(c=='.') d=1; else if(c>='0'&&c<='9'){ if(d>0){ d*=.1; r+=(c-'0')*d; } else r=r*10+c-'0'; } } return (float)(neg?-r:r); }
    static std::string num(float x){ const long q=std::lround(std::fabs(x)*1000); char b[32]; std::snprintf(b,32,"%s%ld.%03ld",x<0&&q?"-":"",q/1000,q%1000); return b; }
    bool edited() const { for(int k=0;k<pInMeter;k++) if(k!=pInTrim&&k!=pBypass&&std::fabs(v[k]-snap[k])>.006) return true; return false; }
    bool save(){ while(!edit.empty()&&edit.back()==' ') edit.pop_back(); if(edit.empty()){ say("Type a name first"); return false; } std::error_code ec; std::filesystem::create_directories(dir(),ec); std::string fn=edit; for(char&c:fn) if(!std::isalnum((unsigned char)c)&&c!='-') c='_'; const auto path=dir()/("P_"+fn+".teal"); { std::ofstream f(path); f<<"name "<<edit<<"\n"; for(int k=0;k<pInMeter;k++){ if(k==pInTrim||k==pBypass) continue; if(k==pCabA||k==pCabB){ const int id=std::lround(v[k]); f<<kParams[k].sym<<" "<<(id>=kUserCab?std::string("USER"):std::string(kCabs[id].group)+"|"+kCabs[id].name)<<"\n"; if(id>=kUserCab) f<<(k==pCabA?"usera ":"userb ")<<cabPath[k==pCabB]<<"\n"; } else f<<kParams[k].sym<<" "<<num(v[k])<<"\n"; } f.close(); if(!f){ say("Could not write the preset file"); return false; } }
        scan(); for(size_t i=0;i<pre.size();i++) if(pre[i].file==path) cur=i; std::memcpy(snap,v,sizeof v); say("Saved "+edit); return true; }
    // ------------------------------------------------ helpers
    void fill(G&g,float x,float y,float w,float h,float r,const Color&c){ g.beginPath(); if(r>0) g.roundedRect(x,y,w,h,r); else g.rect(x,y,w,h); g.fillColor(c); g.fill(); }
    void line(G&g,float x,float y,float w,float h,float r,const Color&c,float t){ g.beginPath(); g.roundedRect(x,y,w,h,r); g.strokeColor(c); g.strokeWidth(t); g.stroke(); }
    void text(G&g,float x,float y,const std::string&s,float sz,const Color&c,int al=NanoVG::ALIGN_CENTER,float ls=0){ g.fontFace("fira"); g.fontSize(sz); g.textLetterSpacing(ls); g.textAlign(al|NanoVG::ALIGN_MIDDLE); g.fillColor(c); g.text(x,y,s.c_str(),nullptr); }
    void fit(G&g,float x,float y,std::string s,float sz,float w,const Color&c,int al=NanoVG::ALIGN_CENTER){ g.fontFace("fira"); g.fontSize(sz); g.textLetterSpacing(0); DGL_NAMESPACE::Rectangle<float> r; g.textBounds(0,0,s.c_str(),nullptr,r); if(r.getWidth()>w) sz*=w/r.getWidth(); text(g,x,y,s,sz,c,al); }
    std::string cabName(int s) const { const int id=std::lround(v[s?pCabB:pCabA]); if(id<kUserCab) return std::string(std::strncmp(kCabs[id].group,"Bass",4)==0?"Bass ":"")+kCabs[id].name; if(cabPath[s].empty()) return "No file loaded"; const size_t p=cabPath[s].find_last_of("/\\"); return cabPath[s].substr(p==std::string::npos?0:p+1); }
    static std::string fmt(int id,float x){ char b[32]; auto hz=[&](double f){ if(f>=1000) std::snprintf(b,32,"%.1f kHz",f/1000); else std::snprintf(b,32,"%.0f Hz",f); }; switch(id){ case pLowCutA:case pLowCutB: if(x<=0) return "Off"; hz(lowCutHz(x)); break; case pHighCutA:case pHighCutB: if(x>=10) return "Off"; hz(highCutHz(x)); break; case pPanA:case pPanB: { const int p=std::lround((x-5)*20); if(!p) return "Center"; std::snprintf(b,32,"%d%% %s",std::abs(p),p<0?"left":"right"); } break; case pBlend: { const int p=std::lround(x*10); std::snprintf(b,32,"A %d  B %d",100-p,p); } break; case pGate: if(x<=0) return "Off"; std::snprintf(b,32,"%.0f dB",-78+x*4.6); break; case pInTrim:case pOutTrim: std::snprintf(b,32,"%+.1f dB",x); break; default: std::snprintf(b,32,"%.1f",x); } return b; }
    static float norm(int id,float x){ return (x-kParams[id].min)/(kParams[id].max-kParams[id].min); }
    static float center(int id){ return id==pPanA||id==pPanB||id==pInTrim||id==pOutTrim||id==pBlend?.5f:0; }
    void updateCurve(){ CabParams c; c.a=std::lround(v[pCabA]);c.b=std::lround(v[pCabB]);c.blend=v[pBlend];c.lo[0]=v[pLowCutA];c.lo[1]=v[pLowCutB];c.hi[0]=v[pHighCutA];c.hi[1]=v[pHighCutB];c.dist[0]=v[pDistA];c.dist[1]=v[pDistB];c.align=v[pAlign]>.5f;c.userGen=ugen; if(curveOk&&c==shown) return; shown=c; curveOk=true; cb->build(c,uir); double t[180],mxv=-200; for(int i=0;i<180;i++){ const double f=40*std::pow(300.,i/179.),w=2*M_PI*f/48000,k=2*std::cos(w); double a=0,b=0; for(int n=0;n<cb->taps;n++){ const double q=cb->L[n]+k*a-b; b=a; a=q; } t[i]=10*std::log10(a*a+b*b-k*a*b+1e-12); } for(int i=0;i<180;i++){ double s=0,ww=0; for(int j=-3;j<=3;j++) if(i+j>=0&&i+j<180){ s+=t[i+j]; ww++; } curve[i]=(float)(s/ww); mxv=std::max(mxv,s/ww); } for(float&z:curve) z=(float)(z-mxv); }
    // ------------------------------------------------ drawing
    // Without OpenGL 2 (some virtual machines and remote desktops) NanoVG has no context: show a plain notice instead.
    void noGl(float W,float H){ glClearColor(.14f,.1f,.3f,1); glClear(GL_COLOR_BUFFER_BIT); glMatrixMode(GL_PROJECTION); glLoadIdentity(); glOrtho(0,W,0,H,-1,1); glMatrixMode(GL_MODELVIEW); glLoadIdentity(); glColor3f(1,1,1); glPixelStorei(GL_UNPACK_ALIGNMENT,1); glRasterPos2f(std::max(0.f,(W-kNoGlW)/2),(H-kNoGlH)/2); glBitmap(kNoGlW,kNoGlH,0,0,0,0,kNoGl); }
    void draw(G&g,float W,float H,double t){ now=t; if(!g.getContext()){ noGl(W,H); return; } if(!ready){ g.createFontFromMemory("fira",kFontTtf,sizeof kFontTtf,false); panel=g.createImageFromMemory(kPanelPng,sizeof kPanelPng,0); ready=true; }
        sc=std::min(W/1280,H/960); ox=(W-1280*sc)/2; oy=(H-960*sc)/2; fill(g,0,0,W,H,0,DARK); g.save(); g.translate(ox,oy); g.scale(sc,sc);
        g.beginPath(); g.rect(0,0,1280,960); g.fillPaint(g.imagePattern(0,0,1280,960,0,panel,1)); g.fill(); mainPage(g); if(page!=MAIN) overlay(g); g.restore(); }
    void button(G&g,const BtnPos&b,const std::string&s,bool on,bool h,float sz=14){ fill(g,b.x,b.y,b.w,b.h,6,on?TEAL:h?Color(78,54,160):DEEP); text(g,b.x+b.w/2,b.y+b.h/2+1,s,sz,on?INK:WHITE,NanoVG::ALIGN_CENTER,.5f); }
    void mainPage(G&g){ const bool mainHot=page==MAIN;
        for(int i=0;i<6;i++) button(g,kBtns[bVOICE0+i],kVoiceNames[i],std::lround(v[pVoice])==i,mainHot&&hot==100+bVOICE0+i); 
        const BtnPos&P=kBtns[bPRESET]; const Pre&p=pre[cur]; fit(g,P.x+P.w/2,P.y+25,p.cat,14,P.w-10,LILAC); fit(g,P.x+P.w/2,P.y+51,p.name,25,P.w-10,WHITE); text(g,P.x+P.w/2,P.y+73,msgT>now?msg:edited()?"edited":"click to browse",12,msgT>now?TEAL:DIM);
        for(int s=0;s<2;s++){ const BtnPos&b=kBtns[s?bCABB:bCABA]; if(mainHot&&hot==100+(s?bCABB:bCABA)) line(g,b.x,b.y,b.w,b.h,6,TEAL,2); fit(g,b.x+12,b.y+b.h/2+1,cabName(s),16,b.w-48,WHITE,NanoVG::ALIGN_LEFT); g.beginPath(); g.moveTo(b.x+b.w-26,b.y+13); g.lineTo(b.x+b.w-12,b.y+13); g.lineTo(b.x+b.w-19,b.y+22); g.closePath(); g.fillColor(TEAL); g.fill(); }
        button(g,kBtns[bALIGN],v[pAlign]>.5f?"ALIGN ON":"ALIGN OFF",v[pAlign]>.5f,mainHot&&hot==100+bALIGN,13);
        { const BtnPos&b=kBtns[bPOWER]; const float x=b.x+b.w/2+1,y=b.y+32; const bool on=v[pBypass]<.5f; if(on){ g.beginPath(); g.circle(x,y,24); g.fillPaint(g.radialGradient(x,y,8,24,Color(4,196,199,.55f),Color(4,196,199,.0f))); g.fill(); } g.beginPath(); g.circle(x,y,12); g.fillColor(on?TEAL:Color(40,34,66)); g.fill(); g.strokeColor(WHITE); g.strokeWidth(3); g.stroke(); }
        for(const KnobPos&k:kKnobs) knob(g,k); 
        for(int m=0;m<2;m++){ const float x=kMeter[0],y=kMeter[1]+m*26; const float db=20*std::log10(std::max(v[m?pOutMeter:pInMeter],1e-5f)); text(g,x,y,m?"OUT":"IN",11,DIM,NanoVG::ALIGN_LEFT); for(int i=0;i<12;i++){ const float th=-42+i*3.9f; const bool on=db>=th; const Color c=i>=11?PUR:i>=9?LILAC:TEAL; fill(g,x+32+i*11.5f,y-6,9.5f,12,1.5f,on?c:Color(52,40,96)); } }
        updateCurve(); graph(g); if(host.standalone()){ const bool on=host.live(); fill(g,432,144,142,24,12,on?TEAL:(std::fmod(now,1.2)<.75||hot==300)?PUR:DEEP); text(g,503,157,on?"LIVE IS ON":"CLICK TO GO LIVE",12,on?INK:WHITE); } }
    void knob(G&g,const KnobPos&k){ const float a0=.75f*M_PI,a1=2.25f*M_PI,n=norm(k.id,v[k.id]),a=a0+(a1-a0)*n,c=a0+(a1-a0)*center(k.id); const bool h=page==MAIN&&(hot==k.id||drag==k.id);
        g.beginPath(); g.arc(k.x,k.y,k.r-3.5f,std::min(a,c),std::max(a,c)+.001f,NanoVG::CW); g.strokeColor(Color(4,196,199,h?.95f:.5f)); g.strokeWidth(2.2f); g.stroke();
        g.beginPath(); g.moveTo(k.x+std::cos(a)*k.r*.3f,k.y+std::sin(a)*k.r*.3f); g.lineTo(k.x+std::cos(a)*k.r*.9f,k.y+std::sin(a)*k.r*.9f); g.strokeColor(TEAL); g.lineCap(NanoVG::ROUND); g.strokeWidth(k.r>24?5:3.6f); g.stroke(); g.lineCap(NanoVG::BUTT);
        if(h){ const std::string s=fmt(k.id,v[k.id]); const float w=std::max(54.f,s.size()*8.6f+14),y=k.y-k.r-30; fill(g,k.x-w/2,y,w,23,6,DARK); line(g,k.x-w/2,y,w,23,6,TEAL,1.5f); text(g,k.x,y+12.5f,s,14,WHITE); } }
    void graph(G&g){ const float x=kGraph[0],y=kGraph[1],w=kGraph[2],h=kGraph[3]; auto X=[&](double f){ return x+8+(w-16)*(float)(std::log(f/40)/std::log(300.)); }; auto Y=[&](float d){ return y+38+(h-62)*std::min(1.f,-d/36.f); };
        static const int fr[]={100,200,500,1000,2000,5000,10000}; for(int f:fr){ g.beginPath(); g.moveTo(X(f),y+34); g.lineTo(X(f),y+h-24); g.strokeColor(Color(62,48,112)); g.strokeWidth(1); g.stroke(); text(g,X(f),y+h-13,f>=1000?std::to_string(f/1000)+"k":std::to_string(f),12,DIM); }
        g.beginPath(); g.moveTo(X(40),y+h-24); for(int i=0;i<180;i++) g.lineTo(x+8+(w-16)*i/179.f,Y(curve[i])); g.lineTo(X(12000),y+h-24); g.closePath(); g.fillPaint(g.linearGradient(x,y+30,x,y+h-24,Color(161,45,178,.55f),Color(161,45,178,.06f))); g.fill();
        g.beginPath(); for(int i=0;i<180;i++){ const float px=x+8+(w-16)*i/179.f; if(i) g.lineTo(px,Y(curve[i])); else g.moveTo(px,Y(curve[i])); } g.strokeColor(TEAL); g.strokeWidth(3); g.lineJoin(NanoVG::ROUND); g.stroke(); }
    // ------------------------------------------------ overlay pages
    struct Cell{ float x,y,w,h; }; static Cell cell(int i){ return {92+(i/20)*275.f,122+(i%20)*37.f,267,33}; }
    std::vector<int> items() const { std::vector<int> r; if(page==PRESETS){ for(size_t i=0;i<pre.size();i++) if((pre[i].factory<0)==(tab==1)) r.push_back(i); } else for(int i=0;i<kNumCabs;i++) if((std::strncmp(kCabs[i].group,"Bass",4)==0)==(tab==1)) r.push_back(i); return r; }
    static const char*keys(){ return "1234567890QWERTYUIOPASDFGHJKL-ZXCVBNM&' "; }
    void chip(G&g,int id,float x,float y,float w,const std::string&s,bool on){ BtnPos b={x,y,w,34}; button(g,b,s,on,hot==id,15); }
    void overlay(G&g){ fill(g,0,0,1280,960,0,Color(8,4,15,.72f)); fill(g,70,40,1140,880,14,Color(26,18,58)); line(g,70,40,1140,880,14,TEAL,3); static const char*T[]={"","PRESETS","","SAVE PRESET","SETUP"}; text(g,96,78,page==CABS?(cabSlot?"CAB B":"CAB A"):T[page],24,TEAL,NanoVG::ALIGN_LEFT,2); chip(g,900,1080,61,106,"CLOSE",false);
        if(page==PRESETS||page==CABS){ chip(g,901,page==PRESETS?270:220,61,140,page==PRESETS?"FACTORY":"GUITAR",tab==0); chip(g,902,page==PRESETS?418:368,61,140,page==PRESETS?"MINE":"BASS",tab==1); if(page==CABS) chip(g,903,560,61,170,"LOAD WAV FILE",false);
            const auto it=items(); const int n=it.size(); scroll=std::max(0,std::min(scroll,(n-61)/20)); if(!n) text(g,640,420,"Nothing saved yet. Press SAVE on the main panel to keep a sound.",18,DIM);
            for(int k=0;k<80&&k+scroll*20<n;k++){ const int id=it[k+scroll*20]; const Cell c=cell(k); const bool on=page==PRESETS?id==cur:id==std::lround(v[cabSlot?pCabB:pCabA]); const bool h=hot==1000+k; fill(g,c.x,c.y,c.w,c.h,6,on?PUR:h?DEEP:INK); const std::string a=page==PRESETS?pre[id].name:kCabs[id].name,b=page==PRESETS?(tab?(askDel==id?"Sure?":"Delete"):pre[id].cat):(tab?kCabs[id].group+5:kCabs[id].group); fit(g,c.x+10,c.y+17.5f,a,15.5f,158,WHITE,NanoVG::ALIGN_LEFT); fit(g,c.x+c.w-9,c.y+17.5f,b,12,85,tab&&page==PRESETS?(hot==2000+k?WHITE:LILAC):on?WHITE:LILAC,NanoVG::ALIGN_RIGHT); }
            text(g,640,896,page==PRESETS?"Click to hear one. Close when you like it.":"Click to hear one. Impulse responses by Darwin's Cat, darwinscat.com, CC BY 4.0",13,DIM); }
        if(page==SAVE){ fill(g,290,170,700,64,10,DARK); line(g,290,170,700,64,10,PUR,2); text(g,310,203,edit+(std::fmod(now,1.)<.5?"_":" "),30,WHITE,NanoVG::ALIGN_LEFT,1); for(int i=0;i<40;i++){ const float x=290+(i%10)*71.f,y=270+(i/10)*74.f; const bool h=hot==1000+i; fill(g,x,y,61,62,8,h?PUR:INK); line(g,x,y,61,62,8,DEEP,2); if(i==39) fill(g,x+14,y+40,33,4,2,WHITE); else text(g,x+30.5f,y+32,std::string(1,keys()[i]),25,WHITE); }
            chip(g,910,290,590,200,"DELETE LETTER",false); chip(g,911,790,590,200,"SAVE",true); text(g,640,680,msgT>now?msg:"Type or click. Input level and power are not part of a preset.",16,msgT>now?TEAL:DIM); }
        if(page==SETUP){ float y=130; if(host.standalone()){ for(int i=0;i<host.rows();i++,y+=66){ text(g,220,y,host.label(i),14,LILAC,NanoVG::ALIGN_LEFT,1); fill(g,220,y+13,840,36,6,INK); fit(g,640,y+32,host.value(i),17,700,WHITE); for(int d=0;d<2;d++){ const float x=d?1036:244; const bool h=hot==(d?1100:1000)+i; g.beginPath(); g.moveTo(x+(d?-7:7),y+22); g.lineTo(x+(d?7:-7),y+31); g.lineTo(x+(d?-7:7),y+40); g.closePath(); g.fillColor(h?WHITE:TEAL); g.fill(); } } text(g,640,y+18,host.status(),18,TEAL); text(g,640,y+48,"Use headphones, not speakers, when playing through a built-in microphone.",15,LILAC); y+=100; }
            else { text(g,640,y+10,"Your DAW handles audio input and output.",18,WHITE); y+=60; }
            text(g,640,y+10,"ABOUT",16,TEAL,NanoVG::ALIGN_CENTER,2); static const char*L[]={"Teal 1.0.0 by LexLongcoding","Cabinet impulse responses by Darwin's Cat, darwinscat.com, licensed CC BY 4.0, shortened and leveled","Logo font Shrikhand and interface font Fira Sans, SIL Open Font License","Built with DPF, pugl, NanoVG and miniaudio. Not affiliated with any amplifier maker."}; for(int i=0;i<4;i++) text(g,640,y+42+i*27,L[i],16,i?DIM:WHITE); } }
    // ------------------------------------------------ input. ids: 0.. param knobs, 100.. panel buttons, 300 live, 900.. page chips, 1000.. cells
    static bool in(float x,float y,float a,float b,float w,float h){ return x>=a&&y>=b&&x<a+w&&y<b+h; }
    int hit(){ if(page==MAIN){ if(host.standalone()&&in(mx,my,432,144,142,24)) return 300; for(const KnobPos&k:kKnobs) if(std::hypot(mx-k.x,my-k.y)<k.r+7) return k.id; for(int i=0;i<bCount;i++) if(in(mx,my,kBtns[i].x,kBtns[i].y,kBtns[i].w,kBtns[i].h)) return 100+i; return -1; }
        if(in(mx,my,1080,61,106,34)) return 900; if(page==PRESETS||page==CABS){ if(in(mx,my,page==PRESETS?270:220,61,140,34)) return 901; if(in(mx,my,page==PRESETS?418:368,61,140,34)) return 902; if(page==CABS&&in(mx,my,560,61,170,34)) return 903; const int n=items().size(); for(int k=0;k<80&&k+scroll*20<n;k++){ const Cell c=cell(k); if(in(mx,my,c.x,c.y,c.w,c.h)) return page==PRESETS&&tab==1&&mx>c.x+c.w-62?2000+k:1000+k; } }
        if(page==SAVE){ for(int i=0;i<40;i++) if(in(mx,my,290+(i%10)*71,270+(i/10)*74,61,62)) return 1000+i; if(in(mx,my,290,590,200,34)) return 910; if(in(mx,my,790,590,200,34)) return 911; }
        if(page==SETUP&&host.standalone()) for(int i=0;i<host.rows();i++) if(in(mx,my,220,143+i*66,840,36)) return (mx>640?1100:1000)+i; if(!in(mx,my,70,40,1140,880)) return 900; return -1; }
    void where(double x,double y){ mx=(float)(x-ox)/sc; my=(float)(y-oy)/sc; }
    void motion(double x,double y){ where(x,y); if(drag>=0){ const ParamInfo&q=kParams[drag]; const float d=(lastY-my)+(mx-lastX)*.5f; lastX=mx; lastY=my; dragV=std::min(q.max,std::max(q.min,dragV+d*(q.max-q.min)/(fine?1400:230))); set(drag,dragV); hot=drag; } else hot=hit(); }
    void wheel(double x,double y,double d){ where(x,y); hot=hit(); if(page!=MAIN){ scroll-=d>0?1:-1; return; } if(hot>=0&&hot<100){ const ParamInfo&q=kParams[hot]; const float st=(q.max-q.min)/(fine?200:40); once(hot,std::min(q.max,std::max(q.min,v[hot]+(d>0?st:-st)))); } }
    void mouse(bool dn,double x,double y){ where(x,y); hot=hit(); if(!dn){ if(drag>=0){ host.uiEnd(drag); drag=-1; press=-1; return; } const int p=press; press=-1; if(p>=0&&p==hot) click(p); return; }
        press=hot; if(page==MAIN&&hot>=0&&hot<100){ if(lastTgt==hot&&now-lastClick<.35){ lastTgt=-1; once(hot,kParams[hot].def); press=-1; return; } lastTgt=hot; lastClick=now; drag=hot; dragV=v[hot]; lastX=mx; lastY=my; host.uiBegin(hot); } }
    void openPage(Page p){ page=p; scroll=0; askDel=-1; hot=-1; }
    void click(int h){ if(h==300){ host.setLive(!host.live()); return; } if(h==900){ page=MAIN; return; }
        if(h>=100&&h<100+bCount){ const int b=h-100; if(b>=bVOICE0&&b<bVOICE0+6) once(pVoice,b-bVOICE0);  else switch(b){ case bPRESET: tab=pre[cur].factory<0; scan(); openPage(PRESETS); break; case bPREV: load(cur-1); break; case bNEXT: load(cur+1); break; case bSAVE: edit=pre[cur].factory<0?pre[cur].name:""; openPage(SAVE); break; case bSETUP: openPage(SETUP); break; case bPOWER: once(pBypass,v[pBypass]<.5f); break; case bALIGN: once(pAlign,v[pAlign]<.5f); break; case bLOADA: host.uiPickFile(0); break; case bLOADB: host.uiPickFile(1); break; case bCABA:case bCABB: { cabSlot=b==bCABB; const int id=std::lround(v[cabSlot?pCabB:pCabA]); tab=id<kUserCab&&std::strncmp(kCabs[id].group,"Bass",4)==0; openPage(CABS); } break; } return; }
        if(page==PRESETS||page==CABS){ if(h==901||h==902){ tab=h-901; scroll=0; askDel=-1; return; } if(h==903){ host.uiPickFile(cabSlot); return; } const auto it=items(); if(h>=2000){ const int id=it[h-2000+scroll*20]; if(askDel!=id){ askDel=id; return; } std::error_code ec; std::filesystem::remove(pre[id].file,ec); const std::string keep=pre[cur].name; const bool f=pre[cur].factory>=0; scan(); cur=0; for(size_t i=0;i<pre.size();i++) if(pre[i].name==keep&&(pre[i].factory>=0)==f) cur=i; askDel=-1; return; } if(h>=1000){ const int id=it[h-1000+scroll*20]; askDel=-1; if(page==PRESETS) load(id); else once(cabSlot?pCabB:pCabA,id); } return; }
        if(page==SAVE){ if(h==911){ if(save()) page=MAIN; } else if(h==910){ if(!edit.empty()) edit.pop_back(); } else if(h>=1000) key(keys()[h-1000]); return; }
        if(page==SETUP&&h>=1000) host.step(h>=1100?h-1100:h-1000,h>=1100?1:-1); }
    bool key(int c){ if(c==27&&page!=MAIN){ page=MAIN; return true; } if(page!=SAVE) return false; if(c==8||c==127){ if(!edit.empty()) edit.pop_back(); return true; } if(c==13||c==10){ if(save()) page=MAIN; return true; } if(c>=32&&c<127){ if(edit.size()<24) edit+=(char)c; return true; } return false; }
    void fileChosen(int s,const std::string&p){ UserIR u; std::string e; if(!readWav(p,u,e)){ say(e); return; } loadCabFile(s,p,false); host.uiUserCab(s,p); once(s?pCabB:pCabA,kUserCab); say("Loaded into cab "+std::string(s?"B":"A")); }
};
