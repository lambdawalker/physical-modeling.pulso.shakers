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
// Half-millisecond steps bound the work to at most 48 particle groups.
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
    struct Packet {
        float power=0,tone=0;
        void add(double energy,double tilt) {
            power+=float(energy);
            tone+=float(energy*tilt);
        }
    };
    // A collision can transfer energy through neighbouring seeds or along
    // rows of beads. Each stage releases a fraction of what it holds every
    // half millisecond. Carry the spectral moment with the energy so a new
    // stroke cannot recolour the previous one.
    struct Scatter {
        std::array<Packet,3> stages{};
        float fraction=0;
        void setTime(double ms) {fraction=float(1-std::exp(-.5/ms));}
        void excite(double energy,double tilt) {stages.front().add(energy,tilt);}
        void advance(Packet& output,float retention) {
            Packet incoming{};
            for(auto& stage:stages){
                const Packet released{stage.power*fraction,stage.tone*fraction};
                stage.power=(stage.power-released.power+incoming.power)*retention;
                stage.tone=(stage.tone-released.tone+incoming.tone)*retention;
                if(stage.power<1.e-22f)stage={};
                incoming=released;
            }
            output.power+=incoming.power;
            output.tone+=incoming.tone;
        }
    };
    static constexpr int bands=std::size(centers);
    // Mean stage times (ms), grain path and energy transfer. A loose
    // bed rolls after impact. Braking pulls the net against the gourd
    // but lifts the grains in the two enclosed hide shells.
    struct Bed {
        double fast,slow,slide,clearance,tuning;
        double prompt,promptChange,quick,quickChange;
        double slidingWork,dragWork,speedExponent,brakeExponent,tilt;
        double slideDamping,compression,tiltExponent;
    };
    static constexpr Bed large{5.7774,9.2269,27.8221,.9579,.9465,
        .0581,-.0293,.3365,-.0871,.974,.098,.5141,-.6083,.0047,
        .3729,.2732,-.1038};
    static constexpr Bed medium{7.04,9.68,25.24,1.010,.952,
        .043,-.002,.546,-.153,1.506,.095,1.23,-.989,.409,
        0,0,0};
    static constexpr Bed beadedNet{6.8341,19.7062,35.5468,1.2011,1.0273,
        .0064,.0705,.01,.7553,1.1158,.2225,.518,-.3519,-.2926,
        .2911,.1831,.2066};
    const Bed* bed=nullptr;
    double work=1;
    Scatter fast,slow,sliding;
    bool scatter=false,net=false;
    double tension=0,slidingLoad=0;
    float retention=1;
    std::array<pm::dsp::Resonator,bands> modes{};
    std::array<double,bands> weights{};
    pm::dsp::Resonator body;
    int model=-1, remaining=0;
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
    void contact(Packet& direct,double relative,bool rebound) {
        const double energy=grainEnergy*sqr(relative);
        const double speed=std::abs(relative);
        body.v+=relative*body.drive*(net?.10+4.65*tension:.3);
        if(!scatter){
            direct.add(energy,.45*(speed/.025-.65)-(rebound?.24:0));
            return;
        }
        // Hard impacts mobilise more of the bed and shorten rolling times.
        // The net spreads motion further until braking draws it tight.
        const double force=std::min(1.,speed/.013);
        const double tilt=(force-.48)*.98-(rebound?.24:0)+bed->tilt*tension;
        const double prompt=bed->prompt+bed->promptChange*tension;
        const double quick=std::clamp(bed->quick*(net?1.:force)+bed->quickChange*tension,0.,1.);
        const double audible=energy*(.48+.82*force)*work;
        direct.add(audible*prompt,tilt+.10);
        fast.excite(audible*(1-prompt)*quick,tilt);
        slow.excite(audible*(1-prompt)*(1-quick),tilt-.09);
    }
    void clear() {
        motion.reset();
        trace=0;
        remaining=0;
        phase=power=color=0;
        fast.stages={};
        slow.stages={};
        sliding.stages={};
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
            net=profile.shape==Shape::Net;
            scatter=net||profile.shape==Shape::Hide;
            bed=net?&beadedNet:id==9?&large:&medium;
            if(scatter)ratio*=bed->tuning;
            for(int i=0;i<bands;++i) {
                tune(modes[i],centers[i]*ratio,(110+.098*centers[i])*ratio);
                weights[i]=profile.weights[i];
            }
            double hz=net?91:profile.shape==Shape::Basket?410:
                      profile.shape==Shape::Tube?930:profile.shape==Shape::Egg?1270:
                      profile.shape==Shape::Cabasa?740:profile.shape==Shape::DoubleTube?1090:
                      profile.shape==Shape::Mini?980:profile.shape==Shape::Beaded?630:
                      id==9?328:486;
            tune(body,hz*ratio,net?5.5:profile.shape==Shape::Tube?47:89);
            // Body impulses arrive on the fixed grain clock. Match their
            // energy per second to the sample-rate-scaled noise excitation.
            if(scatter)body.drive*=std::sqrt(rate/48000.);
        }
        lastGrip=grip;
        if(scatter)retention=float(std::exp(-grip*118*.0005));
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
        const double geometry=std::clamp(p.widthMs*(scatter?bed->clearance:1.)/60.,.4,2.2);
        const double resistance=std::clamp(friction+(p.shape==Shape::Cabasa?.2:0),0.,1.);
        motion.start(path,fill,restitution,resistance,geometry);
        if(scatter){
            // Peak slope of the hand's velocity curve, in distance per bin².
            const double deceleration=std::abs(path.entry)*path.exponent/path.steps;
            tension=std::clamp((deceleration-.0009)*1450.,0.,1.);
            const double mobility=std::clamp(1+.42*(restitution-p.restitution)-.5*(resistance-.4),.55,1.45);
            // At low deceleration the moving bed rubs along the wall. Its
            // travel increases frictional loss. A sharp stop lifts it free.
            const double loose=1/(1+sqr(deceleration/.00018));
            const double sweep=std::clamp(travel*speed,0.,1.)*loose;
            const double load=sweep*resistance;
            sliding.setTime(bed->slide*mobility*std::exp(-bed->slideDamping*sweep));
            // A restrained impact compresses the bed and shortens the path
            // through neighbouring grains without shortening the hand motion.
            const double transit=mobility*std::exp(-bed->compression*tension*(1-speed));
            fast.setTime(bed->fast*transit);
            slow.setTime(bed->slow*transit);
            work=std::pow(std::max(.1,speed)/.78,bed->speedExponent+
                          bed->brakeExponent*tension+bed->tiltExponent*loose);
            slidingLoad=.00011*motion.count()*load*bed->slidingWork;
        }
        trace=MotionTrace{brake,travel,fill,restitution}.encode();
        const double densityFactor=.14+1.72*fill;
        density=std::clamp(p.particles*densityFactor*57./rate,.022,.84);
        grainEnergy=3.2*(.46+.54*densityFactor)/(motion.count()*sqr(.025));
        if(!remaining){noise.state=seed;phase=power=color=0;}
        remaining=std::max(remaining,int(rate*(recipe[motion::Duration]*.001+(net?.5:.19))));
        return recipe[motion::Duration];
    }
    double position()const{return motion.travel();}
    double tick(double hard) {
        radiation={};
        if(!remaining) return 0;
        if(!--remaining) { clear(); return 0; }
        if(phase<=0) {
            Packet p;
            if(motion.active()) {
                const double before=motion.travel();
                const double dragLoss=motion.step([&](int,double relative,bool rebound) {
                    contact(p,relative,rebound);
                });
                if(scatter){
                    // Side friction does work only over actual displacement.
                    // Relative drag between moving grains can persist at rest.
                    const double slide=slidingLoad*std::abs(motion.travel()-before);
                    sliding.excite(grainEnergy*(slide+bed->dragWork*dragLoss),-.24);
                }
            }
            if(scatter){
                fast.advance(p,retention);
                slow.advance(p,retention);
                sliding.advance(p,retention);
            }
            power+=p.power;
            color+=p.tone;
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
