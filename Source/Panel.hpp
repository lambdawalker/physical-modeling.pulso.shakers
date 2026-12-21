// SPDX-License-Identifier: MIT
#pragma once
#include "vendor/pulso/common/include/pm/ui/studio.hpp"
#include "Scene.hpp"
#include "Controls.hpp"
#include "Inertia.hpp"
#include "Execution.hpp"
#include <pm/ui/execution_editor.hpp>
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
constexpr Rect editExecution{199,88,196,29};
constexpr Rect motionButton{680,414,310,32};
constexpr Dial control(int i,bool depth=false,bool inertia=false){
    bool brake=i==BrakeA||i==BrakeB;
    bool compact=brake||(inertia&&i<8);
    int x=compact?759+76*(brake?4:i%4):i<8?767+93*(i%4):716+110*(i%4);
    int y=77+(brake?i-BrakeA:i/4)*108;
    if(depthId(i)>=0)return pm::ui::concentric(x,y+61,compact?72:i<8?92:108,depth);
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
// A slowed, visual replay driven by the last resolved note. Reconstruct
// the bed using the same flight integrator, independent of the next knobs.
struct Preview {
    double alpha=0,swing=0;
    GrainMotion grains;
    std::array<double,48> tail{};
    void sample(const Flash& f,unsigned path,Clock::time_point now,double duration,double friction,int model){
        alpha=swing=0;
        if(!path || !f.data)return;
        double age=std::chrono::duration<double>(now-f.start).count();
        const double window=std::max(.56,(duration*.001+.17)*4);
        if(age<0 || age>=window)return;
        const auto trace=MotionTrace::decode(path);
        auto stroke=HandPath::trajectory(f.stroke()==Pull,trace.travel,duration,trace.brake,f.velocity());
        grains.reset();
        grains.start(stroke,trace.fill,trace.bounce,std::clamp(friction*.01+(profiles[model].shape==Shape::Cabasa?.2:0),0.,1.),std::clamp(profiles[model].widthMs/60.,.4,2.2));
        int step=int(age*500); // Four times slower than the audio.
        for(int j=0;j<=step && grains.active();++j){
            if(j==std::max(0,step-12))
                for(int k=0;k<grains.count();++k)tail[k]=grains.location(k);
            if(j!=step)grains.step([](int,double,bool){});
        }
        alpha=std::min(1.,(window-age)/.22);
        swing=.65*std::abs(grains.travel())*alpha;
    }
};
class Panel:public pm::ui::PairPiano {
    bool held[128]{},releaseKey[128]{};
    int initialY=0, initialX=0;
    pm::ui::Turn turn;
    int pressed=-1, padRoll=-1, pianoHold=-1;
    Clock::time_point pianoStart{};
    float startYaw=0,startPitch=0;
    bool rotating=false;
    void rebuild() { auto m=studioPanel.pair();
        studioPanel.place(pose,0,m.angle,m.distance,int(m.type),{16,8,6},10,50);
        scene.update(pose);dirty=true; }
public:
    pm::ui::StudioPanel studioPanel{studioStart,viewport,true,.6f,1.8f,pm::model::grain,total};
    bool stripVisible()const{return menu<0&&!keyEditor.open();}
    pm::ui::MicStrip micStrip()const{
        return studioPanel.pair();
    }
    void cameraChanged(){rebuild();}

    Scene scene;
    Patch values=defaults;
    int quick(int j) const{
        const int controls[]={Hardness,Bounce,FillA+4*selected};
        return controls[j-1];
    }
    bool keyLit(int n)const{
        auto now=Clock::now();for(int d=0;d<2;++d)if(get(motion::NoteA+d)==n+1&&flashes[d].intensity(now)>0)return true;
        return false;
    }
    void keyName(int n,char* name)const{
        auto r=book().route(n);if(r.assigned())book().name(r,name);
        else std::snprintf(name,25,"%s",r.silent()?"Silent":"Unassigned");
    }
    pm::ui::PianoLabel pianoLabel(int n)const{
        int k=action(n);auto r=book().route(n);char key=k>=0&&n==first+k?char(std::toupper(keys[k])):0;
        if(n==stop&&!r.assigned())return {n,'!',"X"};
        return {n,key,nullptr,false,!r.assigned(),keyLit(n),r.assigned()&&r.part==selected,r.assigned()?r.part:-1};
    }
    pm::ui::ExecutionEditor<motion::Book,motion::Draft> keyEditor;
    std::array<float,motion::storageEnd-motion::first> canonical{};
    motion::Book book()const{return motion::book(depths,canonical.data());}
    float depths[total]{};
    int assignedCC(int id)const{
        if(isDepth(id))return int(depths[depthMap(id)])-1;
        int cc=controller(routes,id);
        for(int j=Depths::first;j<Depths::route;++j)if(!retired(j)&&depths[Depths::map(j)]==cc+1)return -1;
        return cc;
    }
    Routes routes{};
    pm::ui::Entry input;
    float get(int i)const{
        if(i>=motion::first&&i<motion::storageEnd)return canonical[i-motion::first];
        if(i<0||i>=total)return 0;
        if(executionId(i)||depthField(i))return depths[i];
        return routeId(i)?float(routes[dialFor(i)]):values[i];
    }
    bool enabled(int i)const{return !retired(i);}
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
        input.key(key,[&](int i,float v){write(i,i>=motion::first?motion::clean(i,v):clean(i,v));},[&](int i,int cc){
            Depths::clear(depths,cc,write);
            BrakeDepths::clear(depths,cc,write);
            if(cc>=0)for(int j:dials)if(j!=i&&routes[j]==cc+1)write(routeFor(j),0);
            write(isDepth(i)?depthMap(i):routeFor(i),cc+1);
        });
    }
    art::Pose pose;
    Flash flashes[2];
    Preview previews[2];
    int drag=-1, hover=-1,menu=-1,choice=-1,tapRelease=-1;
    bool dirty=true;
    bool movingCamera() const { return rotating; }
    void updatePose() {
        for(int d=0;d<2;++d) appearance(pose.hands[d],int(values[ModelA+d]),d);
        rebuild();
    }
    Panel() {studioPanel.options.instrumentOwned=true;canonical[motion::Friction-motion::first]=40; updatePose(); }
    bool animate(Clock::time_point now) {
        bool moved=false;
        for (int d=0;d<2;d++) {
            auto& f=flashes[d];
            auto& h=pose.hands[d];
            auto& preview=previews[d];
            preview.sample(f,pose.motion?unsigned(values[TraceA+d]):0,now,get(motion::DurationA+d),get(motion::Friction),int(values[ModelA+d]));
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
        if(i>=motion::first&&i<motion::storageEnd){canonical[i-motion::first]=motion::clean(i,v);dirty=true;return;}
        if (i>=total||studioId(i)) return;
        v=clean(i,v);
        if(executionId(i)||depthField(i)){depths[i]=v;dirty=true;return;}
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
    bool sustained(int note)const{
        auto r=book().route(note);
        return r.assigned()?book().recipe(r.index,r.part)[motion::Repeat]==2:false;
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
        keyEditor.drag=-1;cancelPiano();drag=pressed=padRoll=pianoHold=menu=hover=-1;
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
            if(isDepth(drag)){write(drag,turn.value(y,0,100));return;}
            if(drag==motion::Friction){write(drag,turn.value(y,0,100));return;}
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
        if(keyEditor.open()){keyEditor.down(x,y,right,input,book(),write);return -1;}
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
        if(editExecution.contains(x,y)||motionButton.contains(x,y)){keyEditor.choose(first+padIndex(),selected);return -1;}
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
        if(control(Travel).contains(x,y)){
            auto dial=control(Travel);if(dial.start(input,motion::Friction,x,y,{"%"}))return -1;
            if(right)write(motion::Friction,40);else{drag=motion::Friction;turn={y,get(motion::Friction)};}return -1;
        }
        for(int i:dials){
            if(!enabled(i))continue;
            int var=depthId(i);
            if(var>=0){
                auto outer=control(i,true,false);
                if(outer.contains(x,y)){
                    if(!outer.start(input,var,x,y,{"%"})){
                        if(right)write(var,0);
                        else {drag=var;turn={y,get(var)};}
                    }
                    return -1;
                }
            }
            auto r=control(i,false,false);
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
            pianoStart=Clock::now();pianoHold=pianoNote;
            return -1;
        }
        int n=pm::ui::dockName.contains(x,y)?padIndex():surface(x,y);
        if (n<0) return -1;
        if (right && !pad(n).contains(x,y)) n=(n/strokes)*strokes+Catch;
        if(sustained(first+n)) padRoll=first+n;
        return first+n;
    }
    int hold(Clock::time_point now) {
        if(!scrolling&&pianoHold>=0&&now-pianoStart>std::chrono::milliseconds(600)){
            keyEditor.choose(pianoHold,selected);pianoNote=pianoHold=-1;dirty=true;
            int off=padRoll>=0?keyOff+padRoll:-1;padRoll=-1;return off;
        }
        if(!scrolling && sustained(pianoNote) && padRoll<0 &&
           now-pianoStart>std::chrono::milliseconds(105)) {
            padRoll=pianoNote;
            pianoNote=-1;
            return padRoll;
        }
        return -1;
    }
    int up(int x,int y) {
        pianoHold=-1;keyEditor.drag=-1;
        int note=endPiano(x,y);
        if (rotating && pressed>=0 && std::abs(x-initialX)+std::abs(y-initialY)<=4)
            note=first+pressed;
        drag=pressed=-1; rotating=false; dirty=true;
        if(padRoll>=0) {note=keyOff+padRoll;padRoll=-1;return note;}
        // For a drag-scroll keyboard the down gesture is deliberately silent.
        if(book().route(note).assigned()){
            if(sustained(note))tapRelease=note; // A tap releases after its initial motion.
            return note;
        }
        // A tapped roll key plays a pair. Keys, pads and MIDI support holds.
        if(isRoll(note)) note=note-Roll+Double;
        return note==stop || action(note)>=0 || book().route(note).assigned() ? note : -1;
    }
};
} // namespace semilla
