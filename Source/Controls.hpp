// SPDX-License-Identifier: MIT
#pragma once
#include "Profiles.hpp"
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace semilla {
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
    ModelA, ModelB, count, HitA=count, HitB, total
};
constexpr const char* divisions[]={"1/8","1/8 T","1/16","1/16 T","1/32"};
constexpr int stepsPerBeat[]={2,3,4,6,8};
struct Spec {
    const char *name, *symbol, *unit;
    float lo, hi, initial;
};
constexpr float lastProfile=std::size(profiles)-1;
constexpr Spec specs[]={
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
    {"Variation","variation","%",0,100,42},
    {"Roll rate","division","",0,4,2},
    {"Room","room","%",0,100,11},
    {"Output","output","dB",-36,6,-3},
    {"Left profile","a_model","",0,lastProfile,9},
    {"Right profile","b_model","",0,lastProfile,10},
    {"Left movement","a_hit","",0,16777215,0},
    {"Right movement","b_hit","",0,16777215,0}
};
static_assert(std::size(specs)==total && std::size(strokeNames)==strokes);
using Patch=std::array<float,count>;
constexpr Patch defaults=[] {
    Patch p{};
    for(int i=0;i<count;++i) p[i]=specs[i].initial;
    return p;
}();
struct Kit { const char* name; int left,right; float travel,hardness,bounce; };
constexpr Kit kits[]={
    {"Rawhide",9,10,50,50,45}, {"Baskets",3,4,45,60,34}, {"Cabasa",2,1,68,55,22},
    {"Studio",15,6,38,44,30}, {"Samba",7,12,52,47,52}, {"Beads",13,8,59,42,54}
};
constexpr bool discrete(unsigned i){return i==Division || i==ModelA || i==ModelB;}
inline float clean(unsigned i,float v){
    const auto& s=specs[i];
    v=std::isfinite(v)?std::clamp(v,s.lo,s.hi):s.initial;
    return discrete(i)?std::round(v):v;
}
struct Event { uint32_t frame, size; uint8_t data[3]; };
} // namespace semilla
