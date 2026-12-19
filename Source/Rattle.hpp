// SPDX-License-Identifier: MIT
#pragma once
#include "vendor/pulso/common/include/pm/dsp/modelling.hpp"
#include "Controls.hpp"
#include "Inertia.hpp"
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
    } noise, variation;
    struct Packet { float power=0, tone=0; };
    static constexpr int capacity=1024, bands=std::size(centers);
    std::array<Packet,capacity> arrivals{};
    std::array<pm::dsp::Resonator,bands> modes{};
    std::array<double,bands> weights{};
    pm::dsp::Resonator body;
    int head=0, model=-1, hand=0, remaining=0, follow=0;
    uint32_t seed=1;
    double rate=48000, phase=0, decay=0, power=0, color=0, tapEnergy=0;
    double lastPitch=-100, density=0, lastGrip=0, grainGrip=0, shellGrip=1;
    GrainMotion motion;
    double grainEnergy=0, grainTone=0;
    unsigned trace=0;
    double followLevel=0, latchedGrip=0;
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
        remaining=follow=head=0;
        phase=power=color=tapEnergy=0;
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
        hand=index; rate=sr; rolling=-1; model=-1; lastPitch=-100;
        noise.state=seed=0x58dd31a3u+index*0x274a351u;
        variation.state=seed^0x1c318245u;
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
    bool due() { return follow>0 && --follow==0; }
    double returnSpeed() const {return followLevel;}
    double strike(int stroke,double speed,double fill,double travel,double rebound,double vary,double brake=-1) {
        trace=0;
        if(stroke==Catch) { clear(); rolling=-1; return 0; }
        const auto& p=profiles[model];
        bool chain=p.shape==Shape::Cabasa, net=p.shape==Shape::Net;
        bool basket=p.shape==Shape::Basket;
        bool returning=stroke==Pull;
        double strength=std::pow(speed,1.32)*(1+vary*.14*variation.signedUnit());
        // Vary the physical travel once per gesture, including its return and rebounds.
        travel=pm::dsp::varied(travel,0,1,vary*100,variation.signedUnit());
        double range=.33+1.34*travel;
        double tone=.54*(speed-.85)+.27*vary*variation.signedUnit();
        if(!remaining) {
            head=0; phase=0; power=color=0;
            noise.state=seed^(vary>0 ? variation.bits() : 0);
            if(!noise.state) noise.state=1;
        }
        Random grains{seed+uint32_t(stroke)*0x8048b7u};
        // Interpolate the positions of a settled bed toward a new distribution.
        auto position=[&] { return grains.unit()*(1-vary)+variation.unit()*vary; };
        double densityFactor=.14+1.72*fill;
        int clusters=int(p.particles*densityFactor);
        density=std::clamp(double(clusters)*57./rate,.022,.84);
        double span=p.widthMs*range*(1.15-.18*speed)*(1.25-.5*fill);
        // Sliding contacts span more ridge crossings than loose grain impacts.
        if(chain) span*=1.45;
        else if(p.shape==Shape::Beaded || p.shape==Shape::Egg) span*=1.17;
        else if(p.shape==Shape::Tube || p.shape==Shape::DoubleTube) span*=1.09;
        double b=std::min(.85,p.restitution*(.1+2*rebound));
        // Only explicit Push/Pull gestures opt in. A moving grain reaching
        // a wall deposits its own impulse, including on later rebounds.
        if(brake>=0 && rawhide(model) && (stroke==Push || returning)) {
            auto path=HandPath::stroke(returning,speed,travel,brake);
            motion.start(path,fill,b);
            trace=MotionTrace{brake,travel,fill,b}.encode();
            double velocityScale=sqr(.025);
            grainEnergy=sqr(strength)*(returning?.78*.78:1)*(.46+.54*densityFactor)
                       *3.2/(motion.count()*velocityScale);
            grainTone=tone-(returning?.34:0);
            remaining=std::max(remaining,int(rate*(path.steps*.0005+.19)));
            latchedGrip=lastGrip;
            return path.steps*.5;
        }
        switch(stroke) {
        case Pull: span*=1.23; strength*=.78; tone-=basket?.99:.34; break;
        case Accent: span*=.54; strength*=1.36; tone+=.46; break;
        case Sweep: span*=2.26; strength*=.84; tone-=.24; break;
        case Double: span*=.74; strength*=.96; break;
        case Tap: span*=.33; strength*=.49; tone-=.33; break;
        default: break;
        }
        span=std::clamp(span,6.,224.);
        if(stroke==Double) {
            follow=int(rate*(.044+.065*travel)); followLevel=speed*.92;
        }
        if(stroke==Tap || stroke==Accent) {
            double thump=stroke==Tap?1.35:.17;
            if(net) thump*=1.6;
            body.v+=thump*strength*body.drive;
            tapEnergy+=thump*strength;
        }
        double skew=returning?1-p.skew:p.skew;
        double e=sqr(strength)*(.46+.54*densityFactor)*span/(clusters*48.);
        // First contact at the gesture boundary, then grains in flight.
        deposit(0,e*.30,tone);
        for(int i=0;i<clusters;++i) {
            double u=(position()+position()+position())/3;
            double t=(u<.5 ? 2*u*skew : skew+(2*u-1)*(1-skew));
            double local=tone+.57*(.5-t);
            double v=.4+position();
            double hit=span*1.43*t;
            if(chain) {
                // Ridges sweep past a loop of steel beads in correlated ranks.
                double period=2.8+1.5*travel;
                hit=period*std::round(hit/period)+.95*position();
                v*=.76+.34*std::sin(hit*.24);
            }
            if(net) {
                // Tension in the net draws neighboring beads into the shell.
                hit+=std::floor(4*position())*1.75;
                local-=.3*position();
            }
            double energy=e*v*v;
            deposit(hit,energy,local);
            double gap=(3+15*position())*(.8+travel);
            for(int j=1;j<=3;++j) {
                hit+=gap; gap*=b;
                energy*=b*b;
                deposit(hit,energy,local-.24*j);
            }
        }
        remaining=std::max(remaining,int(rate*(span*.00144+.171)));
        latchedGrip=lastGrip;
        return span;
    }
    double tick(double hard) {
        radiation={};
        if(!remaining) return 0;
        if(!--remaining) { clear(); return 0; }
        if(phase<=0) {
            if(motion.active()) {
                motion.step([&](int,double relative,bool rebound) {
                    const double energy=grainEnergy*sqr(relative);
                    const double tilt=grainTone+.45*(std::abs(relative)/.025-.65);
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
        double tight=std::max(latchedGrip,lastGrip);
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
        double bodyForce=tapEnergy*noise.signedUnit();
        tapEnergy*=.994;
        responseModel.rotate(body.x,body.v,0,body.s);
        radiation.body=body.step(.10*bodyForce,shellGrip)*1.9;
        out+=radiation.body;
        return out;
    }
};
} // namespace semilla
