// SPDX-License-Identifier: MIT
#pragma once
#include "Controls.hpp"
#include "Inertia.hpp"
#include <pm/play/execution_model.hpp>
#include <string>

namespace semilla::motion {
// Existing host IDs, including the Common model bank, are never moved.
constexpr int first=total+pm::model::count;
enum Field { Direction,Travel,TravelVar,Duration,DurationVar,Brake,Grip,GripVar,
    Velocity,VelocityVar,Fixed,Repeat,Period,ReleaseOn,ReleaseTime,Fields };
using Spec=pm::execution::Spec;
inline constexpr const char* directions[]={"Forward","Return"};
inline constexpr const char* velocities[]={"From MIDI","Fixed"};
inline constexpr const char* repetitions[]={"Single","Return once","While held"};
inline constexpr Spec specs[]={
    {"Direction","",0,1,0,0,"direction",1,-1,directions,2},
    {"Travel","%",0,100,50,0,"travel",1,TravelVar},
    {"Travel variation","%",0,100,0,0},
    {"Duration","ms",10,400,42,0,"duration",1,DurationVar},
    {"Duration variation","%",0,100,0,0},
    {"Braking","%",0,100,50,0,"braking"},
    {"Grip","%",0,100,0,1,"grip",1,GripVar},
    {"Grip variation","%",0,100,0,1},
    {"Velocity","",1,127,108,2,"velocity",1,VelocityVar,nullptr,0,false,Fixed},
    {"Velocity variation","%",0,100,0,2},
    {"Velocity source","",0,1,0,2,"velocity-source",1,-1,velocities,2},
    {"Repetition","",0,2,0,3,"repetition",1,-1,repetitions,3},
    {"Repeat interval","ms",20,1000,125,3,"period"},
    {"Release grip","",0,1,1,1,"release",1,-1,nullptr,0,true},
    {"Grip release","ms",0,800,65,1,"release-time"}};
static_assert(std::size(specs)==Fields);
inline const char* choice(int f,int v){
    static constexpr const char* direction[]={"Forward","Return"},*velocity[]={"From MIDI","Fixed"},
        *repeat[]={"Single","Return once","While held"},*toggle[]={"Off","On"};
    if(f==Direction)return direction[std::clamp(v,0,1)];
    if(f==Fixed)return velocity[std::clamp(v,0,1)];
    if(f==Repeat)return repeat[std::clamp(v,0,2)];
    if(f==ReleaseOn)return toggle[std::clamp(v,0,1)];
    return nullptr;
}
constexpr int nameWords=8,words=Fields+nameWords,layoutWords=128+nameWords;
constexpr int layoutStart=1+16*words,size=layoutStart+8*layoutWords,end=first+size;
constexpr int Friction=end,DurationA=Friction+1,DurationB=Friction+2,PositionA=Friction+3,PositionB=Friction+4;
constexpr int NoteA=Friction+5,NoteB=Friction+6,storageEnd=Friction+7;
constexpr bool output(int i){return i>=DurationA&&i<storageEnd;}
constexpr int id(int p,int f){return first+1+p*words+f;}
constexpr int layoutId(int l,int f){return first+layoutStart+(l-5)*layoutWords+f;}
inline float clean(int i,float value){
    if(!std::isfinite(value))return 0;
    if(output(i))return value;
    if(i==Friction)return std::clamp(value,0.f,100.f);
    int j=i-first;
    if(j==0)return std::clamp(std::round(value),0.f,8.f);
    if(j<1||j>=size)return 0;
    if(j<layoutStart){int f=(j-1)%words;return std::clamp(std::round(value),0.f,f<Fields?float(specs[f].hi+1):16777215.f);}
    return std::clamp(std::round(value),0.f,(j-layoutStart)%layoutWords<128?33.f:16777215.f);
}
struct Recipe {
    double v[Fields]{};
    Recipe(){for(int f=0;f<Fields;++f)v[f]=specs[f].initial;}
    double operator[](int f)const{return v[f];}
    void set(int f,double x){if(f>=0&&f<Fields&&std::isfinite(x))v[f]=std::clamp(std::round(x),specs[f].lo,specs[f].hi);}
    bool enabled(int f)const{return f==Velocity?v[Fixed]!=0:f==Period?v[Repeat]!=0:f==ReleaseTime?v[ReleaseOn]!=0:true;}
    double grip(double ms)const{
        const double q=v[Grip]*.01;
        if(!v[ReleaseOn]||ms<v[Duration])return q;
        return q*(1-std::clamp(v[ReleaseTime]?(ms-v[Duration])/v[ReleaseTime]:1.,0.,1.));
    }
    void project(){} // Motion has no spatial impact surface.
    void sample(pm::dsp::Performance& rng){
        for(auto p:{std::pair{Travel,TravelVar},std::pair{Duration,DurationVar},std::pair{Grip,GripVar},std::pair{Velocity,VelocityVar}})
            set(p.first,rng.apply(v[p.first],specs[p.first].lo,specs[p.first].hi,v[p.second]));
    }
};
// Names select initial physical recipes only. The solver never receives one.
inline Recipe factory(int i){
    Recipe q;
    switch(i%8){
    case Pull:q.set(Direction,1);break;
    case Accent:q.set(Travel,75);q.set(Duration,24);q.set(Brake,85);break;
    case Sweep:q.set(Travel,95);q.set(Duration,130);q.set(Brake,12);break;
    case Double:q.set(Repeat,1);q.set(Period,90);break;
    case Tap:q.set(Travel,15);q.set(Duration,20);q.set(Grip,28);break;
    case Roll:q.set(Repeat,2);q.set(Period,125);break;
    case Catch:q.set(Travel,0);q.set(Grip,100);q.set(ReleaseOn,0);break;
    default:break;
    }
    return q;
}
inline void decode(const float* data,char* s){int n=0;for(int i=0;i<nameWords;++i){unsigned w=unsigned(data[i]);for(int j=0;j<3;++j,w>>=8)if((w&255)>=32&&(w&255)<127)s[n++]=char(w&255);}s[n]=0;}
struct Book:pm::play::Book {
    const float* extra;
    static constexpr int profileCount(){return 16;}
    static constexpr int layoutCount(){return 13;}
    pm::execution::Schema schema(int)const{
        static constexpr const char* groups[]={"Motion","Grip","Velocity","Repetition"};
        return {specs,Fields,groups,4,{},-1,"The moving hand drives grain collisions. Shell, fill and material remain shared.",true};
    }
    pm::execution::Preview preview(const Recipe& q)const{
        auto path=HandPath::trajectory(q[Direction]!=0,q[Travel]*.01,q[Duration],q[Brake]*.01,q[Fixed]?q[Velocity]/127.:108./127.);
        pm::execution::Preview p{"Hand velocity","Time (ms)","Velocity (length/s)",q[Duration],std::max(.01,std::abs(path.entry)*2000),{},-std::max(.01,std::abs(path.entry)*2000)};
        for(int i=0;i<=160;++i)p.points.push_back({q[Duration]*i/160.,path.velocity(int(std::lround(path.steps*i/160.)))*2000});
        return p;
    }
    int layout()const{return extra[0]?4+int(extra[0]):pm::play::Book::layout();}
    int routeId(int l,int n)const{return l<5?base+keys+l*128+n:layoutId(l,n);}
    pm::play::Route routeAt(int l,int n)const{
        if(n<0||n>127)return {};
        int code=l<5?int(data[keys+l*128+n]):int(extra[routeId(l,n)-first]);
        if(code)return code==1?pm::play::Route{-2}:((code-2)/16<slots?pm::play::Route{(code-2)/16,(code-2)%16}:pm::play::Route{-2});
        if(l==0){int a=action(n);return a<0?pm::play::Route{}:pm::play::Route{a/strokes,a%strokes};}
        if(l>=5)return {};
        static constexpr int patterns[4][12]={{0x02,0x05,0x10,0x12,0x01,0x11,0x04,0x14,0x06,0x13,0x03,0x15},{0x00,0x05,0x01,0x04,0x10,0x11,0x12,0x02,0x03,0x13,0x06,0x16},{0x00,0x02,0x11,0x13,0x10,0x01,0x14,0x04,0x05,0x15,0x06,0x03},{0x02,0x03,0x11,0x05,0x00,0x14,0x10,0x01,0x06,0x15,0x04,0x12}};
        int j=n-semilla::first;if(j<0||j>=12)return {};int c=patterns[l-1][j];return {(c>>4)%slots,c&15};
    }
    pm::play::Route route(int n)const{return routeAt(layout(),n);}
    bool authored(int p)const{for(int f=0;f<words;++f)if(extra[id(p,f)-first])return true;return false;}
    bool legacyAuthored(int p)const{for(int f=0;f<pm::play::Book::words;++f)if(data[start({0,p})+f])return true;return false;}
    Recipe recipe(int p,int part=0)const{
        Recipe q=factory(p);const int oldStart=start({part,p});const auto old=pm::play::Book::read({part,p});
        // Import only compatible, authored state. Material and synthetic colour
        // fields do not become a second owner of shell response.
        if(!authored(p)){
            if(data[oldStart+pm::play::Gesture])q=factory(old[pm::play::Gesture]);
            for(auto pair:{std::pair{Grip,pm::play::Pressure},std::pair{GripVar,pm::play::PressureSpread}})
                if(data[oldStart+pair.second])q.set(pair.first,old[pair.second]);
            if(data[oldStart+pm::play::X])q.set(Travel,old[pm::play::X]*100./127);
            if(data[oldStart+pm::play::SpreadX])q.set(TravelVar,old[pm::play::SpreadX]*100./127);
        }
        for(int f=0;f<Fields;++f)if(float raw=extra[id(p,f)-first])q.set(f,raw-1);
        return q;
    }
    void name(pm::play::Route r,char* s)const{
        decode(extra+id(r.index,Fields)-first,s);
        if(!*s&&legacyAuthored(r.index)){pm::play::Book::name(r,s);return;}
        if(!*s){if(r.index<8)std::snprintf(s,25,"%s",strokeNames[r.index]);else std::snprintf(s,25,"User %d",r.index-7);}
    }
    bool layoutUsed(int l)const{if(l<5)return true;for(int f=0;f<layoutWords;++f)if(extra[layoutId(l,f)-first])return true;return false;}
    void layoutName(int l,char* s)const{if(l<5)std::snprintf(s,25,"%s",pm::play::layouts[l]);else decode(extra+layoutId(l,128)-first,s);}
    bool used(int p)const{if(authored(p)||legacyAuthored(p))return true;for(int l=0;l<13;++l)if(layoutUsed(l))for(int n=0;n<128;++n){auto r=routeAt(l,n);if(r.assigned()&&r.index==p)return true;}return false;}
};
inline Book book(const float* data,const float* extra){return {{pm::play::Semilla,Executions::first,2,data+Executions::first},extra};}
struct Draft {
    int note=-1,part=0,profile=0,layout=0,mode=0;
    Recipe recipe;bool copy=false,copyLayout=false,dirty=false,silent=false;
    std::string name,layoutName,error;
    void load(Book b,int n,int selected){note=n;layout=b.layout();mode=b.mode();auto r=b.route(n);silent=r.silent();part=r.assigned()?r.part:std::clamp(selected,0,1);select(b,r.assigned()?r.index:0);copy=copyLayout=dirty=false;error.clear();char text[25];b.layoutName(layout,text);layoutName=text;}
    void select(Book b,int p){profile=std::clamp(p,0,15);recipe=b.recipe(profile,part);char text[25];b.name({part,profile},text);name=text;dirty=true;}
    void edit(int f,double value){recipe.set(f,value);dirty=true;}
    void assign(Book b,int p,int index){part=std::clamp(p,0,1);if(index!=profile)select(b,index);dirty=true;}
    template<class Fn>void affected(Book b,Fn fn)const{if(!copy)for(int l=0;l<13;++l)if(b.layoutUsed(l))for(int n=0;n<128;++n){auto r=b.routeAt(l,n);if(r.assigned()&&r.index==profile)fn(l,n,r.part);}}
    static bool valid(const std::string& s){return !s.empty()&&s.size()<=24&&std::all_of(s.begin(),s.end(),[](unsigned char c){return c>=32&&c<127;});}
    template<class Write>bool save(Book b,Write write){
        error.clear();int p=profile,l=layout;
        if(note<0||note>127||part<0||part>=2||l<0||l>=13){error="Select a hand, layout and MIDI key";return false;}
        if(!valid(name)){error="Enter a profile name (1-24 ASCII characters)";return false;}
        char text[25];
        for(int j=0;j<16;++j){b.name({part,j},text);if(name==text&&(copy||j!=p)){error="Profile name already exists";return false;}}
        if(copy){p=-1;for(int j=8;j<16;++j)if(!b.used(j)){p=j;break;}if(p<0){error="All eight user profiles are in use";return false;}}
        if(copyLayout){
            if(!valid(layoutName)){error="Enter a layout name";return false;}
            for(int j=0;j<13;++j)if(b.layoutUsed(j)){b.layoutName(j,text);if(layoutName==text){error="Layout name already exists";return false;}}
            l=-1;for(int j=5;j<13;++j)if(!b.layoutUsed(j)){l=j;break;}if(l<0){error="All user layouts are in use";return false;}
        }
        auto put=[&](int at,const std::string& s){for(int i=0;i<nameWords;++i){unsigned w=0;for(int j=0;j<3;++j)if(i*3+j<int(s.size()))w|=unsigned(s[i*3+j])<<(8*j);write(at+i,float(w));}};
        if(copyLayout){for(int n=0;n<128;++n)write(layoutId(l,n),b.routeAt(layout,n).code());put(layoutId(l,128),layoutName);}
        if(!silent){for(int f=0;f<Fields;++f)write(id(p,f),recipe[f]+1);put(id(p,Fields),name);}
        write(b.base+pm::play::Book::modeId,mode);
        write(b.routeId(l,note),silent?1:pm::play::Route{part,p}.code());
        write(first,l<5?0:l-4);if(l<5)write(b.base,l);
        dirty=false;return true;
    }
};
struct Audition {int part=0,velocity=108;Recipe recipe;};
}
