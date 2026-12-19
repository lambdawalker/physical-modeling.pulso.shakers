// SPDX-License-Identifier: MIT
#define SEMILLA_PORTABLE_UI
#include "Draw.hpp"
#include "Engine.hpp"
#include <cassert>
#include <fstream>
#include <string>
using namespace semilla;
int main(int argc,char** argv) {
    Portable output;
    Panel p;
    auto write=[&](int i,float v){ p.feedback(i,v); };
    auto down=[&](Rect r){return p.down(r.cx(),r.cy(),false,write);};
    auto click=[&](Rect r){down(r);return p.up(r.cx(),r.cy());};
    auto save=[&](const char* name) {
        if(argc!=2) return;
        auto& img=output.screen;
        std::ofstream file(std::string(argv[1])+"/"+name+".ppm",std::ios::binary);
        file<<"P6\n"<<img.w<<" "<<img.h<<"\n255\n";
        for(auto rgb:img.data) for(int shift:{16,8,0}) file.put(char(rgb>>shift));
        assert(file.good());
    };
    for(Canvas v:{Canvas{840,600},Canvas{1451,861},Canvas{2240,1600},Canvas{1120,800}}) {
        Draw(output,p,v);
        auto& im=output.screen;
        auto& shortcut=output.font(pm::ui::sizes[pm::ui::mono],pm::ui::mono);
        assert(shortcut.width("I")==shortcut.width("W"));
        assert(im.w==output.pixel(Canvas::width) && im.h==output.pixel(Canvas::height));
        assert(im.w<=v.w && im.h<=v.h);
        assert(p.surface(235,249)==Push && p.surface(414,249)==strokes+Push);
        assert(im[output.pixel(251)][output.pixel(245)]!=im[output.pixel(251)][output.pixel(320)]);
    }
    save("Semilla");
    click(profileBox(0)); assert(p.menu==0);
    Draw(output,p,{1120,800}); save("Profiles");
    click(menuItem(0)); assert(p.menu==-1 && p.values[ModelA]==0);
    for(int i=0;i<16;++i) {
        click(profileBox(0)); click(menuItem(i));
        click(profileBox(1)); click(menuItem(15-i));
        Draw(output,p,{1120,800});
        assert(int(p.values[ModelA])==i && p.surface(216,283)/8==0 && p.surface(444,283)/8==1);
    }
    for(int i=0;i<6;++i) {
        click(pm::ui::profileName); assert(p.menu==2);
        click(kit(int(std::find(order,order+6,i)-order))); Draw(output,p,{1120,800});
        assert(p.values[ModelA]==kits[i].left && p.values[ModelB]==kits[i].right);
        save(kits[i].name);
    }
    auto type=[&](Rect r,const char* value){
        click(r);assert(p.input.active());
        while(*value)p.type(*value++,write);
        p.type(13,write);assert(!p.input.active());
    };
    auto before=p.get(Grip);
    type(pm::ui::dockDial(3,true).value,"33");
    assert(p.get(depthId(Grip))==33&&p.get(Grip)==before);
    type(pm::ui::dockDial(3,true).value,"0");
    assert(p.get(depthId(Grip))==0);
    type(control(PanB).value,"-27");assert(p.values[PanB]==-27);
    type(control(Division).value,"1/16 t"); assert(p.values[Division]==3);
    type(control(Division).value,"16"); assert(p.values[Division]==2);
    type(control(Variation).value,"25");
    type(control(Grip).value,"62");
    type(control(Grip,true).value,"25");
    assert(p.get(depthId(Grip))==25);
    type(control(Grip,true).value,"0");
    assert(p.get(depthId(Grip))==0);
    type(control(PanA).cc,"20");
    assert(controller(p.routes,PanA)==20&&controller(p.routes,Travel)<0);
    click(control(PanA).cc);p.type(127,write);
    assert(controller(p.routes,Travel)==20&&controller(p.routes,PanA)<0);
    click(strip.cell(0));
    click(pm::ui::dockArrow(1));
    assert(down(pm::ui::dockName)==first+Pull);
    p.up(0,0);
    click(views[1]);assert(!p.pose.motion);
    click(views[0]);assert(!p.pose.threeD);
    Draw(output,p,{1120,800},true); save("Pads");
    assert(down(flatPad(1))==44);
    p.up(0,0);
    for(int i=0;i<16;++i) {
        assert(down(pad(i))==first+i);
        assert(p.up(0,0)==(i%8==Roll?first+i+keyOff:-1));
        assert(p.letter(keys[i],true)==first+i);
        assert(p.letter(keys[i],true)==-1);
        assert(p.letter(keys[i],false)==(i%8==Roll?first+i+keyOff:-1));
    }
    assert(p.letter(' ',true)==uiStop);
    p.letter(' ',false);
    int mapping=p.book().base+p.book().keyId(first);
    p.feedback(mapping,pm::play::Route{0,6}.code());
    assert(p.letter(keys[0],true)==first);
    p.feedback(mapping,0);
    assert(p.letter(keys[0],false)==keyOff+first);
    p.letter('U',true); down(pad(14));
    int released=0;
    p.blur([&](int code){assert(code==keyOff+42 || code==keyOff+50); ++released;});
    assert(released==2);
    auto r=p.keyboard().keys[42].rect;
    assert(click(r)==first+Double);
    down(r); assert(p.hold(Clock::now()+std::chrono::seconds(1))==42);
    assert(p.up(0,0)==keyOff+42);
    down(r); auto start=p.shift; p.move(r.x-91,r.y,write);
    assert(p.hold(Clock::now()+std::chrono::seconds(1))<0);
    assert(p.up(r.x,r.y)==-1 && p.shift>start);
    click(views[0]);
    p.down(216,286,false,write); p.move(334,247,write);
    assert(p.up(334,247)==-1 && p.pose.yaw!=0);
    assert(p.wheel(330,276,.5) && p.pose.zoom>1);
    click(views[4]); assert(p.pose.zoom==1 && p.pose.yaw==0);
    // Return to a known patch for the optional screenshot comparison.
    p.load(0,write);
    p.feedback(PanB,defaults[PanB]);
    p.feedback(Grip,defaults[Grip]);
    p.shift=pm::ui::PairPiano{}.shift;
    click(views[1]);
    p.feedback(Variation,0);
    assert(!p.values[Inertia] && !p.enabled(BrakeA));
    click(method(1));
    assert(p.values[Inertia] && p.enabled(BrakeA) && p.enabled(BrakeB));
    type(control(BrakeA).value,"0");type(control(BrakeB).value,"100");
    type(control(BrakeA,true).value,"25");
    assert(p.get(depthId(BrakeA))==25 && p.get(BrakeA)==0);
    type(control(BrakeA,true).value,"0");
    type(control(Grip,true).cc,"22");
    assert(p.assignedCC(BrakeA)==-1 && p.assignedCC(depthId(Grip))==22);
    type(control(BrakeB,true).cc,"22");
    assert(p.assignedCC(depthId(Grip))==-1 && p.assignedCC(depthId(BrakeB))==22);
    type(control(BrakeB).cc,"22");
    assert(p.assignedCC(depthId(BrakeB))==-1);
    assert(controller(p.routes,BrakeB)==22 && controller(p.routes,BrakeA)==-1);
    click(control(BrakeB).cc);p.type(127,write);
    assert(controller(p.routes,BrakeA)==22 && controller(p.routes,BrakeB)==23);
    assert(p.pose.motion);
    Engine e;
    e.set(Inertia,1);e.set(Variation,0);e.set(BrakeB,100);
    Event events[]={{0,3,{0xb9,22,0}},{0,3,{144,36,90}},{0,3,{144,45,90}}};
    float a[64],b[64],*out[]={a,b};
    e.render(out,64,events,3,48000);
    for(int i:std::array<int,4>{HitA,HitB,TraceA,TraceB})p.feedback(i,e.get(i));
    auto moment=Clock::now();
    for(auto& f:p.flashes)f.start=moment-std::chrono::milliseconds(80);
    p.animate(moment);
    assert(p.previews[0].alpha && p.previews[1].alpha);
    assert(p.previews[0].grains.travel()>0 && p.previews[1].grains.travel()<0);
    double x,y,radius;
    assert(p.scene.body(0,x,y,radius) && p.surface(int(x),int(y))==Push);
    Draw(output,p,{1120,800});save("Inertia");
    click(views[0]);Draw(output,p,{1120,800});save("InertiaPads");
    click(views[1]);p.animate(moment);
    assert(!p.previews[0].alpha && !p.previews[1].alpha);
    click(profileBox(0));click(menuItem(0));assert(!p.enabled(BrakeA)&&p.enabled(BrakeB));
    click(control(BrakeA).value);assert(!p.input.active());
    click(control(BrakeA,true).value);assert(!p.input.active());
    click(method(0));assert(!p.values[Inertia] && p.values[BrakeB]==100);
    std::puts("Portable models, menu, keyboard, pads, focus loss, holds, orbit, zoom and four window sizes passed");
}
