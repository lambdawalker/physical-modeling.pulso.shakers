// SPDX-License-Identifier: MIT
#include "Engine.hpp"
#include <cassert>
#include <chrono>
#include <cstdio>
#include <limits>
#include <memory>
#include <vector>
using namespace semilla;
namespace {
struct Take {
    std::array<std::vector<float>,6> data;
    Take(int size) {
        for(auto& x:data) x.resize(size);
    }
    double energy(int ch,int from=0,int end=0) const {
        double sum=0;
        for(int i=from;i<(end?end:int(data[ch].size()));++i) sum+=double(data[ch][i])*data[ch][i];
        return sum;
    }
};
Event hit(unsigned t,int n,int v=104) {return {t,3,{0x90,uint8_t(n),uint8_t(v)}};}
Take render(Patch p,std::vector<Event> score,int length=17280,int block=113,
            bool multi=false,double bpm=120,double rate=48000) {
    Engine e; e.patch=p;
    Take out(length);
    unsigned next=0;
    for(int pos=0;pos<length;pos+=block) {
        float* channels[6];
        for(int c=0;c<6;++c) channels[c]=out.data[c].data()+pos;
        unsigned frames=std::min(block,length-pos);
        std::vector<Event> part;
        while(next<score.size() && score[next].frame<pos+frames) {
            auto event=score[next++]; event.frame-=pos;
            part.push_back(event);
        }
        e.render(channels,frames,part.data(),part.size(),rate,multi,bpm);
    }
    for(auto& channel:out.data) for(float x:channel) assert(std::isfinite(x) && std::abs(x)<=1);
    return out;
}
double diff(const Take& a,const Take& b) {
    double sum=0;
    for(int c:{0,1}) for(unsigned i=0;i<a.data[c].size();++i)
        sum+=std::abs(a.data[c][i]-b.data[c][i]);
    return sum;
}
void checkControls() {
    Patch dry=defaults; dry[Room]=0;
    auto main=render(dry,{hit(0,36)});
    assert(main.energy(0)>main.energy(1) && !main.energy(0,13000));
    for(int i=0;i<count;++i) {
        auto lo=defaults, hi=defaults;
        lo[i]=specs[i].lo; hi[i]=specs[i].hi;
        std::vector<Event> seq={hit(1,42),hit(2500,47)};
        auto a=render(lo,seq); auto b=render(hi,seq);
        double distance=diff(a,b);
        if(!(distance>.01)) std::fprintf(stderr,"Inactive %s\n",specs[i].name);
        assert(distance>.01);
        assert(clean(i,std::numeric_limits<float>::quiet_NaN())==defaults[i]);
    }
    auto fixed=dry;
    fixed[Variation]=0;
    for(auto p:{fixed,dry}) {
        auto a=render(p,{hit(0,36),hit(24000,36)},48000);
        bool same=std::equal(a.data[0].begin(),a.data[0].begin()+24000,a.data[0].begin()+24000);
        assert(same==(p[Variation]==0));
    }
    for(int m=0;m<int(std::size(profiles));++m) {
        auto p=dry; p[ModelA]=m;
        auto firstStroke=render(p,{hit(312,36)});
        assert(!firstStroke.energy(0,0,312) && firstStroke.energy(0,312,3000)>.05);
        assert(firstStroke.energy(0)>render(p,{hit(312,36,38)}).energy(0)*3);
        for(int k=1;k<7;++k)
            assert(diff(firstStroke,render(p,{hit(312,36+k)}))>.12);
        auto cut=render(p,{hit(0,40),hit(1250,43)});
        assert(cut.energy(0,0,1250)>0 && cut.energy(0,1250)==0);
    }
    for(int num:{1,20,21}) {
        Event cc{0,3,{0xb0,uint8_t(num),127}};
        assert(diff(main,render(dry,{cc,hit(0,36)}))>.05);
        assert(diff(main,render(dry,{cc,{0,3,{0xb0,121,0}},hit(0,36)}))==0);
    }
    // An assigned CC acts on the sound while keeping the saved patch intact.
    Engine mapped;
    mapped.set(mapStart+LevelA,44);
    assert(mapped.get(mapStart+LevelA)==44);
    float l[1024],r[1024],*out[]={l,r};
    Event mute[]={{0,3,{0xb0,43,0}},hit(0,36)};
    mapped.render(out,1024,mute,2,48000);
    double quiet=0;
    for(int i=0;i<1024;++i)quiet+=l[i]*l[i];
    assert(mapped.get(LevelA)==defaults[LevelA]);
    mapped.set(mapStart+LevelA,0);
    mapped.activate();
    mapped.render(out,1024,mute,2,48000);
    double loud=0;
    for(int i=0;i<1024;++i)loud+=l[i]*l[i];
    assert(loud>quiet*2);
    std::printf("All %d controls, %zu profiles, eight gestures, MIDI overrides and deterministic variation passed\n",count,std::size(profiles));
}
void phrase() {
    auto p=defaults;
    std::vector<Event> take={hit(19,36),hit(47,44),hit(812,50),{1225,3,{0xb0,1,80}},
                             hit(2038,40),{6000,3,{0xb0,1,0}},hit(13123,50,0),hit(20117,35)};
    auto a=render(p,take,23000,113);
    for(int size:{1,31,256,1024,8192}) assert(diff(a,render(p,take,23000,size))==0);
    assert(a.energy(0,20117)==0);
    auto b=render(p,take,23000,113,true);
    for(int ch:{0,1}) {
        assert(b.energy(ch+4)>0);
        assert(b.energy(ch+2,0,47)==0);
        for(int i=0;i<23000;++i)
            assert(std::abs(a.data[ch][i]-b.data[ch][i]-b.data[ch+2][i]-b.data[ch+4][i])<2e-6);
    }
    p[Room]=0;
    auto a60=render(p,{hit(0,42)},24000,256,false,60.);
    auto a120=render(p,{hit(0,42)},24000,256,false,120.);
    assert(a60.energy(0,6000,11400)<1e-9 && a120.energy(0,6000,11400)>0);
    // Releasing before the second pulse leaves precisely one push. Full-range
    // travel variation changes its decay, so compare the entire waveform.
    auto ended=render(p,{hit(0,42),hit(5100,42,0)},24000);
    assert(diff(ended,render(p,{hit(0,36)},24000))==0);
    auto fixed=p;fixed[Variation]=0;
    assert(render(fixed,{hit(0,42),hit(5100,42,0)},24000).energy(0,11500)==0);
    auto caught=render(p,{hit(0,42),hit(0,50),hit(2600,43)},15000,256,true);
    assert(!caught.energy(0,2600) && caught.energy(2,6000)>0);
    std::puts("Block boundaries, independence, room sum, panic, tempo and note-off passed");
}
Event cc(unsigned frame,int number,int value) {
    return {frame,3,{0xb9,uint8_t(number),uint8_t(value)}};
}
void trajectories(){
    const auto launch=[](int brake,bool pull=false){
        return HandPath::stroke(pull,90/127.,64/127.,brake/127.);
    };
    double widths[128]{};
    for(int brake=0;brake<128;++brake){
        auto path=launch(brake);
        assert(path.steps==80 && path.entry==launch(0).entry);
        GrainMotion motion;
        motion.start(path,.5,.36);
        double cumulative[500]{},power=0;
        int bin=0;
        while(motion.active()){
            assert(bin<500);
            motion.step([&](int,double v,bool rebound){if(!rebound)power+=v*v;});
            cumulative[bin++]=power;
        }
        assert(std::abs(motion.travel()-(.6+.8*64/127.))<1e-12 && power>0);
        auto time=[&](double p){return std::lower_bound(cumulative,cumulative+bin,p*power);};
        widths[brake]=.5*(time(.90)-time(.10));
    }
    assert(widths[0]>1.3*widths[127]);
    std::printf("40 ms at equal travel, primary impact T10-T90 %.1f / %.1f ms\n",widths[0],widths[127]);
    GrainMotion moving;
    moving.start(launch(127),.5,.36);
    for(int i=0;i<22;++i)moving.step([](int,double,bool){});
    double x=moving.location(2);
    moving.start(launch(0,true),.5,.36);
    assert(std::abs(x-moving.location(2))<1e-12);
    int carried=0;
    moving.step([&](int,double v,bool){if(v>0)++carried;});
    assert(carried>0); // An outbound bed meets the wall on the first return step.
    moving.reset();
    moving.start(launch(0,true),.5,.36);
    moving.step([](int,double,bool){assert(false);});
}
void inertia(){
    static_assert(depthStart==36 && Executions::first==60 && studioStart==942 && Inertia==983);
    static_assert(defaults[Inertia]==0 && defaults[BrakeA]==50 && defaults[BrakeB]==50);
    auto classic=defaults;
    classic[Variation]=classic[Room]=0;
    auto p=classic;
    p[Inertia]=1;
    const auto push=hit(17,36,90);
    for(int n:{36,37,44,45,70,82}){
        const int hand=action(n)/8;
        auto note=hit(17,n,90);
        auto a=render(p,{cc(17,22+hand,0),note});
        auto b=render(p,{cc(17,22+hand,127),note});
        auto base=render(p,{note});
        assert(!a.energy(0,0,17) && a.energy(0)>.001 && b.energy(0)>.001);
        assert(diff(a,base)>.01 && diff(b,base)>.01 && diff(a,b)>.01);
        assert(diff(a,render(p,{cc(17,22+hand,0),note,cc(18,22+hand,127)}))==0);
        assert(diff(base,render(p,{cc(0,22+hand,0),cc(13,121,0),note}))==0);
        assert(diff(base,render(p,{cc(0,23-hand,0),note}))==0);
        auto knobs=p;
        knobs[BrakeA+hand]=100;
        assert(diff(b,render(knobs,{note}))==0);
        assert(diff(render(classic,{note}),render(classic,{cc(0,22+hand,127),note}))==0);
    }
    // The original sound still owns other profiles, held rolls, taps,
    // accents, sweeps, and both halves of an automatic double.
    for(int m=0;m<int(std::size(profiles));++m){
        auto off=classic;off[ModelA]=m;
        auto on=off;on[Inertia]=1;
        auto score=std::vector<Event>{push,hit(3500,37)};
        bool changes=diff(render(off,score),render(on,score))>0;
        assert(changes==(m==9||m==10));
    }
    for(int n=38;n<=43;++n)
        assert(!diff(render(classic,{hit(0,n)}),render(p,{hit(0,n)})));
    auto main=render(p,{push});
    assert(!main.energy(0,14000));
    auto grip=render(p,{push,cc(152,1,127),cc(3500,1,0)});
    assert(grip.energy(0)<.25*main.energy(0));
    auto repeats=render(p,{push,hit(14417,36,90)},28800);
    assert(std::equal(repeats.data[0].begin(),repeats.data[0].begin()+14400,
                      repeats.data[0].begin()+14400));
    auto mapped=[&](int number,int route){
        Engine engine;engine.patch=p;
        engine.set(routeFor(route),number+1);
        assert(engine.get(routeFor(route))==number+1);
        Event events[]={cc(0,number,0),push};
        Take out(4096);
        float* channels[]={out.data[0].data(),out.data[1].data()};
        engine.render(channels,4096,events,2,48000);
        assert(engine.get(BrakeA)==50);
        auto path=MotionTrace::decode(unsigned(engine.get(TraceA)));
        if(route==BrakeA)assert(path.brake==0 && out.energy(0)>0);
        else assert(path.brake>.49 && path.travel==0);
    };
    mapped(67,BrakeA);mapped(22,Travel);
    p[Room]=22;
    std::vector<Event> pair={cc(0,22,127),cc(0,23,0),hit(0,36),hit(50,44),hit(750,37),
                             hit(1257,36),hit(1725,43),hit(2100,45),hit(3100,50),hit(10823,35)};
    auto mix=render(p,pair,14000,113,true);
    assert(mix.energy(0)>0 && !mix.energy(0,1725) && mix.energy(2,1725)>0 && mix.energy(4,1725)>0);
    for(int ch=0;ch<6;++ch)assert(!mix.energy(ch,10823));
    for(double rate:{22050.,44100.,48000.,96000.,192000.}){
        auto a=render(p,pair,14000,113,true,120,rate);
        for(int block:{1,64,512,4096})
            assert(a.data==render(p,pair,14000,block,true,120,rate).data);
    }
    for(int id:{120,123}){
        auto stopped=render(p,{push,cc(1650,id,0)});
        assert(stopped.energy(0)>0 && stopped.energy(0,1650)==0);
    }
    std::puts("Inertia routes, reversals, damping, tails, Classic fallback and block sizes passed");
}
void cost() {
    using namespace std::chrono;
    auto group=std::make_unique<std::array<Engine,4>>();
    float a[256],b[256],*out[]={a,b};
    volatile float sink=0;
    for(bool busy:{false,true}) {
        auto start=steady_clock::now();
        for(int j=0;j<1200;++j) for(auto& e:*group) {
            Event both[]={hit(0,42),hit(0,50)};
            e.render(out,256,both,unsigned(busy && j==0)*2,48000);
            sink=sink+a[111];
        }
        double t=duration<double>(steady_clock::now()-start).count();
        std::printf("4 engines, %s, %.2f%% of one core, %zu bytes each, checksum %g\n",
                    busy?"two rolls each":"idle",100*t*48000/(256*1200),sizeof(Engine),double(sink));
    }
}
} // namespace
static void mappedBrake(){
    // A custom right-hand Pull uses the execution travel and the right brake.
    Engine e;
    const pm::play::Route right{1,Pull};
    const int key=Executions::first+pm::play::Book::keys+126;
    const int profile=Executions::first+pm::play::Book::profiles+right.index*pm::play::Book::words;
    e.set(key,right.code());
    e.set(profile+pm::play::X,81); // Stored coordinates are offset by one.
    e.set(profile+pm::play::SpreadX,1);
    e.set(Inertia,1);e.set(Variation,0);
    e.set(BrakeB,50);
    const int depth=depthId(BrakeB);
    e.set(depthMap(depth),72);
    float a[64],b[64],*out[]={a,b};
    auto play=[&](int number,int value){
        Event events[]={cc(0,number,value),hit(1,126)};
        e.render(out,64,events,2,48000);
        assert(!e.get(TraceA)&&e.get(TraceB)>0);
        return MotionTrace::decode(unsigned(e.get(TraceB)));
    };
    auto fixed=play(23,127);
    assert(fixed.brake==1 && std::abs(fixed.travel-80./127)<1e-6);
    assert(play(121,0).brake==64./127);
    bool different=false;
    for(int j=0;j<16;j++){
        double brake=play(71,32).brake;
        assert(brake>=.24 && brake<=.76);
        different|=brake!=64./127;
    }
    assert(different && e.get(depth)==0 && e.get(BrakeB)==50);
    assert(play(121,0).brake==64./127);
    e.set(depth,100);
    e.set(Inertia,0);
    auto note=hit(1,126);
    e.render(out,64,&note,1,48000);
    assert(!e.get(TraceB) && e.get(key)==right.code());
}
static void executionKeys(){
    Engine e;
    pm::play::Route destination{1,0};
    int mapped=Executions::first+pm::play::Book::keys+126;
    e.set(mapped,destination.code());
    assert(e.get(mapped)==destination.code());
    std::vector<float> l(16000),r(16000);float* pair[]={l.data(),r.data()};
    auto event=hit(0,126);e.render(pair,16000,&event,1,48000);
    double energy=0;
    for(int i=0;i<16000;i++)energy+=l[i]*l[i]+r[i]*r[i];
    assert(std::isfinite(energy)&&energy>0);
    e.set(mapped,pm::play::Route{destination.part,6}.code());
    {
        auto on=hit(0,126);e.render(pair,16000,&on,1,48000);
        auto off=hit(0,126,0);e.render(pair,16000,&off,1,48000);
        auto stamp=e.get(HitB);
        for(int j=0;j<3;j++)e.render(pair,16000,&off,0,48000);
        assert(e.get(HitB)==stamp);
    }
    e.set(Executions::first+pm::play::Book::keys+stop,destination.code());
    e.uiCommand.store(uiStop);
    e.render(pair,16000,&event,0,48000);
    for(int i=0;i<16000;i++)assert(!l[i]&&!r[i]);
    e.set(mapped,1);e.activate();
    e.render(pair,16000,&event,1,48000);
    for(int i=0;i<16000;i++)assert(!l[i]&&!r[i]);
}
int main() {
    executionKeys(); mappedBrake();
    checkControls(); phrase(); trajectories(); inertia();
    for(double sr:{22050.,44100.,48000.,96000.,192000.}) {
        for(bool high:{false,true}) {
            auto p=defaults;
            for(int j=0;j<count;++j) p[j]=high?specs[j].hi:specs[j].lo;
            p[Grip]=0; p[LevelA]=p[LevelB]=150;
            std::vector<Event> many;
            for(int i=0;i<96;++i) many.push_back(hit(i*20,36+i%7+(i%2)*8,127));
            render(p,many,32000,63,true,240,sr);
        }
    }
    cost();
}
