#include "DistrhoUI.hpp"
#include "../ui/TealUI.h"
#include <chrono>
START_NAMESPACE_DISTRHO
class TealPluginUI : public UI, TealHost {
    TealUI ui; std::chrono::steady_clock::time_point t0=std::chrono::steady_clock::now(); double last=0; bool pick[2]={false,false};
    double t() const { return std::chrono::duration<double>(std::chrono::steady_clock::now()-t0).count(); }
    // With display scaling no resize event may arrive, so always match the real window.
    void follow(){ const auto w=getWindow().getSize(); if(w.getWidth()>1&&w.getHeight()>1&&(w.getWidth()!=getWidth()||w.getHeight()!=getHeight())) Widget::setSize(w); }
public:
    TealPluginUI() : UI(1040,780), ui(*this) { const double s=getScaleFactor(); setGeometryConstraints(640,480,true); if(s!=1.0) setSize(1040*s,780*s); follow(); }
    ~TealPluginUI() override { if(ui.drag>=0) editParameter(ui.drag,false); }
protected:
    void uiBegin(int i) override { editParameter(i,true); } void uiEnd(int i) override { editParameter(i,false); } void uiSet(int i,float v) override { setParameterValue(i,v); }
    void uiPickFile(int s) override { pick[s]=true; if(!requestStateFile(s?"userb":"usera")) pick[s]=false; }
    void uiUserCab(int s,const std::string&p) override { setState(s?"userb":"usera",p.c_str()); }
    void parameterChanged(uint32_t i,float v) override { if(i<pCount&&(int)i!=ui.drag) ui.v[i]=v; }
    void stateChanged(const char*k,const char*v) override { const int s=std::strcmp(k,"userb")==0; ui.loadCabFile(s,v,pick[s]); if(pick[s]){ pick[s]=false; if(ui.uir[s].ok) ui.once(s?pCabB:pCabA,kUserCab); } }
    void uiIdle() override { follow(); if(t()-last>.03){ last=t(); repaint(); } }
    void onNanoDisplay() override { ui.draw(*this,getWidth(),getHeight(),t()); }
    bool onMouse(const MouseEvent&e) override { if(e.button!=1) return false; ui.fine=e.mod&kModifierShift; ui.mouse(e.press,e.pos.getX(),e.pos.getY()); return true; }
    bool onMotion(const MotionEvent&e) override { ui.fine=e.mod&kModifierShift; ui.motion(e.pos.getX(),e.pos.getY()); return ui.drag>=0; }
    bool onScroll(const ScrollEvent&e) override { const double d=e.delta.getY(); if(d==0) return false; ui.fine=e.mod&kModifierShift; ui.wheel(e.pos.getX(),e.pos.getY(),d); return true; }
    bool onKeyboard(const KeyboardEvent&e) override { return e.press&&(e.key==8||e.key==127||e.key==13||e.key==27)&&ui.key(e.key); }
    bool onCharacterInput(const CharacterInputEvent&e) override { return e.character>=32&&e.character<127&&ui.key(e.character); }
    DISTRHO_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TealPluginUI)
};
UI*createUI(){ return new TealPluginUI(); }
END_NAMESPACE_DISTRHO
