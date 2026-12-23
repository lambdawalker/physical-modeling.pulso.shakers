// SPDX-License-Identifier: MIT
#pragma once
#include <algorithm>
#include <array>
#include <cmath>

namespace semilla {

// One step is one 0.5 ms bin in Rattle. Velocity is in relative distance
// units per bin. The symmetric speed curve has mean 1/2 for every Brake,
// so the trapezoidal integral covers exactly the requested distance.
struct HandPath {
    int steps=0;
    double exponent=2, entry=0;
    static HandPath trajectory(bool returning,double travel,double duration,double brake,double speed=1) {
        const int ticks=std::max(2,int(std::lround(duration*2)));
        const double distance=1.4*std::clamp(travel,0.,1.)*std::clamp(speed,0.,1.);
        return {ticks,2+6*std::clamp(brake,0.,1.),(returning?-2:2)*distance/ticks};
    }
    static HandPath stroke(bool pull,double speed,double travel,double brake) {
        return trajectory(pull,travel,42,brake,speed);
    }
    double velocity(int step) const {
        if(step<=0)return entry;
        if(step>=steps)return 0;
        return entry/(1+std::pow(double(step)/(steps-step),exponent));
    }
};

// A latched, display-only description of the played stroke. A zero word
// denotes Classic. The remaining integers fit exactly in one float.
struct MotionTrace {
    double brake, travel, fill, bounce;
    unsigned encode()const{
        auto bits=[](double x,int n){return unsigned(std::lround(x*n));};
        return 1+(bits(brake,127)|(bits(travel,127)<<7)|(bits(fill,31)<<14)|(bits(bounce,31)<<19));
    }
    static MotionTrace decode(unsigned word){
        if(!word)return {};
        --word;
        return {(word&127)/127.,((word>>7)&127)/127.,((word>>14)&31)/31.,(word>>19)/31.};
    }
};

// Each packet stands for a group of grains. Position is relative to the
// shell, velocity is in the room frame. A reversal changes only the hand,
// so packets still heading out can meet the returning wall.
class GrainMotion {
    struct Group {
        double x=0,v=0,width=0,drag=0;
        bool landed=false;
    };
    std::array<Group,48> groups{};
    HandPath path{};
    int elapsed=0, size=0;
    double hand=0,rest=0,position=0;
public:
    bool active() const {return size>0;}
    double travel() const {return position;}
    int count() const {return size;}
    double location(int i) const {return groups[i].x/groups[i].width;}
    void reset(){size=0;elapsed=0;hand=position=0;path={};}

    void start(HandPath stroke,double fill,double rebound,double friction=.4,double geometry=1) {
        const int prior=size;
        size=12+int(36*fill);
        path=stroke;elapsed=0;hand=path.entry;position=0;rest=rebound;
        for(int i=0;i<size;++i) {
            auto& g=groups[i];
            // Stratified clearances and different lengths through the oval.
            // The groups remain identifiable as Fill changes between notes.
            double u=std::fmod(.5+i*.61803398875,1.);
            double width=geometry*(.68-.32*fill)*(.7+.55*std::fmod(i*.41421356,1.));
            if(i>=prior) {
                double gap=(.0001+.48*u*u*u)*width;
                g.x=hand>0?width-gap:gap;
                g.v=hand;
            } else {
                g.x*=width/g.width;
            }
            g.width=width;
            g.drag=std::exp(-(.001+.018*friction)*(.6+.8*std::fmod(.34+i*.754877666,1.)));
            g.landed=false;
        }
    }
    template<class Contact>
    double step(Contact contact) {
        if(!size)return 0;
        double dragLoss=0;
        double before=hand;
        hand=path.velocity(++elapsed);
        double dx=.5*(before+hand);
        position+=dx;
        bool moving=elapsed<path.steps;
        for(int i=0;i<size;++i) {
            auto& g=groups[i];
            g.x+=g.v-dx;
            const double slip=g.v-hand;
            double relative=slip*g.drag;
            dragLoss+=slip*slip-relative*relative;
            if((g.x>=g.width && relative>0) || (g.x<=0 && relative<0)) {
                // Moving-wall collision. No additional scheduled rebound.
                if(std::abs(relative)>.00025) {
                    contact(i,relative,g.landed);
                    g.landed=true;
                }
                relative*=-rest;
            }
            g.x=std::clamp(g.x,0.,g.width);
            g.v=hand+relative;
            if(!hand && std::abs(g.v)<.00025)g.v=0;
            moving|=g.v!=0;
        }
        // Bound the last slow flights and end in a repeatable settled bed.
        if(!moving || elapsed>=path.steps+340)size=0;
        return dragLoss;
    }
};
} // namespace semilla
