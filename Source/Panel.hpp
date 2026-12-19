// SPDX-License-Identifier: MIT
#pragma once
#include "Scene.hpp"
#include "Controls.hpp"
#include "Inertia.hpp"
#include <chrono>
#include <cctype>
#include <string_view>
#include <pm/ui/piano.hpp>

namespace semilla {
using Canvas=pm::ui::Canvas<1120,800>;

using pm::ui::Dial;
using Clock=std::chrono::steady_clock;


constexpr Rect panic{954,14,150,38};
constexpr Rect kit(int i){return {34+(i%3)*356,168+int(i/3)*94,340,80};}
constexpr pm::ui::Slots strip{{444,10,430,46},2,2};
constexpr Rect pad(int n){return {120+n%8*123,525+n/8*52,117,45};}
constexpr Rect method(int i){return {199+101*i,88,95,29};}
constexpr Dial control(int i,bool inertia=false){
    if(!inertia && i<8){
        int x=767+93*(i%4),y=77+i/4*108;
        return {{x-22,y+39,44,44},{x-44,y+83,88,21},{x-31,y+19,62,19}};
    }
    if(i<8||i==BrakeA||i==BrakeB) {
        int x=759+76*(i<8?i%4:4), y=77+108*(i<8?i/4:i-BrakeA);
        return {{x-22,y+39,44,44},{x-37,y+83,74,21},{x-31,y+19,62,19}};
    }
    // Travel and its depth share the same row without changing parameter IDs.
    if(i==Hardness)i=Variation;
    else if(i==Variation)i=Hardness;
    int row=i/4;
    int x=716+110*(i%4);
    int y=77+row*108;
    return {{x-22,y+39,44,44},{x-44,y+83,88,21},{x-31,y+19,62,19}};
}
constexpr Rect variationSwitch=pm::ui::toggleAt((control(Travel).knob.cx()+control(Variation).knob.cx())/2,
                                               control(Variation).knob.cy());
constexpr Rect profileBox(int d){return {30+304*d,125,294,34};}
constexpr Rect menuItem(int i){return {34+(i/8)*532,136+(i%8)*45,520,39};}
constexpr const char* codes[]={"CAB MI","CAB ST","CAB WD","CAX BK","CAX RT","EGG BR","EGG PK","GANZA",
                               "MAR BD","MAR LG","MAR MD","MAR MI","SAM DB","SHEK","ST AL","ST GR"};
static_assert(std::size(codes)==std::size(profiles));
constexpr int order[]={1,5,2,0,4,3};
inline pm::ui::Scale units(int i){
    return {specs[i].unit,i==PitchA||i==PitchB||i==Master?1:0};
}
constexpr int keyOff=128;
constexpr bool isRoll(int n) {return n>=first && n<first+16 && (n-first)%8==Roll;}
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
// A slowed, visual replay driven by the last resolved note. Reconstruct
// the bed using the same flight integrator, independent of the next knobs.
struct Preview {
    double alpha=0,swing=0;
    GrainMotion grains;
    std::array<double,48> tail{};
    void sample(const Flash& f,unsigned path,Clock::time_point now){
        alpha=swing=0;
        if(!path || f.key()>Pull || !f.data)return;
        double age=std::chrono::duration<double>(now-f.start).count();
        if(age<0 || age>=.56)return;
        const auto trace=MotionTrace::decode(path);
        auto stroke=HandPath::stroke(f.stroke()==Pull,f.velocity(),trace.travel,trace.brake);
        grains.reset();
        grains.start(stroke,trace.fill,trace.bounce);
        int step=int(age*500); // Four times slower than the audio.
        for(int j=0;j<=step && grains.active();++j){
            if(j==std::max(0,step-12))
                for(int k=0;k<grains.count();++k)tail[k]=grains.location(k);
            if(j!=step)grains.step([](int,double,bool){});
        }
        alpha=std::min(1.,(.56-age)/.22);
        swing=.65*std::abs(grains.travel())*alpha;
    }
};
class Panel:public pm::ui::PairPiano {
    bool held[128]{};
    int initialY=0, initialX=0;
    pm::ui::Turn turn;
    float recall=defaults[Variation];
    int pressed=-1, padRoll=-1;
    Clock::time_point pianoStart{};
    float startYaw=0,startPitch=0;
    bool rotating=false;
    void rebuild() { scene.update(pose); dirty=true; }
public:
    Scene scene;
    Patch values=defaults;
    Routes routes{};
    pm::ui::Entry input;
    float get(int i)const{return routeId(i)?float(routes[dialFor(i)]):values[i];}
    bool enabled(int i)const{
        return (i!=BrakeA && i!=BrakeB) || (values[Inertia] && rawhide(int(values[ModelA+i-BrakeA])));
    }
    int preset()const{
        for(int i=0;i<int(std::size(kits));++i)
            if(kits[i].left==values[ModelA]&&kits[i].right==values[ModelB])return i;
        return -1;
    }
    template<class Write>void load(int i,Write write){
        auto k=kits[i];
        write(ModelA,k.left);write(ModelB,k.right);
        write(Travel,k.travel);write(Hardness,k.hardness);write(Bounce,k.bounce);
        for(int j:{PitchA,FillA,PitchB,FillB})write(j,defaults[j]);
    }
    template<class Write>void type(unsigned key,Write write){
        dirty=true;
        // A roll rate is a musical division. Accept the label or its denominator.
        if(input.editing(Division,pm::ui::Entry::Value)){
            if((key==13||key==10)&&input.length){
                std::string_view value(input.text);
                if(value.starts_with("1/"))value.remove_prefix(2);
                constexpr std::string_view rates[]={"8","8T","16","16T","32"};
                for(int i=0;i<int(std::size(rates));++i)if(value==rates[i]){
                    write(Division,float(i));input.cancel();return;
                }
                input.invalid=true;return;
            }
            if(key=='/'||key=='t'||key=='T'||key==' '){
                input.invalid=false;
                if(key!=' '&&input.length<6){
                    input.text[input.length++]=key=='/'?'/':'T';
                    input.text[input.length]=0;
                }
                return;
            }
        }
        input.key(key,[&](int i,float v){write(i,clean(i,v));},[&](int i,int cc){
            if(cc>=0)for(int j:dials)if(j!=i&&routes[j]==cc+1)write(routeFor(j),0);
            write(routeFor(i),cc+1);
        });
    }
    art::Pose pose;
    Flash flashes[2];
    Preview previews[2];
    int drag=-1, hover=-1,menu=-1,choice=-1;
    bool dirty=true;
    bool movingCamera() const { return rotating; }
    void updatePose() {
        for(int d=0;d<2;++d) appearance(pose.hands[d],int(values[ModelA+d]),d);
        rebuild();
    }
    Panel() { updatePose(); }
    bool animate(Clock::time_point now) {
        bool moved=false;
        for (int d=0;d<2;d++) {
            auto& f=flashes[d];
            auto& h=pose.hands[d];
            auto& preview=previews[d];
            preview.sample(f,pose.motion?unsigned(values[TraceA+d]):0,now);
            if(!pose.threeD)continue;
            if(preview.alpha>0){
                h.age=0; h.span=float(f.span()); h.gesture=f.stroke();
                h.strength=float(preview.swing/std::sin(.8));
                moved=true;
                continue;
            }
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
        if (pm::ui::Piano::frame.contains(x,y)) {shift=keyboard().wheel(steps);dirty=true;}
        else if (pose.threeD && viewport.contains(x,y)) {
            pose.zoom=std::clamp(pose.zoom+float(.095*steps),.6f,1.8f);
            rebuild();
        } else return false;
        return true;
    }
    void feedback(unsigned i,float v) {
        if (i>=total) return;
        v=clean(i,v);
        if(routeId(i)){
            if(routes[dialFor(i)]==int(v))return;
            routes[dialFor(i)]=int(v);
        }else if (i!=HitA && i!=HitB) {
            if (values[i]==v) return;
            values[i]=v;
            if (i==ModelA || i==ModelB) {
                flashes[i-ModelA]={};
                values[TraceA+i-ModelA]=0;
                updatePose();
            }
            if(drag>=0 && !enabled(drag))drag=-1;
            if(input.active() && !enabled(input.id))input.cancel();
        } else {
            Flash& f=flashes[i-count];
            if (f.data==unsigned(v)) return;
            f={unsigned(v),Clock::now()};
            if(v){selected=int(i)-count;stroke[selected]=f.key();}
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
        input.cancel();
        cancelPiano();drag=pressed=padRoll=menu=hover=-1;
        rotating=false;dirty=true;
    }
    int surface(int x,int y) const {
        for (int i=0; i<16; ++i) if (pad(i).contains(x,y)) return i;
        return scene.pick(x,y,pose.threeD);
    }
    template<class Write>
    void move(int x,int y, Write write) {
        if(menu>=0) {
            int k=-1;
            if(menu==2){
                for(int i=0;i<int(std::size(kits));++i)if(kit(i).contains(x,y))k=i;
            }else for(int i=0;i<int(std::size(profiles));++i)if(menuItem(i).contains(x,y))k=i;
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
            write(drag,turn.value(y,s.lo,s.hi));
        } else if (movePiano(x)) {
            dirty=true;
        } else {
            int n=surface(x,y);
            if (pm::ui::Piano::area.contains(x,y)) n=action(noteAt(x,y));
            if (n!=hover) { hover=n; dirty=true; }
        }
    }
    template<class Write>
    int down(int x,int y,bool right, Write write) {
        dirty=true;
        input.cancel();
        if(panic.contains(x,y)){menu=-1;return stop;}
        if(menu>=0){
            if(menu==2){
                for(int i=0;i<int(std::size(kits));++i)if(kit(i).contains(x,y))load(order[i],write);
            }else for(int i=0;i<int(std::size(profiles));++i)
                if(menuItem(i).contains(x,y))write(ModelA+menu,float(i));
            menu=choice=-1;return -1;
        }
        if(pm::ui::profileName.contains(x,y)){menu=2;choice=-1;return -1;}
        if(pm::ui::profile.contains(x,y)){
            int n=int(std::find(order,order+6,preset())-order);
            int jump=x<pm::ui::profileName.x?5:1;
            load(order[n==6?(jump==1?0:5):(n+jump)%6],write);
            return -1;
        }
        for(int d=0;d<2;++d){
            if(strip.cell(d).contains(x,y)){select(d,first);return -1;}
            if(profileBox(d).contains(x,y)){selected=menu=d;hover=choice=-1;return -1;}
        }
        for(int i=0;i<2;++i)if(method(i).contains(x,y)){
            write(Inertia,float(i));return -1;
        }
        for (int i=0;i<int(std::size(views));++i) {
            if (i>1 && !pose.threeD) break;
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
        if(variationSwitch.contains(x,y)){
            if(values[Variation]>0){recall=values[Variation];write(Variation,0);}
            else write(Variation,recall);
            return -1;
        }
        for(int i:dials){
            if(!enabled(i))continue;
            auto r=control(i,values[Inertia]);
            if(!r.contains(x,y))continue;
            if(i<8)selected=i/4;
            if(i==BrakeA||i==BrakeB)selected=i-BrakeA;
            if(r.start(input,i,x,y,units(i)))return -1;
            if(right){write(i,defaults[i]);return -1;}
            drag=i;
            turn={y,values[i]};
            return -1;
        }
        if(stepStroke(x,y))return -1;
        if(beginPiano(x,y)){
            pianoStart=Clock::now();
            return -1;
        }
        int n=pm::ui::Piano::fire.contains(x,y)?padIndex():surface(x,y);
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
        int note=endPiano(x,y);
        if (rotating && pressed>=0 && std::abs(x-initialX)+std::abs(y-initialY)<=4)
            note=first+pressed;
        drag=pressed=-1; rotating=false; dirty=true;
        if(padRoll>=0) {note=keyOff+padRoll;padRoll=-1;return note;}
        // For a drag-scroll keyboard the down gesture is deliberately silent.
        // A tapped roll key plays a pair. Keys, pads and MIDI support holds.
        if(isRoll(note)) note=note-Roll+Double;
        return note==stop || action(note)>=0 ? note : -1;
    }
};
} // namespace semilla
