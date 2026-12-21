// SPDX-License-Identifier: MIT
#pragma once
#include <pm/play/execution.hpp>
#include <pm/dsp/performance.hpp>
#include <pm/dsp/studio.hpp>
#include "Profiles.hpp"
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace semilla {
// Editor commands never consume a playable MIDI note.
constexpr int uiStop=256;
constexpr int maxSlots=2, first=36, stop=35;
enum Stroke { Push, Pull, Accent, Sweep, Double, Tap, Roll, Catch, strokes };
constexpr const char* strokeNames[]={"Push","Pull","Accent","Sweep","Double","Tap","Roll","Catch"};
constexpr const char* parts[]={"Left","Right"};
constexpr char keys[]="qwertyuiasdfghjk";
constexpr int action(int key) {
    if (key==70) return Push;        // GM maracas
    if (key==82) return strokes+Push;// GM2 shaker
    return key>=first && key<first+2*strokes ? key-first : -1;
}
enum ParameterId {
    PitchA, FillA, PanA, LevelA, PitchB, FillB, PanB, LevelB,
    Travel, Hardness, Bounce, Grip, Variation, Division, Room, Master,
    ModelA, ModelB, count, HitA=count, HitB,
    // Keep existing parameter and output indices stable on host recall.
    mapStart, depthStart=mapStart+ModelA
};
using Depths=pm::dsp::DepthBank<depthStart,1,PitchA,FillA,PanA,LevelA,PitchB,FillB,PanB,LevelB,Travel,Hardness,Bounce,Grip>;
using Executions=pm::play::Library<pm::play::Semilla,Depths::end>;
// Published depth, execution and studio parameters must retain their host IDs.
constexpr int studioStart=Executions::end;
constexpr int studioEnd=studioStart+int(pm::dsp::studio::count)+int(pm::dsp::studio::extension(1));
constexpr bool studioId(unsigned i){return i>=studioStart&&i<studioEnd;}
constexpr bool executionId(unsigned i){return i>=Executions::first&&i<studioStart;}
enum MotionId { Inertia=studioEnd, BrakeA, BrakeB, BrakeMapA, BrakeMapB, TraceA, TraceB };
using BrakeDepths=pm::dsp::DepthBank<TraceB+1,1,BrakeA,BrakeB>;
constexpr int total=BrakeDepths::end;
constexpr bool depthField(unsigned i){
    return (i>=depthStart&&i<Depths::end)||(i>=BrakeDepths::first&&i<total);
}
constexpr int depthId(int i){return i>=BrakeA?BrakeDepths::id(i):Depths::id(i);}
constexpr bool isDepth(int i){return Depths::depth(i)||BrakeDepths::depth(i);}
constexpr int depthMap(int i){return BrakeDepths::depth(i)?BrakeDepths::map(i):Depths::map(i);}
constexpr int depthSource(int i){return i>=BrakeDepths::first?BrakeDepths::source(i):Depths::source(i);}

constexpr const char* divisions[]={"1/8","1/8 T","1/16","1/16 T","1/32"};
constexpr int stepsPerBeat[]={2,3,4,6,8};
struct Spec {
    const char *name, *symbol, *unit;
    float lo, hi, initial;
};
constexpr float lastProfile=std::size(profiles)-1;
// The original 18 inputs, two movement outputs and 16 routing slots stay put.
static_assert(count==18 && HitA==18 && mapStart==20 && depthStart==36);
constexpr int dials[]={PitchA,FillA,PanA,LevelA,PitchB,FillB,PanB,LevelB,
                       Hardness,Bounce,Master};
constexpr bool retired(unsigned i){
    if(i==Travel||i==Grip||i==Variation||i==Division||i==Room||i==Inertia||i==BrakeA||i==BrakeB)return true;
    if(depthField(i)){int source=depthSource(i);return source==Travel||source==Grip||source==BrakeA||source==BrakeB;}
    return false;
}
constexpr bool outputId(unsigned i){return i==HitA||i==HitB||i==TraceA||i==TraceB;}
constexpr bool routeId(unsigned i){return (i>=mapStart&&i<depthStart)||i==BrakeMapA||i==BrakeMapB;}
constexpr int routeFor(int i){return i>=BrakeA?BrakeMapA+i-BrakeA:mapStart+i;}
constexpr int dialFor(int i){return i>=BrakeMapA?BrakeA+i-BrakeMapA:i-mapStart;}
constexpr bool rawhide(int id){return profiles[id].shape==Shape::Hide;}
constexpr const char* methods[]={"Classic","Inertia"};
constexpr auto specs=[]{
    std::array<Spec,total> table{{
    {"Left pitch","a_pitch","st",-7,7,0},
    {"Left fill","a_fill","%",0,100,50},
    {"Left pan","a_pan","%",-100,100,-36},
    {"Left level","a_level","%",0,150,100},
    {"Right pitch","b_pitch","st",-7,7,0},
    {"Right fill","b_fill","%",0,100,50},
    {"Right pan","b_pan","%",-100,100,36},
    {"Right level","b_level","%",0,150,100},
    {"Travel","travel","%",0,100,50},
    {"Hardness","hardness","%",0,100,50},
    {"Rebound","rebound","%",0,100,45},
    {"Grip","grip","%",0,100,0},
    {"Humanize","variation","%",0,100,42},
    {"Roll rate","division","",0,4,2},
    {"Room","room","%",0,100,11},
    {"Output","output","dB",-36,6,-3},
    {"Left profile","a_model","",0,lastProfile,9},
    {"Right profile","b_model","",0,lastProfile,10},
    {"Left movement","a_hit","",0,16777215,0},
    {"Right movement","b_hit","",0,16777215,0}
    }};
    table[Inertia]={"Inertia","inertia","",0,1,0};
    table[BrakeA]={"Left brake","a_brake","%",0,100,50};
    table[BrakeB]={"Right brake","b_brake","%",0,100,50};
    table[TraceA]={"Left path","a_path","",0,16777216,0};
    table[TraceB]={"Right path","b_path","",0,16777216,0};
    return table;
}();
static_assert(std::size(strokeNames)==strokes);
using Routes=std::array<int,total>; // Zero restores the factory route.
inline int controller(const Routes& routes,int i){
    if(routes[i])return routes[i]-1;
    int cc=i==Grip?1:i==Travel?20:i==Hardness?21:i==BrakeA?22:i==BrakeB?23:-1;
    if(cc>=0)for(int j:dials)if(routes[j]==cc+1)return -1;
    return cc;
}
using Patch=std::array<float,total>;
constexpr Patch defaults=[] {
    Patch p{};
    for(int i=0;i<total;++i) p[i]=specs[i].initial;
    return p;
}();
struct Kit { const char* name; int left,right; float travel,hardness,bounce; };
constexpr Kit kits[]={
    {"Rawhide",9,10,50,50,45}, {"Baskets",3,4,45,60,34}, {"Cabasa",2,1,68,55,22},
    {"Studio",15,6,38,44,30}, {"Samba",7,12,52,47,52}, {"Beads",13,8,59,42,54}
};
constexpr bool discrete(unsigned i){return i==Division || i==ModelA || i==ModelB || i==Inertia;}
inline float clean(unsigned i,float v){
    if(i>=total||studioId(i))return 0;
    if(i>=BrakeDepths::first)return BrakeDepths::clean(i,v);
    if(executionId(i))return Executions::clean(i,v);
    if(depthField(i))return Depths::clean(i,v);
    if(routeId(i))return std::isfinite(v)?std::clamp(std::round(v),0.f,120.f):0;
    const auto& s=specs[i];
    v=std::isfinite(v)?std::clamp(v,s.lo,s.hi):s.initial;
    return discrete(i)?std::round(v):v;
}
struct Event { uint32_t frame, size; uint8_t data[3]; };
} // namespace semilla
