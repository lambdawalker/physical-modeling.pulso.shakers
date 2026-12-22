// SPDX-License-Identifier: MIT
#include "DistrhoUI.hpp"
#include "vendor/pulso/common/include/pm/ui/studio.hpp"
#include "Draw.hpp"
#include <sstream>
#ifdef PULSO_BROWSER_UI
#include "studio-panels.hpp"
#include "execution-editor.hpp"
#endif

#ifndef PULSO_BROWSER_UI
#include <pm/ui/native_workspace.hpp>
#ifdef SEMILLA_PORTABLE_UI
#include <pm/ui/native_software.inc>
#else
#include <pm/ui/native_cairo.hpp>
#endif
#endif

START_NAMESPACE_DISTRHO
using namespace semilla;
class Editor final : public UI {
    Panel panel;
    Clock::time_point next{};
    int editing=-1;
    Canvas view() const { return {int(getWidth()),int(getHeight())}; }
#ifndef PULSO_BROWSER_UI
    pm::ui::NativeWorkspace native{{650,66,470,444},{16,84,628,80},{16,164,628,346},638,80,false};
#ifdef SEMILLA_PORTABLE_UI
    pm::ui::NativeSoftwareBrush nativeOutput;
#endif
    void syncNative(){
        native.setView(view(),panel.stripVisible()&&!panel.studioPanel.open);
    }
    void refreshNative(){
        native.catalog.clear();
        for(int i:dials){if(!panel.enabled(i))continue;auto k=specs[i];const int v=depthId(i);
            native.add({i,v,panel.assignedCC(i),v>=0?panel.assignedCC(v):-1,k.name,i<4?"Left Body Mix":i<8?"Right Body Mix":"Body Mix",{},panel.get(i),k.lo,k.hi,k.initial,v>=0?panel.get(v):0,units(i)});
        }
        native.add({motion::Friction,-1,-1,-1,"Friction","Body Mix",{},panel.get(motion::Friction),0,100,40,0,{"%"},false});
        native.filter();
    }
#endif
    void finish() {
        if (editing>=0) editParameter(editing,false);
        editing=-1;
    }
    void write(int i,float v) {
        v=i>=motion::first?motion::clean(i,v):clean(i,v);
        if (panel.get(i)==v) return;
        if (editing!=i) {
            finish(); editParameter(i,true); editing=i;
        }
        panel.feedback(i,v);
        setParameterValue(i,v);
#ifndef PULSO_BROWSER_UI
        if(native.dragActive())return;
#endif
        if (panel.drag<0) finish();
    }
    void flushExecution(){
        if(!panel.keyEditor.audition)return;
        panel.keyEditor.audition=false;panel.keyEditor.ensure(panel.book());
        const auto& d=panel.keyEditor.draft;
        std::ostringstream out;out<<d.part<<" "<<108;
        for(int f=0;f<motion::Fields;++f)out<<" "<<d.recipe[f];
        setState("executionPreview",out.str().c_str());
    }
    bool play(int note) {
        if (note<0) return false;
        if(note==uiStop){setState("stopPlayback","1");return true;}
        if(note>=keyOff) sendNote(0,note-keyOff,0);
        else {
            sendNote(0,note,108);
            if(!panel.sustained(note)||panel.tapRelease==note) sendNote(0,note,0);
            panel.tapRelease=-1;
        }
        return true;
    }

    int studioEdit=-1;
    void endStudio(){
        if(studioEdit>=0)editParameter(studioEdit,false);
        studioEdit=-1;
    }
    void writeStudio(int i,float v){
        if(studioEdit!=i){endStudio();editParameter(i,true);studioEdit=i;}
        parameterChanged(i,v);setParameterValue(i,v);
        if(panel.studioPanel.drag<0)endStudio();
    }
    void parameterChanged(uint32_t i,float v) override {
        auto& model=panel.studioPanel;
        if(model.modelChange(i,v)){
            if(i==unsigned(model.options.base+pm::model::polar))panel.cameraChanged();
            if(i<unsigned(model.options.base+pm::model::fields)||model.open){panel.dirty=true;repaint();}
            return;
        }
        if(studioId(i)){
            panel.studioPanel.values.set(i-studioStart,v);panel.cameraChanged();
            panel.dirty=true;repaint();return;
        }
        panel.feedback(i,v);
    }
    void uiFocus(bool focus,CrossingMode) override {
#ifndef PULSO_BROWSER_UI
        if(!focus){finish();native.blur();}
#endif
        if(!focus){endStudio();panel.studioPanel.blur();}
        if (!focus) { finish(); panel.blur([this](int note){play(note);}); }
    }
    bool onKeyboard(const KeyboardEvent& e) override {
#ifndef PULSO_BROWSER_UI
        syncNative();
        const bool find=(e.mod&(kModifierControl|kModifierSuper))&&(e.key=='f'||e.key=='F');
        const bool modified=e.mod&(kModifierControl|kModifierAlt|kModifierSuper);
        if(native.routeKey(e.key,e.press,modified,find,panel.input)){repaint();return true;}
#endif
        if(e.press&&!panel.input.active()&&panel.stripVisible()&&
           !(e.mod&(kModifierControl|kModifierAlt|kModifierSuper))&&
           panel.studioPanel.key(panel.pose,panel.pose.threeD,e.key==kKeyHome,
               pm::ui::editorKey(e.key,kKeyPad0,kKeyPad1,kKeyPadEnter,kKeyPadDecimal,kKeyPadSubtract),
               [this](int i,float v){writeStudio(i,v);})){
            panel.cameraChanged();repaint();return true;
        }
        if(e.press&&panel.keyEditor.open()){panel.type(e.key,[this](int i,float v){write(i,v);});flushExecution();repaint();return true;}
        if (e.press && (e.mod&(kModifierAlt|kModifierControl|kModifierSuper))) return false;
        if(panel.input.active()&&e.press){
            panel.type(pm::ui::editorKey(e.key,kKeyPad0,kKeyPad1,kKeyPadEnter,kKeyPadDecimal,kKeyPadSubtract),
                       [this](int i,float v){write(i,v);});
            repaint();return true;
        }
        return play(panel.letter(e.key,e.press));
    }
    bool onMouse(const MouseEvent& e) override {
        pm::ui::DialModifiers modifiers(e.press&&e.button==kMouseButtonLeft&&(e.mod&kModifierShift));
#ifndef PULSO_BROWSER_UI
        syncNative();
        const int px=e.pos.getX(),py=e.pos.getY();
        if(!e.press&&(native.dragActive()||native.state.handle!=pm::ui::WorkspaceInteraction::Handle::None)){finish();native.release();repaint();return true;}
        if(e.press){refreshNative();
            if(native.press(px,py,e.button==kMouseButtonRight,panel.input,[this](int id,float v){write(id,v);},[this](bool all){(void)all;})){if(native.pressedControl>=0&&native.pressedControl<8){panel.selected=native.pressedControl/4;}repaint();return true;}
            native.capture(px,py);
        }
        const auto [x,y]=native.point(px,py,true);
        if(!e.press)native.release();
#else
        int x=view().localX(e.pos.getX()),y=view().localY(e.pos.getY());
#endif
        if(e.press&&!panel.keyEditor.open()&&(e.mod&kModifierControl)&&pm::ui::Piano::area.contains(x,y)){panel.keyEditor.choose(panel.noteAt(x,y),panel.selected);panel.input.cancel();repaint();return true;}
        if(panel.studioPanel.mouse(panel.micStrip(),panel.stripVisible(),panel.pose.threeD,x,y,e.press,
                           e.button==kMouseButtonMiddle,e.mod&kModifierShift,e.mod&kModifierControl,
                           [this](int i,float v){writeStudio(i,v);})){
            if(e.press)panel.input.cancel();
            else endStudio();
            panel.dirty=true;repaint();return true;
        }
        finish();
        if (e.press) play(panel.down(x,y,e.button==kMouseButtonRight,[this](int i,float v){write(i,v);}));
        else play(panel.up(x,y));
        flushExecution();repaint();
        return true;
    }
    bool onMotion(const MotionEvent& e) override {
#ifndef PULSO_BROWSER_UI
        syncNative();
        const int px=e.pos.getX(),py=e.pos.getY();
        if(native.focusedPointer(px,py))repaint();
        if(native.move(px,py,[this](int id,float v){write(id,v);})){repaint();return true;}
        const auto [x,y]=native.point(px,py,true);
#else
        int x=view().localX(e.pos.getX()),y=view().localY(e.pos.getY());
#endif
        if(panel.studioPanel.move(panel.pose,x,y,[this](int i,float v){writeStudio(i,v);})){
            panel.cameraChanged();repaint();return true;
        }
        panel.move(x,y,
                   [this](int i,float v){write(i,v);});
        return panel.drag!=-1 || panel.scrolling || panel.movingCamera();
    }
    bool onScroll(const ScrollEvent& e) override {
#ifndef PULSO_BROWSER_UI
        syncNative();
        const int px=e.pos.getX(),py=e.pos.getY();
        refreshNative();
        if(native.scroll(px,py,e.delta.getY()?e.delta.getY():e.delta.getX(),e.mod&kModifierControl,e.mod&kModifierShift,[this](int id,float v){write(id,v);})){repaint();return true;}
        const auto [x,y]=native.point(px,py);
#else
        int x=view().localX(e.pos.getX()),y=view().localY(e.pos.getY());
#endif
        if(panel.keyEditor.scroll(x,y,e.delta.getY()+e.delta.getX(),e.mod&kModifierControl,e.mod&kModifierShift,panel.book())){repaint();return true;}
        return panel.wheel(x,y,
                           e.delta.getY()+e.delta.getX());
    }
    void uiIdle() override {
        if(panel.studioPanel.loadIR){panel.studioPanel.loadIR=false;requestStateFile("pulsoIR");}
        if(panel.studioPanel.inspecting()){panel.studioPanel.phase+=.13;panel.dirty=true;repaint();}
        play(panel.hold(Clock::now()));
        if (panel.dirty && Clock::now()>=next) repaint();
    }
#ifdef SEMILLA_PORTABLE_UI
    Portable output;
    void onDisplay() override {
        auto v=view();
        if (v.w<2 || v.h<2) return;
#ifndef PULSO_BROWSER_UI
        syncNative();refreshNative();
        Draw(output,panel,native.visible?native.rasterView<Canvas>():v,DISTRHO_PLUGIN_NUM_OUTPUTS==6);
        if(native.visible)nativeOutput.compose(native,output,panel.input);
#else
        Draw(output,panel,v,DISTRHO_PLUGIN_NUM_OUTPUTS==6);
#endif
        glClearColor(17.f/255,22.f/255,25.f/255,1);
        glClear(GL_COLOR_BUFFER_BIT);
        glDisable(GL_BLEND);
        glMatrixMode(GL_PROJECTION); glLoadIdentity();
        glMatrixMode(GL_MODELVIEW); glLoadIdentity();
#ifndef PULSO_BROWSER_UI
        glRasterPos2f(native.visible?-1.f:-1.f+2.f*v.x()/v.w,native.visible?1.f:1.f-2.f*v.y()/v.h);
#else
        glRasterPos2f(-1.f+2.f*v.x()/v.w,1.f-2.f*v.y()/v.h);
#endif
        glPixelZoom(1,-1);
#ifndef PULSO_BROWSER_UI
        auto& screen=native.visible?nativeOutput.screen:output.screen;
#else
        auto& screen=output.screen;
#endif
        glDrawPixels(screen.w,screen.h,0x80E1 /* BGRA */,GL_UNSIGNED_BYTE,screen.data.data());
        glPixelZoom(1,1);
        next=Clock::now()+std::chrono::milliseconds(33);
    }
#else
    void onCairoDisplay(const CairoGraphicsContext& context) override {
        if(view().scale()<=0)return;
#ifndef PULSO_BROWSER_UI
        syncNative();refreshNative();
        pm::ui::paintNativeCairo(context.handle,native,panel.input,[this](cairo_t* c,Canvas canvas){Draw(c,panel,canvas,DISTRHO_PLUGIN_NUM_OUTPUTS==6);});
#else
        Draw(context.handle,panel,view(),DISTRHO_PLUGIN_NUM_OUTPUTS==6);
#endif
        next=Clock::now()+std::chrono::milliseconds(33);
    }
#endif
public:
#ifdef PULSO_BROWSER_UI
#include "cc-adapter.inc"
#include "BrowserPanels.inc"
#endif
    Editor():UI(Canvas::width,Canvas::height) {
        panel.studioPanel.options.multi=DISTRHO_PLUGIN_NUM_OUTPUTS>2;
#ifndef PULSO_BROWSER_UI
        panel.nativeWorkspace=true;
#endif
        static_assert(DISTRHO_UI_DEFAULT_WIDTH==Canvas::width && DISTRHO_UI_DEFAULT_HEIGHT==Canvas::height);
#ifdef PULSO_BROWSER_UI
        setGeometryConstraints(840,600,true,false,false);
#else
        setGeometryConstraints(560,520,false,false,false);
#endif
    }
};
UI* createUI() { return new Editor; }
END_NAMESPACE_DISTRHO
