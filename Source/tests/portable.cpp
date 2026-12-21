// SPDX-License-Identifier: MIT
#define SEMILLA_PORTABLE_UI
#define PULSO_BROWSER_UI
#include "Draw.hpp"
#include "Engine.hpp"
#include <cassert>
#include <fstream>
#include <string>
using namespace semilla;
int main(int argc,char** argv) {
    // Software/Cairo use premultiplied overlays and match WebGL source-over.
    constexpr unsigned backdrop=0xff10161a,foreground=0xfffbb168;
    unsigned pixel=0;
    double expected[3]={double(backdrop&255),double((backdrop>>8)&255),double((backdrop>>16)&255)};
    for(int layer=0;layer<2;++layer){
        pixel=scenePattern(pixel,foreground);assert((pixel>>24)<255);
        auto composed=sceneOver(pixel,backdrop);
        for(int c=0;c<3;++c){
            int shift=8*c;expected[c]=((foreground>>shift)&255)*(48./255)+expected[c]*(207./255);
            assert(((pixel>>shift)&255)<=(pixel>>24));
            assert(std::abs(double((composed>>shift)&255)-expected[c])<3);
        }
    }
    assert(sceneOver(0,backdrop)==backdrop&&sceneOver(foreground,backdrop)==foreground);
    // The shared pair microphone uses the DSP's centimetre envelope. Shell
    // drawings are approximate, but capsule distance and orientation are exact.
    {
        Panel mic;
        namespace fx=pm::dsp::studio;
        auto verify=[&] {
            const auto recording=mic.studioPanel.values;
            const auto primary=mic.studioPanel.pair();
            mic.cameraChanged();
            for(int b=0;b<2;++b){
                const auto placement=recording.place(0,b);
                const auto& proxy=mic.pose.pickup[b];
                const bool active=placement.type()!=0||(!b&&mic.studioPanel.options.enabled(pm::model::sources));
                assert(proxy.active==active);
                if(!active)continue;
                const auto& s=recording.slot[0];
                pm::acoustic::Capsule capsule(placement,b?s[fx::angleB]:primary.angle);
                for(int hand=0;hand<2;++hand){
                    const auto scene=pm::acoustic::shaker(hand,false,.5);
                    const double cm=b?s[fx::cmB]:primary.distance;
                    const auto point=capsule.radial*((capsule.surface(scene.half)+cm)*10);
                    assert(std::abs(proxy.position.x-point.x)<.0002&&std::abs(proxy.position.y-point.y)<.0002&&std::abs(proxy.position.z-point.z)<.0002);
                }
                assert(std::abs(proxy.axis.x-capsule.back.x)<1e-6&&std::abs(proxy.axis.y-capsule.back.y)<1e-6&&std::abs(proxy.axis.z-capsule.back.z)<1e-6);
                assert(std::abs(proxy.across.x-capsule.across.x)<1e-6&&std::abs(proxy.across.y-capsule.across.y)<1e-6&&std::abs(proxy.across.z-capsule.across.z)<1e-6);
                assert(proxy.pattern==std::max(1,placement.type()));
            }
            for(int i=0;i<int(fx::count+fx::extension(2));++i)
                assert(recording.get(i)==mic.studioPanel.values.get(i));
        };
        verify();
        assert(mic.pose.pickup[0].position.y==0&&std::abs(mic.pose.pickup[0].position.z-300)<1e-5);
        mic.studioPanel.options.v[pm::model::sources]=0;verify();
        assert(!mic.pose.pickup[0].active&&!mic.pose.pickup[1].active);
        auto& s=mic.studioPanel.values.slot[0];
        s[fx::polarB]=3;verify();assert(!mic.pose.pickup[0].active&&mic.pose.pickup[1].active);
        s[fx::polarA]=2;
        for(float cm:{4.f,24.f,120.f}){
            mic.studioPanel.values.set(fx::distance,cm);
            s[fx::cmB]=cm;s[fx::azA]=-47;s[fx::elA]=65;s[fx::backA]=1;
            s[fx::azB]=83;s[fx::elB]=-35;s[fx::angleB]=72;
            verify();
        }
    }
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
    // Scene audition follows the actual mesh/depth for either hand and every shell.
    // It uses the isolated motion recipe without creating a hit-position field.
    const auto sceneBank=p.canonical;
    for(int model=0;model<16;++model)for(int hand=0;hand<2;++hand){
        p.feedback(ModelA+hand,model);
        p.keyEditor.choose(first+hand*strokes,hand);p.keyEditor.ensure(p.book());
        auto schema=p.book().schema(hand);assert(schema.sceneAudition&&!schema.hasPosition());
        p.keyEditor.draft.edit(motion::Travel,77);
        p.keyEditor.draft.edit(motion::Direction,1);
        p.keyEditor.sceneEdit=true;p.pose.threeD=false;
        p.pose.yaw=model%3*.33f;p.pose.pitch=.14f+(model%2)*.2f;
        p.pose.pan.x=hand?12:-12;p.pose.pan.y=4;p.pose.zoom=.9f;
        Draw(output,p,{1120,800});assert(p.pose.threeD&&p.selected==hand);
        auto& guide=p.keyEditor.guide;assert(guide.part==hand);
        int hitX=-1,hitY=-1,missX=-1,missY=-1,count=0;
        for(int y=viewport.y;y<viewport.y+viewport.h;y+=3)for(int x=viewport.x;x<viewport.x+viewport.w;x+=3){
            auto hit=guide.at(x,y);
            if(hit.face>=0){hitX=x;hitY=y;++count;}
            else {missX=x;missY=y;}
        }
        assert(count>40&&hitX>=0&&missX>=0);
        art::Mesh reference;reference.build(p.pose);
        for(int y=viewport.y+10;y<viewport.y+viewport.h;y+=29)for(int x=viewport.x+10;x<viewport.x+viewport.w;x+=29){
            const int region=pm::ui::pick(reference,float(x+.5-viewport.cx()),float(viewport.cy()-y-.5));
            assert((guide.at(x,y).face>=0)==(region>=0&&region/strokes==hand));
        }
        const auto recipe=p.keyEditor.draft.recipe;
        const bool dirty=p.keyEditor.draft.dirty;
        assert(p.down(hitX,hitY,false,write)==-1&&p.keyEditor.audition);
        assert(p.keyEditor.drag==-1&&p.up(hitX,hitY)==-1);
        p.keyEditor.audition=false;
        p.down(missX,missY,false,write);p.up(missX,missY);assert(!p.keyEditor.audition);
        assert(std::equal(std::begin(recipe.v),std::end(recipe.v),std::begin(p.keyEditor.draft.recipe.v))&&p.keyEditor.draft.dirty==dirty);
        assert(p.canonical==sceneBank);
        if(model==0&&hand==0){
            save("ExecutionScene");
            // The native adapters route middle gestures before the draft handler.
            auto camera=[&](bool shift,bool ctrl){
                auto oldPose=p.pose;
                assert(p.studioPanel.mouse(p.micStrip(),p.stripVisible(),p.pose.threeD,300,260,true,true,shift,ctrl,write));
                assert(p.studioPanel.move(p.pose,320,280,write));p.cameraChanged();
                assert(p.studioPanel.mouse(p.micStrip(),p.stripVisible(),p.pose.threeD,320,280,false,true,shift,ctrl,write));
                if(ctrl)assert(p.pose.zoom!=oldPose.zoom);
                else if(shift)assert(p.pose.pan.x!=oldPose.pan.x&&p.pose.pan.y!=oldPose.pan.y);
                else assert(p.pose.yaw!=oldPose.yaw&&p.pose.pitch!=oldPose.pitch);
                assert(!p.keyEditor.audition&&std::equal(std::begin(recipe.v),std::end(recipe.v),std::begin(p.keyEditor.draft.recipe.v))&&p.canonical==sceneBank);
            };
            camera(false,false);camera(true,false);camera(false,true);
            float zoom=p.pose.zoom;assert(!p.keyEditor.scroll(300,260,1,false,false,p.book()));
            assert(p.wheel(300,260,1)&&p.pose.zoom!=zoom&&!p.keyEditor.audition);
            // HTML captures this same mesh, and must rebuild the same hit guide.
            const auto pixels=output.screen.data;
            p.keyEditor.guide.clear();pm::ui::browser::sceneOnly=true;
            Draw(output,p,{1120,800});pm::ui::browser::sceneOnly=false;
            assert(p.keyEditor.guide.part==hand&&!p.keyEditor.guide.pixels.empty());
            assert(!pm::ui::browser::vertices.empty()&&output.screen.data==pixels);
        }
        p.keyEditor.cancel();
    }
    p.pose.resetView();p.cameraChanged();
    // Shared material controls remain native and typed values use the same IDs.
    auto type=[&](Rect r,const char* value){click(r);for(const char* c=value;*c;++c)p.type(*c,write);p.type(13,write);};
    type(control(Hardness).value,"63");assert(p.get(Hardness)==63);
    type(control(Travel).value,"72");assert(p.get(motion::Friction)==72);
    for(int id:{Travel,Grip,Variation,Division,Room})assert(!p.enabled(id));
    p.keyEditor.choose(36,0);p.keyEditor.ensure(p.book());
    const auto old=p.canonical;const auto depths=p.depths[Executions::first];
    p.keyEditor.draft.edit(motion::Travel,83);
    assert(p.canonical==old&&p.depths[Executions::first]==depths);
    Draw(output,p,{1120,800});save("ExecutionMotion");
    p.keyEditor.page=1;Draw(output,p,{1120,800});save("ExecutionGrip");
    p.keyEditor.page=2;Draw(output,p,{1120,800});save("ExecutionVelocity");
    assert(!p.keyEditor.draft.recipe.enabled(motion::Velocity));
    p.keyEditor.draft.edit(motion::Fixed,1);assert(p.keyEditor.draft.recipe.enabled(motion::Velocity));
    p.keyEditor.draft.copy=true;p.keyEditor.draft.name="My forward";
    assert(p.keyEditor.draft.save(p.book(),write));
    assert(p.book().route(36).index==8&&p.book().recipe(8)[motion::Travel]==83);
    char profileName[25];p.keyName(36,profileName);assert(std::string(profileName)=="My forward");
    p.feedback(HitA,float(1<<19));p.feedback(motion::NoteA,37);assert(p.keyLit(36)&&!p.keyLit(37));
    p.keyEditor.cancel();assert(!p.keyEditor.open());
    p.keyEditor.choose(36,0);p.keyEditor.ensure(p.book());
    p.keyEditor.draft.edit(motion::Duration,300);p.type(27,write);
    assert(!p.keyEditor.open()&&p.book().recipe(8)[motion::Duration]==42);
    auto profilesBeforeKit=p.canonical;
    for(int kit=0;kit<int(std::size(kits));++kit){p.load(kit,[&](int id,float value){assert(!retired(id)&&!executionId(id)&&id<motion::first);write(id,value);});assert(p.canonical==profilesBeforeKit);}
    // Legacy per-key edit buttons and duplicate shared-material shortcuts are absent.
    auto oldEdit=p.keyboard().configure(36);down(oldEdit);assert(!p.keyEditor.open());p.up(oldEdit.cx(),oldEdit.cy());
    auto beforeShortcuts=p.values;
    for(int j=1;j<4;++j){auto r=pm::ui::dockDial(j).knob;down(r);assert(p.drag==-1&&p.values==beforeShortcuts);p.up(r.cx(),r.cy());}
    // Long press opens single and sustained motion keys; any sounding repeat is released.
    for(int note:{36,first+Roll}){
        auto key=p.keyboard().keys[note].rect;int x=key.cx(),y=key.y+key.h-5;
        assert(p.down(x,y,false,write)==-1);
        auto now=Clock::now();int start=p.hold(now+std::chrono::milliseconds(150));
        assert(start==(note==first+Roll?note:-1));
        int off=p.hold(now+std::chrono::milliseconds(650));
        assert(off==(note==first+Roll?keyOff+note:-1));
        assert(p.keyEditor.open()&&p.keyEditor.note==note);
        assert(p.up(x,y)==-1);p.keyEditor.cancel();
    }
    for(Canvas view:{Canvas{840,600},Canvas{1120,800},Canvas{2240,1600}}){Draw(output,p,view);assert(!output.screen.data.empty());}
    std::puts("Native controls, software rendering, profile conditions, draft/copy/save/cancel passed");
}
