// SPDX-License-Identifier: MIT
#pragma once
#include "Scene.hpp"
#include "Controls.hpp"
#include <chrono>
#include <cctype>

namespace semilla {
using Canvas=pm::ui::Canvas<1040,720>;

using pm::ui::Track;
using Clock=std::chrono::steady_clock;


constexpr Rect panic{874,18,146,36}, keyboard{20,645,1000,59};
constexpr Rect kit(int i) { return {282+97*i,18,91,36}; }
constexpr Rect control(int i) {
    return i<8 ? Rect{36+(i/4)*814,171+(i%4)*55,154,46} :
                 Rect{20+125*(i-8),415,125,111};
}
constexpr Rect pad(int n) { return {127+n%8*112,544+n/8*44,107,38}; }
constexpr Rect profileBox(int d) {return {28+d*814,121,170,36};}
constexpr Rect menuItem(int i) {return {249+(i/8)*276,121+(i%8)*34,268,30};}
constexpr int keyOff=128;
constexpr bool isRoll(int n) {return n>=first && n<first+16 && (n-first)%8==Roll;}
constexpr bool black(int note) {
    constexpr int mask=0b010101001010;
    return (mask>>(note%12))&1;
}
constexpr int keyWidth=34;
constexpr Rect pianoKey(int note, int shift) {
    int left=keyboard.x+shift;
    for (int j=0; j<note; ++j) if (!black(j)) left+=keyWidth;
    return black(note) ? Rect{left-12,keyboard.y,24,33} : Rect{left,keyboard.y,keyWidth-1,keyboard.h};
}
struct Flash {
    unsigned data=0;
    Clock::time_point start{};
    int stroke() const { return data&7; }
    int key() const { return data&(1<<18)?int(Roll):stroke(); }
    double span() const { return ((data>>10)&255)*.001; }
    double velocity() const { return ((data>>3)&127)/127.; }
    double intensity(Clock::time_point now, double duration=.32) const {
        return data ? std::max(0.,1-std::chrono::duration<double>(now-start).count()/duration) : 0;
    }
};
class Panel {
    bool held[128]{};
    int initialY=0, initialX=0, initialShift=0, pianoNote=-1;
    double initialValue=0;
    int pressed=-1, padRoll=-1;
    Clock::time_point pianoStart{};
    float startYaw=0,startPitch=0;
    bool rotating=false;
    void rebuild() { scene.update(pose); dirty=true; }
public:
    Scene scene;
    Patch values=defaults;
    art::Pose pose;
    Flash flashes[2];
    int drag=-1, shift=-15*keyWidth, hover=-1,menu=-1,choice=-1;
    bool dirty=true, scrolling=false;
    bool movingCamera() const { return rotating; }
    void updatePose() {
        for(int d=0;d<2;++d) appearance(pose.hands[d],int(values[ModelA+d]),d);
        rebuild();
    }
    Panel() { updatePose(); }
    bool animate(Clock::time_point now) {
        if (!pose.threeD) return false;
        bool moved=false;
        for (int d=0;d<2;d++) {
            auto& f=flashes[d];
            auto& h=pose.hands[d];
            float age=f.data?std::chrono::duration<float>(now-f.start).count():10;
            if(!pose.motion || f.stroke()==Catch || age>3*(.045+f.span())) age=10;
            if(age==h.age && h.gesture==f.stroke()) continue;
            h.age=age; h.gesture=f.stroke(); h.strength=float(f.velocity()); h.span=float(f.span());
            moved=true;
        }
        if (moved) rebuild();
        return moved;
    }
    bool wheel(int x,int y,double steps) {
        if(menu>=0) return true;
        if (keyboard.contains(x,y)) scroll(shift+int(keyWidth*steps));
        else if (pose.threeD && viewport.contains(x,y)) {
            pose.zoom=std::clamp(pose.zoom+float(.095*steps),.6f,1.8f);
            rebuild();
        } else return false;
        return true;
    }
    void feedback(unsigned i,float v) {
        if (i>=total) return;
        v=clean(i,v);
        if (i<count) {
            if (values[i]==v) return;
            values[i]=v;
            if (i==ModelA || i==ModelB) updatePose();
        } else {
            Flash& f=flashes[i-count];
            if (f.data==unsigned(v)) return;
            f={unsigned(v),Clock::now()};
        }
        dirty=true;
    }
    int letter(unsigned key,bool press) {
        if (key>=128) return -1;
        key=unsigned(std::tolower(int(key)));
        if(menu>=0 && (key==27 || key==' ')) {menu=-1;dirty=true;}
        if(held[key]==press) return -1;
        held[key]=press;
        if(key==' ') return press?stop:-1;
        for(int i=0;i<16;++i) if(unsigned(keys[i])==key) {
            int n=first+i;
            return press?n:(isRoll(n)?keyOff+n:-1);
        }
        return -1;
    }
    template<class Send>
    void blur(Send send) {
        for(int i:{int(Roll),int(strokes+Roll)}) if(held[int(keys[i])] || padRoll==first+i) send(keyOff+first+i);
        for(bool& k:held) k=false;
        drag=pianoNote=pressed=padRoll=menu=hover=-1;
        rotating=scrolling=false;dirty=true;
    }
    int surface(int x,int y) const {
        for (int i=0; i<16; ++i) if (pad(i).contains(x,y)) return i;
        return scene.pick(x,y,pose.threeD);
    }
    int noteAt(int x,int y) const {
        if (!keyboard.contains(x,y)) return -1;
        for (bool dark : {true,false}) {
            int left=keyboard.x+shift;
            for (int n=0; n<128; ++n) {
                if (black(n)==dark && (dark ? Rect{left-12,keyboard.y,24,33}
                        : Rect{left,keyboard.y,keyWidth,keyboard.h}).contains(x,y)) return n;
                if (!black(n)) left+=keyWidth;
            }
        }
        return -1;
    }
    void scroll(int s) {
        shift=std::clamp(s,keyboard.w-75*keyWidth,0);
        dirty=true;
    }
    template<class Write>
    void move(int x,int y, Write write) {
        if(menu>=0) {
            int k=-1;
            for(int i=0;i<int(std::size(profiles));++i) if(menuItem(i).contains(x,y)) k=i;
            if(k!=choice) {choice=k; dirty=true;}
        } else if (rotating) {
            if (pressed<0 || std::abs(x-initialX)+std::abs(y-initialY)>4) {
                pressed=-1;
                pose.yaw=std::remainder(startYaw+.009f*(x-initialX),6.2831853f);
                pose.pitch=std::clamp(startPitch+.006f*(y-initialY),-.81f,1.06f);
                rebuild();
            }
        } else if (drag>=0) {
            auto s=specs[drag];
            auto r=control(drag);
            double v=drag<8 ? Track{r.x,r.x+r.w-1}.fraction(x) :
                std::clamp(initialValue+(initialY-y)*.006,0.,1.);
            write(drag,float(s.lo+(s.hi-s.lo)*v));
        } else if (pianoNote>=0) {
            if (scrolling || std::abs(x-initialX)>4) {
                scrolling=true;
                scroll(initialShift+x-initialX);
            }
        } else {
            int n=surface(x,y);
            if (keyboard.contains(x,y)) n=action(noteAt(x,y));
            if (n!=hover) { hover=n; dirty=true; }
        }
    }
    template<class Write>
    int down(int x,int y,bool right, Write write) {
        dirty=true;
        if (panic.contains(x,y)) {menu=-1;return stop;}
        if(menu>=0) {
            for(int i=0;i<int(std::size(profiles));++i)
                if(menuItem(i).contains(x,y)) write(ModelA+menu,float(i));
            menu=choice=-1;return -1;
        }
        for(int d=0;d<2;++d) if(profileBox(d).contains(x,y)) {
            menu=d; hover=choice=-1;return -1;
        }
        for (int i=0;i<int(std::size(views));++i) {
            if (i && !pose.threeD) break;
            if (!views[i].contains(x,y)) continue;
            switch(i) {
            case 0: pose.threeD=!pose.threeD; break;
            case 1: pose.motion=!pose.motion; break;
            case 2: pose.zoom=std::max(.6f,pose.zoom-.1f); break;
            case 3: pose.zoom=std::min(1.8f,pose.zoom+.1f); break;
            case 4: pose.resetView(); break;
            }
            hover=-1;
            rebuild();
            return -1;
        }
        if (pose.threeD && viewport.contains(x,y)) {
            rotating=true;
            initialX=x; initialY=y;
            startYaw=pose.yaw; startPitch=pose.pitch;
            pressed=surface(x,y);
            if (right && pressed>=0) pressed=pressed/strokes*strokes+Catch;
            return -1;
        }
        for (int i=0; i<int(std::size(kits)); ++i) if (kit(i).contains(x,y)) {
            auto k=kits[i];
            write(ModelA,k.left); write(ModelB,k.right);
            write(Travel,k.travel); write(Hardness,k.hardness); write(Bounce,k.bounce);
            for(int j:{PitchA,FillA,PitchB,FillB}) write(j,defaults[j]);
            return -1;
        }
        for (int i=0; i<ModelA; ++i) if (control(i).contains(x,y)) {
            if (right) { write(i,defaults[i]); return -1; }
            drag=i;
            initialY=y;
            initialValue=(values[i]-specs[i].lo)/(specs[i].hi-specs[i].lo);
            move(x,y,write);
            return -1;
        }
        pianoNote=noteAt(x,y);
        if (pianoNote>=0) {
            pianoStart=Clock::now();
            initialShift=shift; initialX=x; scrolling=false;
            return -1;
        }
        int n=surface(x,y);
        if (n<0) return -1;
        if (right && !pad(n).contains(x,y)) n=(n/strokes)*strokes+Catch;
        if(n%8==Roll) padRoll=first+n;
        return first+n;
    }
    int hold(Clock::time_point now) {
        if(!scrolling && isRoll(pianoNote) && padRoll<0 &&
           now-pianoStart>std::chrono::milliseconds(105)) {
            padRoll=pianoNote;
            pianoNote=-1;
            return padRoll;
        }
        return -1;
    }
    int up(int x,int y) {
        int note=(!scrolling && pianoNote==noteAt(x,y)) ? pianoNote : -1;
        if (rotating && pressed>=0 && std::abs(x-initialX)+std::abs(y-initialY)<=4)
            note=first+pressed;
        drag=pianoNote=pressed=-1; rotating=scrolling=false; dirty=true;
        if(padRoll>=0) {note=keyOff+padRoll;padRoll=-1;return note;}
        // For a drag-scroll keyboard the down gesture is deliberately silent.
        // A tapped roll key plays a pair. Keys, pads and MIDI support holds.
        if(isRoll(note)) note=note-Roll+Double;
        return note==stop || action(note)>=0 ? note : -1;
    }
};
} // namespace semilla
