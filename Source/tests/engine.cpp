// SPDX-License-Identifier: MIT
#include "Engine.hpp"
#include <cassert>
#include <cstdio>
#include <functional>
#include <limits>
#include <vector>
using namespace semilla;
using Setup=std::function<void(Engine&)>;
struct Take {
    std::vector<float> left,right;
    explicit Take(int n):left(n),right(n){}
    double energy(int begin=0)const{double x=0;for(unsigned i=begin;i<left.size();++i)x+=left[i]*left[i]+right[i]*right[i];return x;}
};
Event hit(unsigned at,int note=36,int velocity=104){return {at,3,{0x90,uint8_t(note),uint8_t(velocity)}};}
Take render(Setup setup={},std::vector<Event> events={hit(0)},int length=24000,int block=113,double rate=48000){
    Engine e;if(setup)setup(e);Take t(length);unsigned next=0;
    for(int pos=0;pos<length;pos+=block){
        unsigned frames=std::min(block,length-pos);float* channels[]={t.left.data()+pos,t.right.data()+pos};
        std::vector<Event> current;
        while(next<events.size()&&events[next].frame<pos+frames){auto v=events[next++];v.frame-=pos;current.push_back(v);}
        e.render(channels,frames,current.data(),current.size(),rate);
    }
    for(auto* c:{&t.left,&t.right})for(float x:*c)assert(std::isfinite(x)&&std::abs(x)<=1);
    return t;
}
double difference(const Take& a,const Take& b){double d=0;for(unsigned i=0;i<a.left.size();++i)d+=std::abs(a.left[i]-b.left[i])+std::abs(a.right[i]-b.right[i]);return d;}
void controls(){
    const auto base=render();assert(base.energy()>1e-6&&base.energy(14000)==0);
    for(int id:std::array<int,14>{PitchA,FillA,PanA,LevelA,PitchB,FillB,PanB,LevelB,Hardness,Bounce,Master,ModelA,ModelB,motion::Friction}){
        auto take=[&](bool high){return render([&](Engine& e){e.set(id,id==motion::Friction?(high?100:0):(high?specs[id].hi:specs[id].lo));},{hit(0),hit(113,44)});};
        const double d=difference(take(false),take(true));
        if(d<=1e-5)std::fprintf(stderr,"Inactive retained control %d\n",id);
        assert(d>1e-5);
    }
    for(unsigned id=0;id<total;++id)if(retired(id)){
        const auto a=render([&](Engine& e){e.set(id,0);});
        const auto b=render([&](Engine& e){e.set(id,100);});
        assert(difference(a,b)==0); // Reserved automation cannot revive retired DSP.
    }
    const std::vector<Event> controlled={{0,3,{0xb0,21,127}},hit(0)};
    assert(difference(render({},controlled),render([](Engine& e){e.set(depthMap(depthId(Travel)),22);},controlled))==0);
    for(int id=0;id<count;++id)assert(clean(id,std::numeric_limits<float>::quiet_NaN())==defaults[id]);
    for(int model=0;model<int(std::size(profiles));++model){
        auto setup=[&](Engine& e){e.set(ModelA,model);};
        auto loud=render(setup),soft=render(setup,{hit(0,36,38)});
        assert(loud.energy()>soft.energy()*2&&soft.energy()>0);
        for(int recipe=0;recipe<7;++recipe)assert(render(setup,{hit(0,36+recipe)}).energy()>0);
    }
    std::puts("Retained controls respond; retired controls are inert; all measured shells use motion");
}
void motionPhysics(){
    for(double duration:{10.,42.,130.,400.})for(double brake:{0.,.5,1.})for(bool returning:{false,true}){
        auto path=HandPath::trajectory(returning,.7,duration,brake,.8);
        double integral=0,previous=path.velocity(0);
        for(int i=1;i<=path.steps;++i){double v=path.velocity(i);integral+=.5*(previous+v);previous=v;}
        assert(std::abs(integral-(returning?-1:1)*1.4*.7*.8)<1e-10);
        GrainMotion grains;grains.start(path,.5,.4,.4);int impacts=0;
        for(int i=0;grains.active();++i){assert(i<1200);grains.step([&](int,double v,bool){assert(std::isfinite(v));impacts++;});}
        assert(impacts>0);
    }
    for(int field:{motion::Direction,motion::Travel,motion::Duration,motion::Brake,motion::Grip,motion::Repeat,motion::Period,motion::Velocity}){
        auto take=[&](bool high){return render([&](Engine& e){e.set(motion::id(0,motion::Fixed),2);if(field==motion::Period)e.set(motion::id(0,motion::Repeat),3);e.set(motion::id(0,field),float((high?motion::specs[field].hi:motion::specs[field].lo)+1));});};
        assert(difference(take(false),take(true))>1e-5);
    }
    auto single=render({}, {hit(0)},24000);
    auto released=render({}, {hit(0,42),hit(4000,42,0)},24000);
    assert(difference(single,released)==0);
    assert(render({}, {hit(0,42)},24000).energy(16000)>0);
    auto damper=render({}, {hit(0),{200,3,{0xb0,1,127}}});assert(damper.energy()<single.energy());
    for(int panic:{120,123})assert(render({}, {hit(0),{2000,3,{0xb0,uint8_t(panic),0}}}).energy(2000)==0);
    std::puts("Trajectory distance integral, collisions, duration, held repetition, grip and panic passed");
}
// The dry references have a cloud of contacts, a shorter, brighter hard
// stroke, and a low gourd note only under substantial net tension.
double spreadMs(const Take& t,double rate){
    double total=t.energy(),sum=0;
    int start=-1;
    for(unsigned i=0;i<t.left.size();++i){
        sum+=t.left[i]*t.left[i]+t.right[i]*t.right[i];
        if(start<0&&sum>=.1*total)start=int(i);
        if(sum>=.9*total)return (int(i)-start)*1000./rate;
    }
    return 0;
}
double brightness(const Take& t){
    double d=0;
    for(unsigned i=1;i<t.left.size();++i){
        double x=t.left[i]-t.left[i-1];
        d+=x*x;
    }
    return 2*d/t.energy();
}
double gourdShare(const Take& t,double rate){
    // Energy projected onto the measured 90 Hz cavity region, first 100 ms.
    double x=0,y=0;
    int n=int(rate*.1);
    for(int i=0;i<n;++i){
        double phase=2*std::numbers::pi*90*i/rate;
        x+=t.left[i]*std::cos(phase);
        y+=t.left[i]*std::sin(phase);
    }
    return 4*(x*x+y*y)/(n*t.energy());
}
void measuredContacts(){
    for(int model:{9,10,13}){
        auto setup=[&](Engine& e){e.set(ModelA,model);e.set(PanA,0);};
        auto ordinary=render(setup,{hit(0,36,71)});
        double width=spreadMs(ordinary,48000);
        auto soft=render(setup,{hit(0,36,29)}),hard=render(setup,{hit(0,36,113)});
        std::printf("Shell %d central 80%% %.1f ms, brightness %.2f to %.2f\n",
                    model,width,brightness(soft),brightness(hard));
        assert(model==13 ? width>48&&width<110 : width>20&&width<46);
        assert(brightness(hard)>brightness(soft)*1.12);
        assert(hard.energy()>soft.energy()*9);
        // During a long sweep grains still rub against each other between
        // impacts. The broad strokes should not collapse to a quiet click.
        auto sweep=render(setup,{hit(0,39,71)});
        assert(spreadMs(sweep,48000)>60&&sweep.energy()>.13*ordinary.energy());
        assert(sweep.energy(4800)>sweep.energy()*.15);
        // The host enables Player. Its position scatter must never start
        // sliding from a stationary, fully gripped recipe on either hand.
        for(int note:{43,51}){
            auto stopped=render([&](Engine& e){
                setup(e);e.set(ModelB,model);
                e.studio.options.setup(pm::model::grain,0,false);
            },{hit(0,note,108)});
            assert(stopped.energy()==0);
        }
        auto held=render(setup,{hit(0,36,71),{1536,3,{0xb0,1,127}},{2400,3,{0xb0,1,0}}});
        assert(ordinary.energy(2400)>0&&held.energy(2400)<.25*ordinary.energy(2400));
        for(double rate:{44100.,48000.,96000.}){
            auto accent=render(setup,{hit(0,38,85)},int(rate*.32),127,rate);
            assert(spreadMs(accent,rate)<width);
            if(model==13){
                assert(gourdShare(accent,rate)>.025&&gourdShare(accent,rate)<.28);
                assert(gourdShare(ordinary,48000)<.01);
            }
        }
    }
}
void transactions(){
    std::array<float,motion::storageEnd> data{};
    const auto book=[&]{return motion::book(data.data(),data.data()+motion::first);};
    motion::Draft d;d.load(book(),36,0);const auto before=data;
    d.edit(motion::Travel,81);d.copy=true;d.name="Forward close";
    assert(data==before);assert(d.save(book(),[&](int i,float v){data[i]=v;}));
    assert(book().route(36).index==8&&book().route(44).index==0);
    assert(book().recipe(8)[motion::Travel]==81&&book().recipe(0)[motion::Travel]==50);
    d.load(book(),44,1);d.copy=true;d.name="Forward close";auto snapshot=data;
    assert(!d.save(book(),[&](int i,float v){data[i]=v;})&&data==snapshot);
    d.copy=false;d.name="Shared forward";d.edit(motion::Duration,175);
    int count=0;d.affected(book(),[&](int,int,int){count++;});assert(count>1);
    assert(d.save(book(),[&](int i,float v){data[i]=v;}));assert(book().recipe(0)[motion::Duration]==175);
    // Once materialized, the legacy gesture/colour/material words cannot change it.
    const int old=Executions::first+pm::play::Book::profiles;
    data[old+pm::play::Gesture]=Accent+1;data[old+pm::play::X]=9;data[old+pm::play::Y]=127;data[old+pm::play::Release]=100;
    assert(book().recipe(0)[motion::Travel]==50&&book().recipe(0)[motion::Duration]==175);
    d.load(book(),44,1);d.copyLayout=true;d.layoutName="My layout";assert(d.save(book(),[&](int i,float v){data[i]=v;}));
    assert(book().layout()==5&&book().route(36).index==8);
    Engine e;float l[1],r[1],*out[]={l,r};e.render(out,1,static_cast<Event*>(nullptr),0,48000);
    std::vector<float> saved;for(int i=0;i<motion::storageEnd;++i)saved.push_back(e.get(i));
    motion::Audition a;a.recipe.set(motion::Travel,99);e.drafts.push(a);e.render(out,1,static_cast<Event*>(nullptr),0,48000);
    for(int i=0;i<motion::storageEnd;++i)if(!outputId(i)&&!motion::output(i))assert(e.get(i)==saved[i]);
    auto note=hit(0,41);e.render(out,1,&note,1,48000);assert(e.get(motion::NoteA)==42&&e.get(motion::NoteB)==0);
    e.drafts.push(a);e.render(out,1,static_cast<Event*>(nullptr),0,48000);assert(e.get(motion::NoteA)==0);
    auto audition=[&](bool overrides){
        Engine model;Take audio(4096);float* channels[]={audio.left.data(),audio.right.data()};
        Event cc[]={{0,3,{0xb0,1,127}},{0,3,{0xb0,102,127}},{0,3,{0xb0,103,127}}};
        model.render(channels,1,cc,overrides?3:0,48000);model.drafts.push(a);
        model.render(channels,4096,static_cast<Event*>(nullptr),0,48000);return audio;
    };
    assert(difference(audition(false),audition(true))==0); // Live channel overrides never leak into draft audition.
    auto returning=[](bool preview){
        Engine model;Take audio(16000);float* channels[]={audio.left.data(),audio.right.data()};
        model.render(channels,1,static_cast<Event*>(nullptr),0,48000);
        auto midi=hit(0,first+Double,108);
        if(preview){motion::Audition draft;draft.recipe=motion::factory(Double);model.drafts.push(draft);}
        model.render(channels,16000,&midi,preview?0:1,48000);return audio;
    };
    assert(difference(returning(false),returning(true))==0);
    std::puts("Shared/copy drafts, duplicate rejection, migration, layout copy and isolated audition passed");
}
int main(){
    static_assert(depthStart==36&&Executions::first==60&&studioStart==942&&Inertia==983);
    controls();motionPhysics();measuredContacts();transactions();
    const std::vector<Event> events={hit(19),hit(47,44),hit(812,42),{1225,3,{0xb0,1,80}},hit(2038,40),{6000,3,{0xb0,1,0}},hit(13123,42,0),hit(20117,35)};
    for(double rate:{22050.,44100.,48000.,96000.,192000.}){
        auto a=render({},events,23000,113,rate);
        for(int block:{1,31,256,1024,8192})assert(difference(a,render({},events,23000,block,rate))==0);
        assert(a.energy(20117)==0);
    }
    std::puts("Sample-rate stress and sample-exact block invariance passed");
}
