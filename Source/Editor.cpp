// SPDX-License-Identifier: MIT
#include "DistrhoUI.hpp"
#include "Draw.hpp"

START_NAMESPACE_DISTRHO
using namespace semilla;
class Editor final : public UI {
    Panel panel;
    Clock::time_point next{};
    int editing=-1;
    Canvas view() const { return {int(getWidth()),int(getHeight())}; }
    void finish() {
        if (editing>=0) editParameter(editing,false);
        editing=-1;
    }
    void write(int i,float v) {
        v=clean(i,v);
        if (panel.get(i)==v) return;
        if (editing!=i) {
            finish(); editParameter(i,true); editing=i;
        }
        panel.feedback(i,v);
        setParameterValue(i,v);
        if (panel.drag<0) finish();
    }
    bool play(int note) {
        if (note<0) return false;
        if(note==uiStop){setState("stopPlayback","1");return true;}
        if(note>=keyOff) sendNote(0,note-keyOff,0);
        else {
            sendNote(0,note,108);
            if(!panel.sustained(note)) sendNote(0,note,0);
        }
        return true;
    }
    void parameterChanged(uint32_t i,float v) override { panel.feedback(i,v); }
    void uiFocus(bool focus,CrossingMode) override {
        if (!focus) { finish(); panel.blur([this](int note){play(note);}); }
    }
    bool onKeyboard(const KeyboardEvent& e) override {
        if (e.press && (e.mod&(kModifierAlt|kModifierControl|kModifierSuper))) return false;
        if(panel.input.active()&&e.press){
            panel.type(pm::ui::editorKey(e.key,kKeyPad0,kKeyPad1,kKeyPadEnter,kKeyPadDecimal,kKeyPadSubtract),
                       [this](int i,float v){write(i,v);});
            repaint();return true;
        }
        return play(panel.letter(e.key,e.press));
    }
    bool onMouse(const MouseEvent& e) override {
        int x=view().localX(e.pos.getX()),y=view().localY(e.pos.getY());
        finish();
        if (e.press) play(panel.down(x,y,e.button==3,[this](int i,float v){write(i,v);}));
        else play(panel.up(x,y));
        repaint();
        return true;
    }
    bool onMotion(const MotionEvent& e) override {
        panel.move(view().localX(e.pos.getX()),view().localY(e.pos.getY()),
                   [this](int i,float v){write(i,v);});
        return panel.drag!=-1 || panel.scrolling || panel.movingCamera();
    }
    bool onScroll(const ScrollEvent& e) override {
        return panel.wheel(view().localX(e.pos.getX()),view().localY(e.pos.getY()),
                           e.delta.getY()+e.delta.getX());
    }
    void uiIdle() override {
        play(panel.hold(Clock::now()));
        if (panel.dirty && Clock::now()>=next) repaint();
    }
#ifdef SEMILLA_PORTABLE_UI
    Portable output;
    void onDisplay() override {
        auto v=view();
        if (v.w<2 || v.h<2) return;
        Draw(output,panel,v,DISTRHO_PLUGIN_NUM_OUTPUTS==6);
        glClearColor(17.f/255,22.f/255,25.f/255,1);
        glClear(GL_COLOR_BUFFER_BIT);
        glDisable(GL_BLEND);
        glMatrixMode(GL_PROJECTION); glLoadIdentity();
        glMatrixMode(GL_MODELVIEW); glLoadIdentity();
        glRasterPos2f(-1.f+2.f*v.x()/v.w,1.f-2.f*v.y()/v.h);
        glPixelZoom(1,-1);
        auto& screen=output.screen;
        glDrawPixels(screen.w,screen.h,0x80E1 /* BGRA */,GL_UNSIGNED_BYTE,screen.data.data());
        glPixelZoom(1,1);
        next=Clock::now()+std::chrono::milliseconds(33);
    }
#else
    void onCairoDisplay(const CairoGraphicsContext& context) override {
        if (view().scale()>0) Draw(context.handle,panel,view(),DISTRHO_PLUGIN_NUM_OUTPUTS==6);
        next=Clock::now()+std::chrono::milliseconds(33);
    }
#endif
public:
    Editor():UI(Canvas::width,Canvas::height) {
        static_assert(DISTRHO_UI_DEFAULT_WIDTH==Canvas::width && DISTRHO_UI_DEFAULT_HEIGHT==Canvas::height);
        setGeometryConstraints(840,600,true,false,false);
    }
};
UI* createUI() { return new Editor; }
END_NAMESPACE_DISTRHO
