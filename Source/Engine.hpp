// SPDX-License-Identifier: MIT
#pragma once
#include "vendor/pulso/common/include/pm/dsp/radiation.hpp"
#include <atomic>
#include "Rattle.hpp"
#include <pm/audio/outputs.hpp>
#include <pm/audio/event_queue.hpp>
#include <pm/dsp/room.hpp>
#include <pm/midi/order.hpp>

namespace semilla {
using Buses=pm::audio::Outputs<maxSlots>;
class Engine {
    std::array<float,total> executionData{};
    pm::play::Controls displacement;
    motion::Book book()const{return motion::book(executionData.data(),canonical.data());}
    std::array<float,motion::size> canonical{};
    float friction=40;
    motion::Recipe sounding[2],repeating[2];
    double motionAge[2]{};
    int repeats[2]{},gripCC[16];
    pm::dsp::LiveDepths<Depths> depths;
    pm::dsp::LiveDepths<BrakeDepths> brakeDepths;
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
            voices[d].configure(int(patch[ModelA+d]),live(d,4*d),
                sourceChannel[d]>=0&&gripCC[sourceChannel[d]]>=0?gripCC[sourceChannel[d]]/127.:sounding[d].grip(motionAge[d]*1000/rate));
    }
    void resetSound() {
        studio.clear();studio.prepareAll(rate);
        for(int d=0;d<2;++d) {
            offset[d].reset(d);
            played[d]={};playedNote[d]=-1;voices[d].reset(rate,d); hits[d]=traces[d]=0;
            sounding[d]=motion::Recipe{};motionAge[d]=0;repeats[d]=0;
        }
        room={};
        room.setup(rate,1);
        clock=0;
        configure();
    }
    pm::play::Route played[2]{};
    int sourceChannel[2]{},playedNote[2]{-1,-1};
    void excite(int d,motion::Recipe recipe,double speed,bool repeated=false) {
        offset[d].begin(target,specs,depths.active);
        if(sourceChannel[d]>=0){
            recipe.set(motion::Travel,recipe[motion::Travel]+displacement.delta(sourceChannel[d],0)*100./127);
            recipe.set(motion::Duration,recipe[motion::Duration]+displacement.delta(sourceChannel[d],1)*2);
        }
        if(!recipe[motion::Fixed])recipe.set(motion::Velocity,speed*127);
        recipe.sample(offset[d].rng);
        speed=recipe[motion::Velocity]/127.;
        if(studio.options.kind!=pm::model::legacy){
            const auto g=studio.perform(d,true);
            voices[d].responseModel=studio.emitters[d].response;
            speed=std::clamp(speed*g.power,.001,1.);
            // Position scatter can vary a movement, never start one from rest.
            if(recipe[motion::Travel]>0)recipe.set(motion::Travel,recipe[motion::Travel]+g.dx);
            recipe.set(motion::Duration,recipe[motion::Duration]+g.dy);
            recipe.set(motion::Brake,recipe[motion::Brake]-30*g.soft);
        }
        sounding[d]=recipe;motionAge[d]=0;
        configure();
        const auto hit=[&](int i){return offset[d].read(i,target[i],specs)*.01;};
        const double span=voices[d].strike(recipe,speed,hit(4*d+1),hit(Bounce),friction*.01);
        traces[d]=float(voices[d].lastPath());
        studio.emit(d,pm::acoustic::shaker(d,recipe[motion::Direction]!=0,recipe[motion::Travel]*.01));
        hits[d]=float(((++serial&31)<<19)|(unsigned(repeated)<<18)|
            (unsigned(std::min(255.,span)+.5)<<10)|(unsigned(speed*127+.5)<<3)|unsigned(recipe[motion::Direction]));
    }
    void beginMotion(int d,const motion::Recipe& recipe,double speed,int key,int channel,bool held){
        auto& v=voices[d];sourceChannel[d]=channel;v.rolling=-1;repeats[d]=0;
        if(recipe[motion::Repeat]&&(held||recipe[motion::Repeat]==1)){
            repeating[d]=recipe;v.rolling=key;v.channel=channel;
            v.next=rate*recipe[motion::Period]*.001;v.parity=1;v.velocity=speed;
            repeats[d]=recipe[motion::Repeat]==1?1:-1;
        }
        excite(d,recipe,speed,recipe[motion::Repeat]!=0);
    }
    // MIDI overrides are temporary. The host patch stays in display units.
    void updateOverrides(){
        for(int i:dials){
            const auto& s=specs[i];
            target[i]=overrides[i]?clean(i,s.lo+(overrides[i]-1)*((s.hi-s.lo)/127.f)):patch[i];
        }
        target[Master]=float(std::pow(10.,target[Master]*.05));
    }
    void message(const uint8_t* data) {
        int status=data[0]&240,channel=data[0]&15,key=data[1],value=data[2];
        if(key>127 || value>127) return;
        if(status==0xb0) {
            displacement.receive(book().mode(),channel,key,value);
            if(key==1){gripCC[channel]=value;return;}
            if(key==121)gripCC[channel]=-1;
            // Retired CC words remain recalled but cannot intercept a live controller.
            for(int i=Depths::first;i<Depths::end;++i)if(retired(i))depths.active[i]=0;
            if(key==121){depths.reset();for(int i=Depths::first;i<Depths::end;++i)if(retired(i))depths.active[i]=0;}
            else if(depths.control(key,value))return;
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
            for(int d=0;d<2;++d)if(voices[d].rolling==key&&voices[d].channel==channel&&repeats[d]<0){voices[d].rolling=-1;repeats[d]=0;}
            return;
        }
        auto route=book().route(key);
        if(route.silent())return;
        if(key==stop&&!route.assigned()){resetSound();return;}
        if(!route.assigned())return;
        const int d=route.part;
        auto recipe=book().recipe(route.index,d);
        played[d]=route;playedNote[d]=key;
        beginMotion(d,recipe,value/127.,key,channel,true);
    }
    static float limit(double x) {
        double a=std::abs(x);
        return float(a<=.75?x:std::copysign(1-.25/(1+4*(a-.75)),x));
    }
public:
    Engine(){studio.options.instrumentOwned=true;std::fill(std::begin(gripCC),std::end(gripCC),-1);}
    pm::audio::EventQueue<motion::Audition,16> drafts;
    pm::dsp::studio::Rack<2> studio{.85,.57,2.1};
    Patch patch=defaults;
    float get(unsigned i) const {
        if(i==motion::NoteA||i==motion::NoteB)return playedNote[i-motion::NoteA]+1;
        if(i==motion::DurationA||i==motion::DurationB)return sounding[i-motion::DurationA][motion::Duration];
        if(i==motion::PositionA||i==motion::PositionB)return voices[i-motion::PositionA].position();
        if(i==motion::Friction)return friction;
        if(i>=motion::first&&i<motion::end)return canonical[i-motion::first];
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
        if(i==motion::Friction){friction=motion::clean(i,value);return;}
        if(i>=motion::first&&i<motion::end){canonical[i-motion::first]=motion::clean(i,value);return;}
        if(i>=total||studioId(i)||outputId(i))return;
        if(retired(i)){
            if(depthField(i)){if(i>=BrakeDepths::first)brakeDepths.patch[i]=clean(i,value);else depths.patch[i]=clean(i,value);}
            else patch[i]=clean(i,value);
            return;
        }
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
    void activate() {displacement.reset();depths.reset();brakeDepths.reset();std::fill(std::begin(gripCC),std::end(gripCC),-1);rate=0;}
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
        // Audition is a short tap: complete a programmed return, but do not
        // latch a while-held motion. Channel -1 isolates live MIDI overrides.
        if(frames)drafts.drain([&](const motion::Audition& a){playedNote[a.part]=-1;beginMotion(a.part,a.recipe,a.velocity/127.,128,-1,false);});
        unsigned e=0;
        for(unsigned i=0;i<frames;++i) {
            while(e<size && events[e].frame<=i) {
                const auto& event=events[e++];
                if(event.size==3) message(event.data);
            }
            for(int j:{PitchA,PanA,LevelA,PitchB,PanB,LevelB,Hardness,Master}) {
                double delta=target[j]-current[j];
                current[j]=std::abs(delta)<.0001?target[j]:current[j]+smooth*delta;
            }
            if((clock++&15)==0) configure();
            double l=0,r=0,send=0;
            for(int d=0;d<2;++d) {
                auto& v=voices[d];
                if(v.rolling>=0) {
                    if(v.next<=.00001) {
                        sourceChannel[d]=v.channel;
                        auto recipe=repeating[d];if(v.parity)recipe.set(motion::Direction,!recipe[motion::Direction]);
                        excite(d,recipe,v.velocity,true);
                        v.parity^=1;v.next+=rate*recipe[motion::Period]*.001;
                        if(repeats[d]>0&&!--repeats[d])v.rolling=-1;
                    }
                    --v.next;
                }
                ++motionAge[d];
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
            double wl=0,wr=0;
            studio.returns(send,wl,wr);
            studio.monitor((send+.5*(wl+wr))*current[Master]);
            auto pair=multi?buses.wet():buses.voice(0);
            l=(l+wl)*current[Master];r=(r+wr)*current[Master];studio.limit(l,r);
            pair.left[i]=limit(l);pair.right[i]=limit(r);
        }
    }
};
} // namespace semilla
