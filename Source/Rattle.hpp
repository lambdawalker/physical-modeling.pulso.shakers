// SPDX-License-Identifier: MIT
#pragma once
#include "vendor/pulso/common/include/pm/dsp/modelling.hpp"
#include "Controls.hpp"
#include "Inertia.hpp"
#include "Execution.hpp"
#include <pm/dsp/resonators.hpp>
#include <pm/dsp/variation.hpp>
#include <numbers>

namespace semilla {
// An impact packet represents neighboring grains with similar flight times.
// Half-millisecond buckets keep the audio callback independent of grain count.
// The resonators and individual collisions always run at the host sample rate.
class Rattle {
    static constexpr double pi=std::numbers::pi;
    struct Random {
        uint32_t state=1;
        uint32_t bits() {
            state^=state<<13; state^=state>>17; state^=state<<5; return state;
        }
        double unit() { return bits()*(1./4294967296.); }
        double signedUnit() { return 2*unit()-1; }
    } noise;
    struct Packet { float power=0, tone=0; };
    static constexpr int capacity=1024, bands=std::size(centers);
    std::array<Packet,capacity> arrivals{};
    std::array<pm::dsp::Resonator,bands> modes{};
    std::array<double,bands> weights{};
    pm::dsp::Resonator body;
    int head=0, model=-1, remaining=0;
    uint32_t seed=1;
    double rate=48000, phase=0, decay=0, power=0, color=0;
    double lastPitch=-100, density=0, lastGrip=0, grainGrip=0, shellGrip=1;
    GrainMotion motion;
    double grainEnergy=0;
    unsigned trace=0;
    static double sqr(double x) {return x*x;}
    // Unit-energy impulse response. The fitted weights are amplitudes.
    void tune(pm::dsp::Resonator& m,double f,double bandwidth) {
        double r=std::exp(-pi*bandwidth/rate), a=2*pi*std::min(.48,f/rate);
        m.c=r*std::cos(a); m.s=r*std::sin(a);
        double d=m.c*m.c-m.s*m.s;
        double norm=.5*(1/(1-r*r)-(1-d)/(1-2*d+r*r*r*r));
        m.drive=std::clamp((.49-f/rate)*18.,0.,1.)/std::sqrt(std::max(norm,.00001));
    }
    void deposit(double timeMs,double e,double brightness) {
        int i=std::clamp(int(timeMs*2),0,capacity-1);
        auto& p=arrivals[(head+i)%capacity];
        p.power+=float(e);
        p.tone+=float(e*brightness);
    }
    void clear() {
        motion.reset();
        trace=0;
        remaining=head=0;
        phase=power=color=0;
        arrivals.fill({});
        for(auto& m:modes) m.x=m.v=0;
        body.x=body.v=0;
    }
public:
    pm::model::Emission radiation;
    pm::model::Response responseModel;
    unsigned lastPath() const {return trace;}
    int profile() const {return model;}
    int rolling=-1, channel=-1;
    double next=0, velocity=0;
    int parity=0;
    void reset(double sr,int index) {
        clear();
        rate=sr; rolling=-1; model=-1; lastPitch=-100;
        noise.state=seed=0x58dd31a3u+index*0x274a351u;
        decay=std::exp(-1/(.00115*sr));
    }
    void configure(int id,double pitch,double grip) {
        if(id!=model) {
            clear(); model=id; lastPitch=-100;
        }
        if(std::abs(pitch-lastPitch)>.002) {
            lastPitch=pitch;
            double ratio=std::exp2(pitch/12);
            auto& profile=profiles[model];
            for(int i=0;i<bands;++i) {
                tune(modes[i],centers[i]*ratio,(110+.098*centers[i])*ratio);
                weights[i]=profile.weights[i];
            }
            double hz=profile.shape==Shape::Net?218:profile.shape==Shape::Basket?410:
                      profile.shape==Shape::Tube?930:profile.shape==Shape::Egg?1270:
                      profile.shape==Shape::Cabasa?740:profile.shape==Shape::DoubleTube?1090:
                      profile.shape==Shape::Mini?980:profile.shape==Shape::Beaded?630:
                      id==9?328:486;
            tune(body,hz*ratio,profile.shape==Shape::Tube?47:89);
        }
        lastGrip=grip;
        grainGrip=std::exp(-grip*118/rate);
        shellGrip=std::exp(-grip*1800/rate);
    }
    double strike(const motion::Recipe& recipe,double speed,double fill,double rebound,double friction) {
        const auto& p=profiles[model];
        const bool returning=recipe[motion::Direction]!=0;
        const double travel=recipe[motion::Travel]*.01;
        const double brake=recipe[motion::Brake]*.01;
        const auto path=HandPath::trajectory(returning,travel,recipe[motion::Duration],brake,speed);
        const double restitution=std::clamp(p.restitution*(.1+2*rebound),0.,.85);
        // The instrument's cavity length and contact friction belong to its
        // shell/material. A performance supplies only the moving-wall path.
        const double geometry=std::clamp(p.widthMs/60.,.4,2.2);
        const double resistance=std::clamp(friction+(p.shape==Shape::Cabasa?.2:0),0.,1.);
        motion.start(path,fill,restitution,resistance,geometry);
        trace=MotionTrace{brake,travel,fill,restitution}.encode();
        const double densityFactor=.14+1.72*fill;
        density=std::clamp(p.particles*densityFactor*57./rate,.022,.84);
        grainEnergy=3.2*(.46+.54*densityFactor)/(motion.count()*sqr(.025));
        if(!remaining){noise.state=seed;head=0;phase=power=color=0;}
        remaining=std::max(remaining,int(rate*(recipe[motion::Duration]*.001+.19)));
        return recipe[motion::Duration];
    }
    double position()const{return motion.travel();}
    double tick(double hard) {
        radiation={};
        if(!remaining) return 0;
        if(!--remaining) { clear(); return 0; }
        if(phase<=0) {
            if(motion.active()) {
                motion.step([&](int,double relative,bool rebound) {
                    const double energy=grainEnergy*sqr(relative);
                    body.v+=relative*body.drive*.3;
                    const double tilt=.45*(std::abs(relative)/.025-.65);
                    deposit(0,energy,tilt-(rebound?.24:0));
                });
            }
            auto& p=arrivals[head];
            power+=p.power;
            color+=p.tone;
            p={}; head=(head+1)%capacity;
            phase+=rate*.0005;
        }
        phase-=1;
        double relative=power>1.e-12?color/power:0;
        double tilt=(hard-.5)*2.35+relative-lastGrip*.90;
        // Raising grip while moving removes energy from unresolved contacts.
        double tight=lastGrip;
        double amp=std::sqrt(power*(1-decay)*(rate/1000.)/density)*(.98-.88*tight);
        power*=decay*grainGrip; color*=decay*grainGrip;
        double force[6];
        for(double& f:force) {
            double r=noise.signedUnit();
            f=std::abs(r)<density ? (r<0?-amp:amp) : 0;
        }
        double out=0;
        for(int i=0;i<bands;++i) {
            double x=(centers[i]-7450)/8100.;
            double tone=std::clamp(1+tilt*x,.09,2.5);
            double impulse=force[i%6]*((i/6)&1?-1:1);
            auto& m=modes[i];
            responseModel.rotate(m.x,m.v,i,m.s);
            double sample=weights[i]*tone*m.step(impulse,shellGrip);
            out+=sample;
            if(centers[i]>5000)radiation.contact+=sample;
            else radiation.shell+=sample;
        }
        responseModel.rotate(body.x,body.v,0,body.s);
        radiation.body=body.step(0,shellGrip)*1.9;
        out+=radiation.body;
        return out;
    }
};
} // namespace semilla
