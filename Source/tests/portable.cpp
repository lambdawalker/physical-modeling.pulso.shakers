// SPDX-License-Identifier: MIT
#define SEMILLA_PORTABLE_UI
#include "Draw.hpp"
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
    for(Canvas v:{Canvas{780,540},Canvas{1451,861},Canvas{2080,1440},Canvas{1040,720}}) {
        Draw(output,p,v);
        auto& im=output.screen;
        assert(im.w==output.pixel(Canvas::width) && im.h==output.pixel(Canvas::height));
        assert(im.w<=v.w && im.h<=v.h);
        assert(p.surface(425,193)==Push && p.surface(604,193)==strokes+Push);
        assert(im[output.pixel(195)][output.pixel(435)]!=im[output.pixel(195)][output.pixel(510)]);
    }
    save("Semilla");
    click(profileBox(0)); assert(p.menu==0);
    Draw(output,p,{1040,720}); save("Profiles");
    click(menuItem(0)); assert(p.menu==-1 && p.values[ModelA]==0);
    for(int i=0;i<16;++i) {
        click(profileBox(0)); click(menuItem(i));
        click(profileBox(1)); click(menuItem(15-i));
        Draw(output,p,{1040,720});
        assert(int(p.values[ModelA])==i && p.surface(406,227)/8==0 && p.surface(634,227)/8==1);
    }
    for(int i=0;i<6;++i) {
        click(kit(i)); Draw(output,p,{1040,720});
        assert(p.values[ModelA]==kits[i].left && p.values[ModelB]==kits[i].right);
        save(kits[i].name);
    }
    click(views[1]);assert(!p.pose.motion);
    click(views[0]);assert(!p.pose.threeD);
    Draw(output,p,{1040,720},true); save("Pads");
    assert(down(flatPad(1))==44);
    p.up(0,0);
    for(int i=0;i<16;++i) {
        assert(down(pad(i))==first+i);
        assert(p.up(0,0)==(i%8==Roll?first+i+keyOff:-1));
        assert(p.letter(keys[i],true)==first+i);
        assert(p.letter(keys[i],true)==-1);
        assert(p.letter(keys[i],false)==(i%8==Roll?first+i+keyOff:-1));
    }
    p.letter('U',true); down(pad(14));
    int released=0;
    p.blur([&](int code){assert(code==keyOff+42 || code==keyOff+50); ++released;});
    assert(released==2);
    auto r=pianoKey(42,p.shift);
    down(r); assert(p.hold(Clock::now()+std::chrono::seconds(1))==42);
    assert(p.up(0,0)==keyOff+42);
    down(r); auto start=p.shift; p.move(r.x-91,r.y,write);
    assert(p.up(r.x,r.y)==-1 && p.shift<start);
    click(views[0]);
    p.down(406,230,false,write); p.move(524,191,write);
    assert(p.up(524,191)==-1 && p.pose.yaw!=0);
    assert(p.wheel(520,220,.5) && p.pose.zoom>1);
    click(views[4]); assert(p.pose.zoom==1 && p.pose.yaw==0);
    std::puts("Portable models, menu, keyboard, pads, focus loss, holds, orbit, zoom and four window sizes passed");
}
