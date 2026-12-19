// SPDX-License-Identifier: MIT
#pragma once
#include "vendor/pulso/common/include/pm/ui/studio.hpp"
#include "Scene.hpp"
#include "Controls.hpp"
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
constexpr Dial control(int i,bool depth=false){
    int cell=i;
    int x=cell<8?767+93*(cell%4):716+110*(cell%4);
    int y=77+(cell/4)*108;
    if(depthId(i)>=0)return pm::ui::concentric(x,y+61,cell<8?92:108,depth);
    return {{x-22,y+39,44,44},{x-44,y+83,88,21},{x-31,y+19,62,19}};
}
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
class Panel:public pm::ui::PairPiano {
    bool held[128]{},releaseKey[128]{};
    int initialY=0, initialX=0;
    pm::ui::Turn turn;
    int pressed=-1, padRoll=-1;
    Clock::time_point pianoStart{};
    float startYaw=0,startPitch=0;
    bool rotating=false;
    void rebuild() { auto m=studioPanel.pair();
        studioPanel.place(pose,0,m.angle,m.distance,int(m.type),{16,8,6},10,50);
        scene.update(pose);dirty=true; }
public:
    pm::ui::StudioPanel studioPanel{total,viewport,true,.6f,1.8f};
    bool stripVisible()const{return menu<0&&!keyEditor.open();}
    pm::ui::MicStrip micStrip()const{
        return studioPanel.pair();
    }
    void cameraChanged(){rebuild();}

    Scene scene;
    Patch values=defaults;
    int quick(int j) const{
        const int controls[]={Travel,Hardness,Grip};
        return controls[j-1];
    }
    pm::ui::KeyEditor keyEditor;
    pm::play::Book book()const{return Executions::book(depths,2);}
    float depths[total]{};
    int depthCC(int id)const{
        return Depths::depth(id)?int(depths[Depths::map(id)])-1:controller(routes,id);
    }
    Routes routes{};
    pm::ui::Entry input;
    float get(int i)const{return i>=depthStart?depths[i]:i>=mapStart?float(routes[i-mapStart]):values[i];}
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
        if(keyEditor.type(key,input,book(),write)){dirty=true;return;}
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
            Depths::clear(depths,cc,write);
            if(cc>=0)for(int j=0;j<ModelA;++j)if(j!=i&&routes[j]==cc+1)write(mapStart+j,0);
            write(Depths::depth(i)?Depths::map(i):mapStart+i,cc+1);
        });
    }
    art::Pose pose;
    Flash flashes[2];
    int drag=-1, hover=-1,menu=-1,choice=-1;
    bool dirty=true;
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
        if(i>=depthStart){depths[i]=v;dirty=true;return;}
        if(i>=mapStart){
            if(routes[i-mapStart]==int(v))return;
            routes[i-mapStart]=int(v);
        }else if (i<count) {
            if (values[i]==v) return;
            values[i]=v;
            if (i==ModelA || i==ModelB) updatePose();
        } else {
            Flash& f=flashes[i-count];
            if (f.data==unsigned(v)) return;
            f={unsigned(v),Clock::now()};
            if(v){selected=int(i)-count;stroke[selected]=f.key();}
        }
        dirty=true;
    }
    bool sustained(int note)const{
        auto r=book().route(note);
        return r.assigned()?book().read(r)[pm::play::Gesture]==Roll:!r.silent()&&isRoll(note);
    }
    int letter(unsigned key,bool press) {
        if (key>=128) return -1;
        key=unsigned(std::tolower(int(key)));
        if(menu>=0 && (key==27 || key==' ')) {menu=-1;dirty=true;}
        if(held[key]==press) return -1;
        held[key]=press;
        if(key==' ') return press?uiStop:-1;
        for(int i=0;i<16;++i) if(unsigned(keys[i])==key) {
            int n=first+i;
            // The layout may change while the physical key is held.
            if(press){releaseKey[key]=sustained(n);return n;}
            return releaseKey[key]?keyOff+n:-1;
        }
        return -1;
    }
    template<class Send>
    void blur(Send send) {
        for(int i=0;i<16;i++)if(held[int(keys[i])]&&releaseKey[int(keys[i])])send(keyOff+first+i);
        if(padRoll>=0)send(keyOff+padRoll);
        for(bool& k:held) k=false;
        input.cancel();
        keyEditor.drag=-1;cancelPiano();drag=pressed=padRoll=menu=hover=-1;
        rotating=false;dirty=true;
    }
    int surface(int x,int y) const {
        for (int i=0; i<16; ++i) if (pad(i).contains(x,y)) return i;
        return scene.pick(x,y,pose.threeD);
    }
    template<class Write>
    void move(int x,int y, Write write) {
        if(keyEditor.move(x,y,book(),write)){dirty=true;return;}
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
        } else if (drag==-2) {
            stroke[selected]=int(std::lround(turn.value(y,0,strokes-1)));
            dirty=true;
        } else if (drag>=0) {
            if(Depths::depth(drag)){write(drag,turn.value(y,0,100));return;}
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
        if(menu<0){
            if(int midi=keyboard().configAt(x,y);midi>=0){
                keyEditor.choose(midi,action(midi)<0?selected:action(midi)/strokes);

                return -1;
            }
            if(keyEditor.down(x,y,right,input,book(),write))return -1;
        }
        if(panic.contains(x,y)){menu=-1;return uiStop;}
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
        if(gestureDial().contains(x,y)){
            if(right)stroke[selected]=0;
            else{drag=-2;turn={y,float(stroke[selected])};}
            return -1;
        }
        for(int j=1;j<4;++j){
            int i=quick(j),var=depthId(i);
            if(var<0)continue;
            if(playPress(x,y,right,input,turn,drag,j,i,get(i),defaults[i],units(i),var,get(var),write))return -1;
        }
        for(int i=0;i<ModelA;++i){

            int var=depthId(i);
            if(var>=0){
                auto outer=control(i,true);
                if(outer.contains(x,y)){
                    if(!outer.start(input,var,x,y,{"%"})){
                        if(right)write(var,0);
                        else {drag=var;turn={y,get(var)};}
                    }
                    return -1;
                }
            }
            auto r=control(i);
            if(!r.contains(x,y))continue;
            if(i<8)selected=i/4;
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
        int n=pm::ui::dockName.contains(x,y)?padIndex():surface(x,y);
        if (n<0) return -1;
        if (right && !pad(n).contains(x,y)) n=(n/strokes)*strokes+Catch;
        if(sustained(first+n)) padRoll=first+n;
        return first+n;
    }
    int hold(Clock::time_point now) {
        if(!scrolling && sustained(pianoNote) && padRoll<0 &&
           now-pianoStart>std::chrono::milliseconds(105)) {
            padRoll=pianoNote;
            pianoNote=-1;
            return padRoll;
        }
        return -1;
    }
    int up(int x,int y) {
        keyEditor.drag=-1;
        int note=endPiano(x,y);
        if (rotating && pressed>=0 && std::abs(x-initialX)+std::abs(y-initialY)<=4)
            note=first+pressed;
        drag=pressed=-1; rotating=false; dirty=true;
        if(padRoll>=0) {note=keyOff+padRoll;padRoll=-1;return note;}
        // For a drag-scroll keyboard the down gesture is deliberately silent.
        if(book().route(note).assigned()){
            if(sustained(note))return -1; // A roll starts after the hold threshold.
            return note;
        }
        // A tapped roll key plays a pair. Keys, pads and MIDI support holds.
        if(isRoll(note)) note=note-Roll+Double;
        return note==stop || action(note)>=0 || book().route(note).assigned() ? note : -1;
    }
};
} // namespace semilla
