// SPDX-License-Identifier: MIT
#pragma once
#include "vendor/pulso/common/include/pm/dsp/radiation.hpp"
#include <atomic>
#include "Rattle.hpp"
#include <pm/audio/outputs.hpp>
#include <pm/dsp/room.hpp>
#include <pm/midi/order.hpp>

namespace semilla {
using Buses=pm::audio::Outputs<maxSlots>;
class Engine {
    std::array<float,total> executionData{};
    pm::play::Controls displacement;
    pm::play::Book book()const{return Executions::book(executionData.data(),2);}
    pm::dsp::LiveDepths<Depths> depths;
    pm::dsp::LiveDepths<BrakeDepths> brakeDepths;
    pm::dsp::Performance brakeRng[2];
    pm::dsp::Offsets<Depths,count> offset[2];
    double live(int d,int field)const{return offset[d].read(field,current[field],specs);}

    Rattle voices[2];
    pm::dsp::Room room;
    std::array<double,total> current{};
    Patch target{};
    double rate=0, smooth=0, interval=0;
    unsigned clock=0, serial=0;
    float hits[2]{}, traces[2]{};
    Routes routes{},overrides{};
    double beatSamples=0;
    void configure() {
        for(int d=0;d<2;++d)
            voices[d].configure(int(patch[ModelA+d]),live(d,4*d),live(d,Grip)*.01);
    }
    void resetSound() {
        studio.clear();studio.prepareAll(rate);
        for(int d=0;d<2;++d) {
            offset[d].reset(d);
            brakeRng[d].seed(0x62726b,d);
            played[d]=rollProfile[d]={};voices[d].reset(rate,d); hits[d]=traces[d]=0;
        }
        room={};
        room.setup(rate,1);
        clock=0;
        configure();
    }
    pm::play::Route played[2]{},rollProfile[2]{};
    int sourceChannel[2]{};
    void excite(int d,int s,double speed,bool roll=false,bool direct=false) {
        offset[d].begin(target,specs,depths.active);
        if(played[d].assigned()){
            auto p=displacement.strike(book(),played[d],sourceChannel[d],offset[d].rng);
            auto& delta=offset[d].delta;
            delta[Travel]=100.*p[pm::play::X]/127.-target[Travel];
            delta[Hardness]=100.*p[pm::play::Y]/127.-target[Hardness];
            delta[Grip]=p[pm::play::Pressure]-target[Grip];
            delta[Bounce]=p[pm::play::Release]-target[Bounce];
        }
        auto hit=[&](int i){return offset[d].read(i,target[i],specs)*.01;};
        double brake=-1.;
        if(direct && patch[Inertia] && rawhide(voices[d].profile()) && (s==Push||s==Pull)){
            const float depth=brakeDepths.active[depthId(BrakeA+d)];
            brake=brakeRng[d].apply(target[BrakeA+d],0,100,depth)*.01;
        }
        if(studio.options.kind!=pm::model::legacy){
            auto g=studio.perform(d);
            auto& response=voices[d].responseModel=studio.emitters[d].response;
            speed=std::clamp(speed*g.power*response.drive,.001,1.);
            offset[d].delta[Travel]+=g.dx;
            offset[d].delta[Hardness]+=g.dy-45*response.soft-15*g.tilt;
        }
        double span=voices[d].strike(s,speed,hit(4*d+1),
                 hit(Travel),hit(Bounce),target[Variation]*.01,brake);
        traces[d]=float(voices[d].lastPath());
        studio.emit(d,pm::acoustic::shaker(d,s==Pull,hit(Travel)));
        // One exact 24-bit UI value carries a sequence, held-roll flag,
        // flight time, velocity and the actual direction of contact.
        hits[d]=float(((++serial&31)<<19)|(unsigned(roll)<<18)|(unsigned(span+.5)<<10)|
                      (unsigned(speed*127+.5)<<3)|s);
    }
    // MIDI overrides are temporary. The host patch stays in display units.
    void updateOverrides(){
        for(int i:dials){
            const auto& s=specs[i];
            target[i]=overrides[i]?clean(i,s.lo+(overrides[i]-1)*((s.hi-s.lo)/127.f)):patch[i];
        }
        target[Master]=float(std::pow(10.,target[Master]*.05));
        double step=beatSamples/stepsPerBeat[int(target[Division])];
        if(interval>0&&step!=interval)
            for(auto& v:voices)if(v.rolling>=0)v.next*=step/interval;
        interval=step;
    }
    void message(const uint8_t* data) {
        int status=data[0]&240,channel=data[0]&15,key=data[1],value=data[2];
        if(key>127 || value>127) return;
        if(status==0xb0) {
            displacement.receive(book().mode(),channel,key,value);
            if(depths.control(key,value)||brakeDepths.control(key,value))return;
            if(key==121)overrides.fill(0);
            else if(key==120||key==123){resetSound();return;}
            else {
                if(key>=120)return;
                for(int i:dials)if(controller(routes,i)==key){
                    overrides[i]=value+1;
                    updateOverrides();
                    return;
                }
                return;
            }
            updateOverrides();
            return;
        }
        if(status!=0x90 && status!=0x80) return;
        if(!value||status==0x80){
            for(auto& v:voices)if(v.rolling==key&&v.channel==channel)v.rolling=-1;
            return;
        }
        auto route=book().route(key);
        if(route.silent())return;
        if(key==stop&&!route.assigned()){resetSound();return;}
        int n=route.assigned()?route.part*strokes+book().read(route)[pm::play::Gesture]:action(key);
        if(n<0)return;
        int d=n/strokes,s=n%strokes;
        auto& v=voices[d];
        played[d]=route;sourceChannel[d]=channel;
        double speed=value/127.;
        bool roll=s==Roll;
        if(roll) {
            rollProfile[d]=route;
            v.rolling=key; v.channel=channel; v.next=interval; v.parity=1; v.velocity=speed;
            s=Push;
        }
        excite(d,s,speed,roll,!roll);
    }
    static float limit(double x) {
        double a=std::abs(x);
        return float(a<=.75?x:std::copysign(1-.25/(1+4*(a-.75)),x));
    }
public:
    pm::dsp::studio::Rack<2> studio{.85,.57,2.1};
    Patch patch=defaults;
    float get(unsigned i) const {
        if(i>=total||studioId(i))return 0;
        if(i>=BrakeDepths::first)return brakeDepths.patch[i];
        if(executionId(i))return executionData[i];
        if(depthField(i))return depths.patch[i];
        if(routeId(i))return routes[dialFor(i)];
        if(i==HitA||i==HitB)return hits[i-HitA];
        if(i==TraceA||i==TraceB)return traces[i-TraceA];
        return patch[i];
    }
    void set(unsigned i,float value) {
        if(i>=total||studioId(i)||outputId(i))return;
        if(executionId(i)){executionData[i]=Executions::clean(i,value);return;}
        if(depthField(i)){
            value=clean(i,value);
            if(!isDepth(i)&&value>0&&get(i)!=value)
                for(int j:dials)if(controller(routes,j)==int(value)-1)overrides[j]=0;
            if(i>=BrakeDepths::first)brakeDepths.set(i,value);
            else depths.set(i,value);
            return;
        }
        if(routeId(i)){
            int code=int(clean(i,value));
            if(routes[dialFor(i)]!=code){
                auto previous=routes;
                routes[dialFor(i)]=code;
                for(int j:dials)if(controller(previous,j)!=controller(routes,j))overrides[j]=0;
            }
            return;
        }
        value=clean(i,value);
        if(patch[i]==value)return;
        if(i==ModelA || i==ModelB)
            hits[i-ModelA]=traces[i-ModelA]=0;
        patch[i]=value;
        overrides[i]=0;
    }
    std::atomic<unsigned> uiCommand{0};
    void activate() {displacement.reset();depths.reset();brakeDepths.reset();rate=0;}
    void endRolls() {for(auto& v:voices) v.rolling=-1;}
    template<class Midi>
    void render(float** outputs,unsigned frames,const Midi* events,unsigned size,
                double sr,bool multi=false,double bpm=120) {
        Buses::Block buses{{outputs,multi?Buses::channels:2}};
        if(!outputs || !outputs[0] || !outputs[1] || (multi && !buses.valid())) return;
        if(!std::isfinite(sr)||sr<8000||sr>768000) {for(auto* p:buses.buffers) std::fill_n(p,frames,0.f);return;}
        if(!std::isfinite(bpm)||bpm<=0) bpm=120;
        beatSamples=sr*60/std::clamp(bpm,25.,320.);
        if(rate!=sr)overrides.fill(0);
        updateOverrides();
        if(rate!=sr) {
            rate=sr; smooth=1-std::exp(-250/rate);
            std::copy(target.begin(),target.end(),current.begin());
            serial=0;
            resetSound();
        }
        if(voices[0].profile()!=int(patch[ModelA]) || voices[1].profile()!=int(patch[ModelB])) configure();
        if(uiCommand.exchange(0)==uiStop)resetSound();
        studio.bpm=bpm;studio.prepareAll(rate);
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
                        played[d]=rollProfile[d];sourceChannel[d]=v.channel;
                        excite(d,v.parity?Pull:Push,v.velocity,true);
                        v.parity^=1; v.next+=interval;
                    }
                    --v.next;
                }
                double x=v.tick(live(d,Hardness)*.01)*live(d,d*4+3)*.0065;
                double pan=live(d,d*4+2)*.01;
                x=studio.process(d,x,v.radiation.scaled(live(d,d*4+3)*.0065));
                double a=x*std::sqrt(.5-.5*pan),b=x*std::sqrt(.5+.5*pan);
                send+=x;
                if(multi&&studio.options.split()){
                    auto write=[&](int lane,double sample){
                        double u=sample*current[Master]*std::sqrt(.5-.5*pan);
                        double vout=sample*current[Master]*std::sqrt(.5+.5*pan);
                        studio.limit(u,vout,lane);outputs[2*lane][i]=limit(u);outputs[2*lane+1][i]=limit(vout);
                    };
                    write(d,studio.capsuleA[d]);write(3+d,studio.capsuleB[d]);
                }else if(multi) {
                    auto pair=buses.voice(d);
                    a*=current[Master];b*=current[Master];studio.limit(a,b,d);
                    pair.left[i]=limit(a); pair.right[i]=limit(b);
                } else {l+=a;r+=b;}
            }
            double wl,wr;
            room.tick(float(send*current[Room]*.006),wl,wr,rate);
            studio.returns(send,wl,wr);
            studio.monitor((send+.5*(wl+wr))*current[Master]);
            auto pair=multi?buses.wet():buses.voice(0);
            l=(l+wl)*current[Master];r=(r+wr)*current[Master];studio.limit(l,r);
            pair.left[i]=limit(l);pair.right[i]=limit(r);
        }
    }
};
} // namespace semilla
