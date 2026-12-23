// SPDX-License-Identifier: MIT
#pragma once
#include "Panel.hpp"
#ifdef SEMILLA_PORTABLE_UI
#include "Portable.hpp"
#else
#include <cairo.h>
#endif
#include <cstdio>
#include <numbers>

namespace semilla {
namespace theme=pm::ui::theme;
class Draw {
#ifdef SEMILLA_PORTABLE_UI
    Portable& c;
#else
    cairo_t* c;
#endif
    Panel& panel;
    Clock::time_point now=Clock::now();
    static constexpr double pi=std::numbers::pi;
    static constexpr unsigned bg=theme::backgroundColor, well=theme::well, edge=theme::edge, ink=theme::paper,
        muted=theme::muted, mint=theme::teal, amber=theme::amber, accents[]={mint,amber};
#ifdef SEMILLA_PORTABLE_UI
    void text(double x,double y,const char* s,int size,unsigned rgb,int align=0,bool bold=false,double alpha=1) {
        c.label(x,y,s,size,rgb,align,bold,alpha);
    }
    void box(Rect r,unsigned rgb,double radius=0) { c.fillRect(r,rgb,int(radius)); }
    void line(double x,double y,double u,double v,unsigned rgb,double w=1,double a=1) {
        c.stroke(x,y,u,v,rgb,w,a);
    }
    void disc(double x,double y,double r,unsigned rgb,double alpha=1) {
        c.stroke(x,y,x,y,rgb,2*r,alpha);
    }
#else
    void color(unsigned rgb,double a=1) {
        cairo_set_source_rgba(c,(rgb>>16)/255.,((rgb>>8)&255)/255.,(rgb&255)/255.,a);
    }
    void text(double x,double y,const char* s,int size,unsigned rgb,int align=0,bool bold=false,double alpha=1) {
        cairo_select_font_face(c,"DejaVu Sans",CAIRO_FONT_SLANT_NORMAL,
                              bold ? CAIRO_FONT_WEIGHT_BOLD : CAIRO_FONT_WEIGHT_NORMAL);
        cairo_set_font_size(c,size);
        cairo_text_extents_t e{};
        cairo_text_extents(c,s,&e);
        color(rgb,alpha);
        cairo_move_to(c,x-e.x_advance*align*.5,y);
        cairo_show_text(c,s);
    }
    void box(Rect r,unsigned rgb,double radius=0,double alpha=1) {
        color(rgb,alpha);
        double x=r.x,y=r.y,b=y+r.h,z=x+r.w,t=radius;
        if (t>0) {
            cairo_new_sub_path(c);
            cairo_arc(c,z-t,y+t,t,-pi/2,0);
            cairo_arc(c,z-t,b-t,t,0,pi/2);
            cairo_arc(c,x+t,b-t,t,pi/2,pi);
            cairo_arc(c,x+t,y+t,t,pi,1.5*pi);
            cairo_close_path(c);
        } else cairo_rectangle(c,x,y,r.w,r.h);
        cairo_fill(c);
    }
    void line(double x,double y,double u,double v,unsigned rgb,double w=1,double a=1) {
        color(rgb,a); cairo_set_line_width(c,w);
        cairo_move_to(c,x,y); cairo_line_to(c,u,v); cairo_stroke(c);
    }
    void ellipse(double x,double y,double rx,double ry) {
        cairo_save(c);
        cairo_translate(c,x,y); cairo_scale(c,rx,ry);
        cairo_arc(c,0,0,1,0,2*pi); cairo_restore(c);
    }
    void disc(double x,double y,double r,unsigned rgb,double alpha=1) {
        color(rgb,alpha); ellipse(x,y,r,r); cairo_fill(c);
    }
#endif
    struct Brush final : theme::Brush {
        Draw& owner;
        explicit Brush(Draw& d):owner(d){}
        void fill(Rect r,unsigned rgb,int radius)override{
            if(r.w>0&&r.h>0)owner.box(r,rgb,std::min(radius,std::min(r.w,r.h)/2));
        }
        void line(int x,int y,int u,int v,unsigned color,double w)override{owner.line(x,y,u,v,color,w);}
        void arc(int x,int y,int r,double a,double b,unsigned rgb,double w)override{
#ifdef SEMILLA_PORTABLE_UI
            owner.c.arc(x,y,r,a,b,rgb,w);
#else
            auto c=owner.c;
            owner.color(rgb);cairo_set_line_width(c,w);
            cairo_new_sub_path(c);cairo_arc(c,x,y,r,a,b);cairo_stroke(c);
#endif
        }
#ifdef SEMILLA_PORTABLE_UI
        int measure(const char* s,pm::ui::Type t)override{
            auto& c=owner.c;
            return int(std::lround(c.font(pm::ui::sizes[t],t).width(s)/c.density));
        }
        void text(int x,int y,const char* s,unsigned color,pm::ui::Type t)override{
            owner.c.drawText(x,y,s,color,owner.c.font(pm::ui::sizes[t],t));
        }
#else
        void font(pm::ui::Type t){
            cairo_select_font_face(owner.c,t==pm::ui::mono?"DejaVu Sans Mono":"DejaVu Sans",CAIRO_FONT_SLANT_NORMAL,
                                   t==pm::ui::regular?CAIRO_FONT_WEIGHT_NORMAL:CAIRO_FONT_WEIGHT_BOLD);
            cairo_set_font_size(owner.c,pm::ui::sizes[t]);
        }
        int measure(const char* s,pm::ui::Type t)override{
            font(t);
            cairo_text_extents_t extents{};
            cairo_text_extents(owner.c,s,&extents);
            return int(std::lround(extents.x_advance));
        }
        void text(int x,int y,const char* s,unsigned color,pm::ui::Type t)override{
            font(t);owner.color(color);cairo_move_to(owner.c,x,y);cairo_show_text(owner.c,s);
        }
#endif
    } g{*this};

    void menu() {
        int d=panel.menu;
        if(d<0) return;
        g.frame({16,74,1088,436},well,12);
        text(36,114,d==2?"SHAKER PAIRS":d?"RIGHT HAND":"LEFT HAND",14,mint,0,true);
        text(1082,114,"Click outside to close",13,theme::sand,2);
        if(d==2){
            for(int j=0;j<int(std::size(kits));++j){
                auto r=kit(j);
                int i=order[j];
                const auto& k=kits[i];
                bool selected=panel.preset()==i;
                g.frame(r,selected||panel.choice==j?theme::raised:theme::surface,8,selected?mint:edge);
                text(r.x+18,r.y+30,k.name,16,ink,0,true);
                char label[80];
                snprintf(label,sizeof label,"%s  /  %s",profiles[k.left].name,profiles[k.right].name);
                text(r.x+18,r.y+57,label,13,theme::sand);
            }
            return;
        }
        for(int i=0;i<int(std::size(profiles));++i) {
            auto r=menuItem(i);
            bool selected=int(panel.values[ModelA+d])==i;
            g.frame(r,selected?mint:panel.choice==i?theme::raised:theme::surface,6);
            art::Rattle appearanceSample;
            appearance(appearanceSample,i,d);
            disc(r.x+17,r.cy(),7,bg);
            disc(r.x+17,r.cy(),5,appearanceSample.finish);
            text(r.x+36,r.cy()+5,profiles[i].name,14,selected?bg:ink,0,true);
            char size[24];
            snprintf(size,sizeof size,"%.0f ms",profiles[i].widthMs);
            text(r.x+r.w-12,r.cy()+5,size,12,selected?bg:muted,2);
        }
    }
    void grains(int d,double x,double y,double radius) {
        const auto& p=panel.previews[d];
        if(p.alpha<=0 || !p.grains.active())return;
        disc(x,y,radius,accents[d],.48*p.alpha);
        disc(x,y,radius-1.5,well,.88*p.alpha);
        for(int i=0;i<p.grains.count();++i) {
            const double band=(std::fmod(.73+i*.38196601125,1.)-.5)*1.54;
            const double along=std::sqrt(1-band*band)*radius*.82;
            const double direction=d?-1:1;
            double v=y+band*radius;
            double u=x+direction*(2*p.grains.location(i)-1)*along;
            double from=x+direction*(2*p.tail[i]-1)*along;
            line(from,v,u,v,accents[d],2,.55*p.alpha);
            disc(u,v,1.8,i%3?ink:accents[d],p.alpha);
        }
    }
    void executionScene() {
        panel.keyEditor.project(g,viewport,panel.book(),[&](auto& guide,int){panel.scene.execution(guide);});
    }
    void prepareScene() {
        if(panel.keyEditor.open()&&panel.keyEditor.sceneEdit){
            panel.selected=panel.keyEditor.selection(panel.book()).part;
            if(!panel.pose.threeD){panel.pose.threeD=true;panel.cameraChanged();}
        }
        panel.animate(now);
    }
    void stage() {
        g.fill({16,74,628,436},well,0);
        const auto& pose=panel.pose;
        for(int d=0;d<2;++d){
            auto r=profileBox(d);
            g.frame(r,theme::surface,6,d==panel.selected?accents[d]:edge);
            text(r.x+12,r.cy()+4,d?"RIGHT":"LEFT",12,accents[d],0,true);
            g.center(r,profiles[int(panel.values[ModelA+d])].name,ink,pm::ui::bold);
            g.right(r.x+r.w-12,r.cy()+4,"v",accents[d]);
        }
        const char* names[]={"3D","Motion","−","+","Reset view"};
        g.button(editExecution,"Execution profile");
        for(int i=0;i<int(std::size(views));++i) {
            if(i>1 && !pose.threeD) break;
            auto r=views[i];
            bool on=i==0?pose.threeD:i==1 && pose.motion;
            g.button(r,names[i],on);
        }
        if(pose.threeD) {
            for(int i=-13;i<=13;++i) for(int j=-5;j<=5;++j)
                disc(viewport.cx()+21*i,viewport.cy()+21*j,.92,edge,.54);
            for(int d=0;d<2;++d) {
                auto f=panel.flashes[d];
                double active=f.intensity(now,.32);
                if(pose.motion && active>0 && f.stroke()!=Catch && !panel.values[TraceA+d]) {
                    double x=viewport.cx()+(d?1:-1)*pose.zoom*114;
                    for(int i=0;i<3;++i) {
                        double y=viewport.cy()-21+17*i;
                        double start=x+(d?1:-1)*(79+25*(1-active));
                        line(start,y,start+(d?1:-1)*(16-i*4),y,accents[d],3,active);
                    }
                }
            }
            panel.scene.paint(c);
            executionScene();
            for(int d=0;d<2;++d)if(panel.previews[d].alpha>0){
                double x,y,r;
                if(panel.scene.body(d,x,y,r))grains(d,x,y,r);
            }
        } else {
            for(int d=0;d<2;++d) {
                auto r=flatPad(d);
                bool hit=panel.flashes[d].intensity(now,.16)>0;
                box(r,hit?accents[d]:well,12);
                if(!panel.previews[d].grains.active() || panel.previews[d].alpha<=0)for(int i=-3;i<=3;++i) {
                    int x=r.cx()+i*12;
                    double h=6+16*std::abs(std::cos(i*2.3));
                    line(x,r.y+54-h,x,r.y+54+h,hit?bg:accents[d],6);
                }
                grains(d,r.cx(),r.y+54,38);
                text(r.cx(),r.y+112,profiles[int(panel.values[ModelA+d])].name,19,hit?bg:ink,1,true);
                text(r.cx(),r.y+139,d?"A    Right hand":"Q    Left hand",14,hit?bg:muted,1);
            }
        }
        int d=panel.flashes[1].start>panel.flashes[0].start;
        auto f=panel.flashes[d];
        double a=f.intensity(now,.93);
        int n=a>0 ? 8*d+f.key() : panel.hover;
        if(n>=0) {
            char msg[104];
            char name[25];panel.keyName(first+n,name);
            snprintf(msg,sizeof msg,"%s    /    %s    ·    MIDI %d",parts[n/8],name,first+n);
            if(a>0 && panel.values[TraceA+d]){
                auto trace=MotionTrace::decode(unsigned(panel.values[TraceA+d]));
                snprintf(msg,sizeof msg,"%s    /    %s    ·    Brake %.0f%%",
                         parts[d],f.stroke()?"Returning motion":"Forward motion",100*trace.brake);
            }
            text(viewport.cx(),449,msg,15,accents[n/8],1,true,a>0?std::min(1.,a*4):1.);
        } else {
            const char* hint="Click to shake    ·    Ctrl-click or hold a key to edit";
            text(viewport.cx(),449,hint,15,ink,1,true);
        }
        text(viewport.cx(),482,pose.threeD ? "MMB orbit  /  Shift + MMB pan  /  Ctrl + MMB or wheel zoom"
            : "Right-click to catch    ·    Drag the keyboard to scroll",13,muted,1);
    }
    void controls(){
        static constexpr const char* names[]={"Pitch","Fill","Pan","Level","Travel","Hardness","Rebound",
                                             "Grip","Humanize","Roll rate","Room","Output"};
        g.frame({660,74,444,436},theme::surface,11);
        for(int j=1;j<4;++j)box({672,74+j*108,420,1},edge);
        for(int d=0;d<2;++d){
            int y=119+d*108;
            text(674,y,d?"02":"01",13,d==panel.selected?accents[d]:muted,0,true);
            text(674,y+18,d?"RIGHT":"LEFT",12,d==panel.selected?accents[d]:muted,0,true);
        }
        for(int i:dials){
            if(retired(i))continue;
            int var=depthId(i);
            if(var>=0&&panel.enabled(i))
                control(i,true,false).paint(g,panel.input,var,panel.get(var),0,100,{"%"},panel.assignedCC(var));
            auto dial=control(i,false,false);
            auto s=specs[i];
            auto value=panel.values[i];
            bool brake=i==BrakeA||i==BrakeB;
            bool enabled=panel.enabled(i);
            text(dial.knob.cx(),dial.cc.y-5,brake?"Brake":names[i<8?i%4:i-4],12,enabled?ink:muted,1,true);
            if(!enabled) {
                g.center(dial.cc,"--",muted,pm::ui::mono);
                disc(dial.knob.cx(),dial.knob.cy(),19,edge);
                disc(dial.knob.cx(),dial.knob.cy(),17,well);
                g.center(dial.value,"Classic",muted);
                continue;
            }
            double played=-1;
            if(brake && panel.values[TraceA+i-BrakeA] && panel.flashes[i-BrakeA].intensity(now,1.)>0)
                played=MotionTrace::decode(unsigned(panel.values[TraceA+i-BrakeA])).brake;
            dial.paint(g,panel.input,i,value,s.lo,s.hi,units(i),panel.assignedCC(i),
                       amber,played);
            if(i==Division){
                box(dial.value,theme::surface);
                if(panel.input.editing(i,pm::ui::Entry::Value))
                    panel.input.field(g,dial.value,divisions[int(value)],amber);
                else g.center(dial.value,divisions[int(value)],amber,pm::ui::mono);
            }
        }
        auto friction=control(Travel);text(friction.knob.cx(),friction.cc.y-5,"Friction",12,ink,1,true);
        friction.paint(g,panel.input,motion::Friction,panel.get(motion::Friction),0,100,{"%"},-1);
        g.button(motionButton,"Edit this key's motion");
    }
    void triggers(){
        if(!panel.nativeWorkspace){
            for(int n=0;n<16;++n){
                auto r=pad(n);
                unsigned accent=accents[n/8];
                if(n%8==0)text(24,r.cy()+5,parts[n/8],14,accent,0,true);
                bool lit=panel.keyLit(first+n);
                g.frame(r,lit?accent:panel.hover==n?theme::raised:theme::surface,6,panel.hover==n?accent:edge);
                box({r.x+7,r.cy()-12,23,24},well,4);
                char key[2]={char(std::toupper(keys[n])),0};
                text(r.x+18,r.cy()+5,key,13,accent,1,true);
                char label[25];panel.keyName(first+n,label);
                char shortName[12];std::snprintf(shortName,sizeof shortName,"%.10s",label);
                text(r.x+36,r.cy()+5,shortName,13,lit?bg:ink);
            }
        }
        if(panel.nativeWorkspace){
            g.frame(pm::ui::Piano::articulation,theme::surface,10);
            const auto route=panel.book().route(first+panel.padIndex());
            if(route.assigned()){
                const auto q=panel.book().recipe(route.index,route.part);
                const int x=36+int(217*(q[motion::Duration]-10)/390);
                const int y=742-int(.65*q[motion::Travel]);
                char caption[48];
                std::snprintf(caption,sizeof caption,"Travel %.0f%%   Duration %.0f ms",q[motion::Travel],q[motion::Duration]);
                text(146,662,caption,12,ink,1,true);
                for(int i=0;i<=4;++i){
                    g.fill({36+i*54,677,1,66},edge,0);
                    g.fill({36,677+i*16,218,1},edge,0);
                }
                g.fill({36,y,x-35,1},mint,0);g.fill({x,y,1,743-y},mint,0);
                g.fill({x-5,y-5,11,11},amber,5);
                text(146,769,"Edit motion profile",12,mint,1,true);
            }else text(146,712,"Assign key profile",13,mint,1,true);
        }else{
            int current=panel.padIndex();
            char label[25];panel.keyName(first+current,label);
            char shortName[16];std::snprintf(shortName,sizeof shortName,"%.14s",label);
            panel.heading(g,parts[panel.selected],shortName,first+current,char(std::toupper(keys[current])),current%8,strokes,"Key");
            const auto route=panel.book().route(first+current);
            if(route.assigned()){
                const auto recipe=panel.book().recipe(route.index,route.part);char summary[40];
                std::snprintf(summary,sizeof summary,"Travel %.0f%%",recipe[motion::Travel]);text(110,706,summary,13,muted);
                std::snprintf(summary,sizeof summary,"Duration %.0f ms",recipe[motion::Duration]);text(110,732,summary,13,muted);
                if(recipe[motion::Fixed])std::snprintf(summary,sizeof summary,"Fixed velocity %.0f",recipe[motion::Velocity]);
                else std::snprintf(summary,sizeof summary,"From MIDI");
                text(110,758,summary,13,muted);
            }else text(110,732,route.silent()?"Silent key":"Unassigned key",13,muted);
        }
        panel.keyboard().paint(g,[&](int n){return panel.pianoLabel(n);},panel.book(),panel.keyEditor.note,panel.selected,false);
    }
public:
#ifdef SEMILLA_PORTABLE_UI
    Draw(Portable& context, Panel& p, Canvas view, bool multi=false):c(context),panel(p) {
        if(pm::ui::browser::sceneOnly){prepareScene();panel.scene.paint(c);executionScene();panel.dirty=true;return;}
        c.begin(view,bg);
#else
    Draw(cairo_t* context, Panel& p, Canvas view, bool multi=false):c(context),panel(p) {
        cairo_save(c);
        color(bg); cairo_paint(c);
        cairo_translate(c,view.x(),view.y()); cairo_scale(c,view.scale(),view.scale());
        cairo_set_line_cap(c,CAIRO_LINE_CAP_ROUND);
#endif
        prepareScene();
        int i=panel.preset();
        pm::ui::brand(g,"SEMILLA",i<0?"Custom":kits[i].name);
        text(391,38,multi?"MULTI":"PAIR",13,theme::sand,1,true);
        for(int d=0;d<2;++d)
            strip.draw(g,d,panel.selected,2,codes[int(panel.values[ModelA+d])],float(panel.flashes[d].intensity(now)),parts[d]);
        g.button(panic,"Stop   /   Space");
        if(panel.menu<0){
            stage();
            if(panel.keyEditor.open())panel.keyEditor.paint(g,panel.input,panel.book());
            else controls();
        }
        if(!panel.keyEditor.open())triggers();
        menu();
        if(panel.stripVisible())panel.studioPanel.paint(g,panel.micStrip());
#ifndef SEMILLA_PORTABLE_UI
        cairo_restore(c);
#endif
        panel.dirty=panel.flashes[0].intensity(now,1.15)>0 || panel.flashes[1].intensity(now,1.15)>0 ||
                     (panel.pose.threeD && (panel.pose.hands[0].age<10 || panel.pose.hands[1].age<10));
    }
};
} // namespace semilla
