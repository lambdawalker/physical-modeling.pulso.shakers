// SPDX-License-Identifier: MIT
#pragma once
#include "Rattle.hpp"
#include <pm/audio/outputs.hpp>
#include <pm/dsp/room.hpp>
#include <pm/midi/order.hpp>

namespace semilla {
using Buses=pm::audio::Outputs<maxSlots>;
class Engine {
    Rattle voices[2];
    pm::dsp::Room room;
    std::array<double,count> current{};
    Patch target{};
    double rate=0, smooth=0, interval=0;
    unsigned clock=0, serial=0;
    float hits[2]{};
    int overrides[3]={-1,-1,-1};
    static constexpr int controllers[]={Grip,Travel,Hardness};
    void configure() {
        for(int d=0;d<2;++d)
            voices[d].configure(int(patch[ModelA+d]),current[4*d],current[Grip]*.01);
    }
    void resetSound() {
        for(int d=0;d<2;++d) {
            voices[d].reset(rate,d); hits[d]=0;
        }
        room={};
        room.setup(rate,1);
        clock=0;
        configure();
    }
    void excite(int d,int s,double speed,bool roll=false) {
        double span=voices[d].strike(s,speed,patch[4*d+1]*.01,
                 target[Travel]*.01,patch[Bounce]*.01,patch[Variation]*.01);
        // One exact 24-bit UI value carries a sequence, held-roll flag,
        // flight time, velocity and the actual direction of contact.
        hits[d]=float(((++serial&31)<<19)|(unsigned(roll)<<18)|(unsigned(span+.5)<<10)|
                      (unsigned(speed*127+.5)<<3)|s);
    }
    void updateOverrides() {
        for(int i=0;i<3;++i)
            target[controllers[i]]=overrides[i]<0?patch[controllers[i]]:overrides[i]*(100.f/127);
    }
    void message(const uint8_t* data) {
        int status=data[0]&240,channel=data[0]&15,key=data[1],value=data[2];
        if(key>127 || value>127) return;
        if(status==0xb0) {
            switch(key) {
            case 1: overrides[0]=value; break;
            case 20: overrides[1]=value; break;
            case 21: overrides[2]=value; break;
            case 121: for(auto& x:overrides) x=-1; break;
            case 120: case 123: resetSound(); break;
            }
            updateOverrides();
            return;
        }
        if(status!=0x90 && status!=0x80) return;
        if(key==stop && status==0x90 && value){resetSound(); return;}
        int n=action(key);
        if(n<0) return;
        int d=n/strokes,s=n%strokes;
        auto& v=voices[d];
        if(!value || status==0x80) {
            if(v.rolling==key && v.channel==channel) v.rolling=-1;
            return;
        }
        double speed=value/127.;
        bool roll=s==Roll;
        if(roll) {
            v.rolling=key; v.channel=channel; v.next=interval; v.parity=1; v.velocity=speed;
            s=Push;
        }
        excite(d,s,speed,roll);
    }
    static float limit(double x) {
        double a=std::abs(x);
        return float(a<=.75?x:std::copysign(1-.25/(1+4*(a-.75)),x));
    }
public:
    Patch patch=defaults;
    float get(unsigned i) const {return i<count?patch[i]:i<total?hits[i-count]:0;}
    void set(unsigned i,float value) {
        if(i>=count) return;
        patch[i]=clean(i,value);
        for(int j=0;j<3;++j) if(int(i)==controllers[j]) overrides[j]=-1;
    }
    void activate() {rate=0;}
    void endRolls() {for(auto& v:voices) v.rolling=-1;}
    template<class Midi>
    void render(float** outputs,unsigned frames,const Midi* events,unsigned size,
                double sr,bool multi=false,double bpm=120) {
        Buses::Block buses{{outputs,multi?Buses::channels:2}};
        if(!outputs || !outputs[0] || !outputs[1] || (multi && !buses.valid())) return;
        target=patch;
        target[Master]=float(std::pow(10.,patch[Master]*.05));
        if(!std::isfinite(sr)||sr<8000||sr>768000) {for(auto* p:buses.buffers) std::fill_n(p,frames,0.f);return;}
        if(!std::isfinite(bpm)||bpm<=0) bpm=120;
        double step=sr*60/(std::clamp(bpm,25.,320.)*stepsPerBeat[int(patch[Division])]);
        if(rate!=sr) {
            rate=sr; smooth=1-std::exp(-250/rate);
            std::copy(target.begin(),target.end(),current.begin());
            serial=0; for(auto& x:overrides) x=-1;
            resetSound();
        } else if(step!=interval) {
            for(auto& v:voices) if(v.rolling>=0) v.next*=step/interval;
        }
        interval=step;
        updateOverrides();
        if(voices[0].profile()!=int(patch[ModelA]) || voices[1].profile()!=int(patch[ModelB])) configure();
        unsigned e=0;
        for(unsigned i=0;i<frames;++i) {
            while(e<size && events[e].frame<=i) {
                const auto& event=events[e++];
                if(event.size==3) message(event.data);
            }
            for(int j:{PitchA,PanA,LevelA,PitchB,PanB,LevelB,Hardness,Grip,Room,Master}) {
                double delta=target[j]-current[j];
                current[j]=std::abs(delta)<.0001?target[j]:current[j]+smooth*delta;
            }
            if((clock++&15)==0) configure();
            double l=0,r=0,send=0;
            for(int d=0;d<2;++d) {
                auto& v=voices[d];
                if(v.due()) excite(d,Pull,v.returnSpeed());
                if(v.rolling>=0) {
                    if(v.next<=.00001) {
                        excite(d,v.parity?Pull:Push,v.velocity,true);
                        v.parity^=1; v.next+=interval;
                    }
                    --v.next;
                }
                double x=v.tick(current[Hardness]*.01)*current[d*4+3]*.0065;
                double pan=current[d*4+2]*.01;
                double a=x*std::sqrt(.5-.5*pan),b=x*std::sqrt(.5+.5*pan);
                send+=x;
                if(multi) {
                    auto pair=buses.voice(d);
                    pair.left[i]=limit(a*current[Master]); pair.right[i]=limit(b*current[Master]);
                } else {l+=a;r+=b;}
            }
            double wl,wr;
            room.tick(float(send*current[Room]*.006),wl,wr,rate);
            auto pair=multi?buses.wet():buses.voice(0);
            pair.left[i]=limit((l+wl)*current[Master]);
            pair.right[i]=limit((r+wr)*current[Master]);
        }
    }
};
} // namespace semilla
