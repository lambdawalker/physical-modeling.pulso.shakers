// SPDX-License-Identifier: MIT
#ifndef SEMILLA_SYSTEM_CAIRO
#define SEMILLA_PORTABLE_UI
#endif
#define SDL_MAIN_HANDLED
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include "../Engine.hpp"
#include "../Draw.hpp"
#include <pm/play/standalone.hpp>
#include <SDL.h>
#include <atomic>
#include <memory>
#include <string_view>

#include <pm/ui/sdl_workspace.hpp>
#ifdef SEMILLA_PORTABLE_UI
#include <pm/ui/native_software.inc>
#else
#include <pm/ui/native_cairo.hpp>
#endif
using namespace semilla;
namespace {
#include "../Workspace.inc"
struct Audio {
    static_assert(std::atomic<float>::is_always_lock_free && std::atomic<unsigned>::is_always_lock_free);
    Engine engine;
    std::atomic<float> controls[motion::storageEnd]{}, hits[2]{}, traces[2]{};
    std::atomic<unsigned> read{0},write{0},silence{0};
    static constexpr unsigned capacity=128;
    Event queue[capacity]{};
    Audio() {
        engine.studio.options.setup(pm::model::grain,total);
        for(int i=0;i<motion::storageEnd;++i)
            controls[i]=studioId(i)?engine.studio.get(i-studioStart):i>=total&&i<motion::first?engine.studio.options.v[i-total]:engine.get(i);
    }
    void play(int note) {
        if (note<0) return;
        if(note==uiStop){silence=1;return;}
        auto cursor=write.load();
        if (cursor-read.load()==capacity) {
            if (note==stop || note>=keyOff) silence=1;
            return;
        }
        queue[cursor%capacity]={0,3,{0x90,uint8_t(note%keyOff),uint8_t(note<keyOff?108:0)}};
        write=cursor+1;
    }
    static void callback(void* ptr, Uint8* data, int size) {
        auto& a=*static_cast<Audio*>(ptr);
        for(int i=0;i<motion::storageEnd;++i){
            if(studioId(i))a.engine.studio.set(i-studioStart,a.controls[i].load());
            else if(i>=total&&i<motion::first)a.engine.studio.options.set(i-total,a.controls[i].load());
            else if(!outputId(i)&&!motion::output(i))a.engine.set(i,a.controls[i].load());
        }
        unsigned start=a.read.load(),end=a.write.load(),n=end-start;
        Event events[capacity];
        for (unsigned i=0; i<n; ++i) events[i]=a.queue[(start+i)%capacity];
        a.read=end;
        if (a.silence.exchange(0)) { n=1; events[0]={0,3,{0xb0,120,0}}; }
        float l[512],r[512],*out[]={l,r};
        float* dst=reinterpret_cast<float*>(data);
        for (int left=size/8; left>0; left-=512) {
            int frames=std::min(512,left);
            a.engine.render(out,frames,events,n,48000);
            n=0;
            for (int i=0; i<frames; ++i) { *dst++=l[i]; *dst++=r[i]; }
        }
        for (int i=0; i<2; ++i) {
            a.traces[i]=a.engine.get(TraceA+i);
            a.hits[i]=a.engine.get(HitA+i);
            a.controls[motion::DurationA+i]=a.engine.get(motion::DurationA+i);
            a.controls[motion::PositionA+i]=a.engine.get(motion::PositionA+i);
            a.controls[motion::NoteA+i]=a.engine.get(motion::NoteA+i);
        }
    }
};
int error() {
    fprintf(stderr,"Semilla: %s\n",SDL_GetError());
    SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR,"Semilla",SDL_GetError(),nullptr);
    SDL_Quit();
    return 1;
}
}

int main(int argc,char** argv) {
    SDL_SetMainReady();
    bool test=argc==2 && std::string_view(argv[1])=="--test";
    if (SDL_Init(SDL_INIT_AUDIO|SDL_INIT_VIDEO)<0) return error();
    auto audio=std::make_unique<Audio>();
    SDL_AudioSpec spec{};
    spec.freq=48000; spec.format=AUDIO_F32SYS; spec.channels=2; spec.samples=256;
    spec.callback=Audio::callback; spec.userdata=audio.get();
    auto device=SDL_OpenAudioDevice(nullptr,0,&spec,nullptr,0);
    if (!device) return error();
    auto* window=SDL_CreateWindow("Semilla",SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,
                                  Canvas::width,Canvas::height,SDL_WINDOW_RESIZABLE|SDL_WINDOW_ALLOW_HIGHDPI);
    if (!window) return error();
    SDL_SetWindowMinimumSize(window,pm::ui::NativeWorkspace::minimumWidth,pm::ui::NativeWorkspace::minimumHeight);
    Panel p;
    p.nativeWorkspace=true;
    pm::ui::SdlWorkspace workspace{makeWorkspace()};
    auto& native=workspace.native;
#ifdef SEMILLA_PORTABLE_UI
    pm::ui::NativeSoftwareBrush composed;
#endif
#ifdef SEMILLA_PORTABLE_UI
    Portable output;
#endif
    p.studioPanel.standalone=true;
    auto write=[&](int i,float value) {
        if(p.studioPanel.modelChange(i,value)){
            SDL_LockAudioDevice(device);
            audio->engine.studio.options.set(i-p.studioPanel.options.base,value);audio->controls[i]=value;
            SDL_UnlockAudioDevice(device);
            p.cameraChanged();p.dirty=true;return;
        }
        if(studioId(i)){
            p.studioPanel.values.set(i-studioStart,value);p.cameraChanged();audio->controls[i]=p.studioPanel.values.get(i-studioStart);
            p.dirty=true;return;
        }
        p.feedback(i,value);
        audio->controls[i]=p.get(i);
    };
    pm::play::LocalExecution<Executions,motion::first,motion::Friction+1> layout;
    if(!test){
        char* folder=SDL_GetPrefPath("Pulso","Semilla");
        layout.load(folder,write,motion::clean);
        SDL_free(folder);
    }
    SDL_PauseAudioDevice(device,0);
    Uint32 start=SDL_GetTicks();
    if (test) audio->play(p.letter('q',true));
    bool running=true;
    while (running) {
        SDL_Surface* screen=SDL_GetWindowSurface(window);
        if (!screen) return error();
        Canvas canvas{screen->w,screen->h};
        SDL_Event e;
        if(p.studioPanel.inspecting()||(p.studioPanel.expanded&&p.studioPanel.open&&p.studioPanel.sectionIndex==3)){
            SDL_LockAudioDevice(device);
            for(int j=pm::model::fields;j<pm::model::count;++j)
                p.studioPanel.options.v[j]=audio->engine.studio.options.v[j];
            SDL_UnlockAudioDevice(device);
            p.studioPanel.phase=.005*SDL_GetTicks();p.dirty=true;
        }
        while (SDL_PollEvent(&e)) {
            pm::ui::DialModifiers modifiers(e.type==SDL_MOUSEBUTTONDOWN&&e.button.button==SDL_BUTTON_LEFT&&(SDL_GetModState()&KMOD_SHIFT));
            if(e.type==SDL_DROPFILE){
                audio->engine.studio.measured.load(e.drop.file,48000);
                SDL_free(e.drop.file);continue;
            }
            if(workspace.route(window,e,p,configureWorkspace,write,
                [](bool){},[&](int id){if(id>=0&&id<8)p.selected=id/4;},p.dirty))continue;
            if(e.type==SDL_WINDOWEVENT&&e.window.event==SDL_WINDOWEVENT_FOCUS_LOST)p.studioPanel.blur();
            if(e.type==SDL_KEYDOWN&&!p.input.active()&&p.stripVisible()&&
               !(e.key.keysym.mod&(KMOD_CTRL|KMOD_ALT|KMOD_GUI))&&
               p.studioPanel.key(p.pose,p.pose.threeD,e.key.keysym.sym==SDLK_HOME,
                    pm::ui::editorKey(e.key.keysym.sym,SDLK_KP_0,SDLK_KP_1,SDLK_KP_ENTER,SDLK_KP_PERIOD,SDLK_KP_MINUS),write)){
                p.cameraChanged();
            }else if((e.type==SDL_MOUSEBUTTONDOWN||e.type==SDL_MOUSEBUTTONUP)&&
                     p.studioPanel.mouse(p.micStrip(),p.stripVisible(),p.pose.threeD,
                         e.button.x,e.button.y,e.type==SDL_MOUSEBUTTONDOWN,e.button.button==SDL_BUTTON_MIDDLE,
                         SDL_GetModState()&KMOD_SHIFT,SDL_GetModState()&KMOD_CTRL,write)){
                if(e.type==SDL_MOUSEBUTTONDOWN)p.input.cancel();
                p.dirty=true;
            }else if(e.type==SDL_MOUSEMOTION&&p.studioPanel.move(p.pose,e.motion.x,e.motion.y,write)){
                p.cameraChanged();
            }else switch (e.type) {
            case SDL_QUIT: running=false; break;
            case SDL_WINDOWEVENT:
                if (e.window.event==SDL_WINDOWEVENT_FOCUS_LOST) p.blur([&](int n){audio->play(n);});
                p.dirty=true;
                break;
            case SDL_KEYDOWN: case SDL_KEYUP:
                if((p.input.active()||p.keyEditor.open())&&e.type==SDL_KEYDOWN){
                    p.type(pm::ui::editorKey(e.key.keysym.sym,SDLK_KP_0,SDLK_KP_1,SDLK_KP_ENTER,SDLK_KP_PERIOD,SDLK_KP_MINUS),write);
                    break;
                }
                if (!e.key.repeat && (e.type==SDL_KEYUP || !(e.key.keysym.mod&(KMOD_CTRL|KMOD_ALT|KMOD_GUI))))
                    audio->play(p.letter(e.key.keysym.sym,e.type==SDL_KEYDOWN));
                break;
            case SDL_MOUSEBUTTONDOWN:
                if((SDL_GetModState()&KMOD_CTRL)&&pm::ui::Piano::area.contains(e.button.x,e.button.y)){p.keyEditor.choose(p.noteAt(e.button.x,e.button.y),p.selected);p.dirty=true;break;}
                audio->play(p.down(e.button.x,e.button.y,e.button.button==SDL_BUTTON_RIGHT,write));
                break;
            case SDL_MOUSEBUTTONUP: audio->play(p.up(e.button.x,e.button.y));if(p.tapRelease>=0){audio->play(keyOff+p.tapRelease);p.tapRelease=-1;}break;
            case SDL_MOUSEMOTION: p.move(e.motion.x,e.motion.y,write); break;
            case SDL_MOUSEWHEEL: {
                int mx,my;
                mx=workspace.wheelX;my=workspace.wheelY;
                if(!p.keyEditor.scroll(mx,my,e.wheel.x+e.wheel.y,SDL_GetModState()&KMOD_CTRL,SDL_GetModState()&KMOD_SHIFT,p.book()))p.wheel(mx,my,e.wheel.x+e.wheel.y);
                break;
            }
            }
        }
        if(p.keyEditor.audition){p.keyEditor.audition=false;p.keyEditor.ensure(p.book());motion::Audition a;a.part=p.keyEditor.draft.part;a.recipe=p.keyEditor.draft.recipe;audio->engine.drafts.push(a);}
        audio->play(p.hold(Clock::now()));
        for (unsigned i=0; i<2; ++i) {
            p.feedback(HitA+i,audio->hits[i].load());
            p.feedback(TraceA+i,audio->traces[i].load());
            p.feedback(motion::DurationA+i,audio->controls[motion::DurationA+i].load());
            p.feedback(motion::PositionA+i,audio->controls[motion::PositionA+i].load());
            p.feedback(motion::NoteA+i,audio->controls[motion::NoteA+i].load());
        }
        if (p.dirty) {
            screen=SDL_GetWindowSurface(window);
            if (!screen) return error();
            canvas={screen->w,screen->h};
            configureWorkspace(native,p,canvas);
            populateWorkspace(native,p);
#ifdef SEMILLA_PORTABLE_UI
            if (canvas.w<2 || canvas.h<2) { SDL_Delay(15); continue; }
            Draw(output,p,native.visible?native.rasterView<Canvas>():canvas);
            if(native.visible)composed.compose(native,output,p.input);
            SDL_FillRect(screen,nullptr,SDL_MapRGB(screen->format,16,27,32));
            if (SDL_MUSTLOCK(screen) && SDL_LockSurface(screen)<0) return error();
            auto* dest=static_cast<Uint8*>(screen->pixels)+(native.visible?0:canvas.y())*screen->pitch+
                       (native.visible?0:canvas.x())*screen->format->BytesPerPixel;
            auto& frame=native.visible?composed.screen:output.screen;
            int result=SDL_ConvertPixels(frame.w,frame.h,SDL_PIXELFORMAT_RGB888,frame.data.data(),
                                         frame.w*4,screen->format->format,dest,screen->pitch);
            if (SDL_MUSTLOCK(screen)) SDL_UnlockSurface(screen);
            if (result<0) return error();
#else
            auto* surface=cairo_image_surface_create(CAIRO_FORMAT_RGB24,canvas.w,canvas.h);
            auto* c=cairo_create(surface);
            pm::ui::paintNativeCairo(c,native,p.input,[&](cairo_t* target,Canvas view){Draw(target,p,view);});
            cairo_destroy(c);
            cairo_surface_flush(surface);
            if (SDL_MUSTLOCK(screen)) SDL_LockSurface(screen);
            SDL_ConvertPixels(canvas.w,canvas.h,SDL_PIXELFORMAT_RGB888,cairo_image_surface_get_data(surface),
                              cairo_image_surface_get_stride(surface),screen->format->format,screen->pixels,screen->pitch);
            if (SDL_MUSTLOCK(screen)) SDL_UnlockSurface(screen);
            cairo_surface_destroy(surface);
#endif
            SDL_UpdateWindowSurface(window);
        }
        if (test && SDL_GetTicks()-start>300) running=false;
        SDL_Delay(15);
    }
    SDL_CloseAudioDevice(device);
    if(!layout.save([&](int i){return p.get(i);},motion::clean))SDL_Log("Could not save execution profiles");
    SDL_DestroyWindow(window);
    SDL_Quit();
    if(test&&(!workspace.native.visible||!workspace.native.browsing()||workspace.native.filtered.empty())){
        SDL_Log("Native workspace did not render its control catalog");
        return 5;
    }
    return test && !audio->hits[0].load() ? 1 : 0;
}
