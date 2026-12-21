// SPDX-License-Identifier: MIT
#pragma once
#include "Art.hpp"
#include <pm/ui/geometry.hpp>
#include <pm/ui/triangles.hpp>
#include <pm/ui/execution_surface.hpp>
#ifndef SEMILLA_PORTABLE_UI
#include <cairo/cairo.h>
#endif

namespace semilla {
using pm::ui::Rect;
constexpr Rect viewport{28,166,604,240};
constexpr Rect views[]={{30,88,58,29},{96,88,90,29},
                        {411,88,42,29},{461,88,42,29},{511,88,117,29}};
constexpr Rect flatPad(int d){return {74+267*d,202,245,162};}
// Store raster pixels as premultiplied ARGB, including overlapping transparent
// microphone lobes. Cairo consumes this format; RGB surfaces composite it below.
inline uint32_t scenePattern(uint32_t bg,uint32_t fg){
    if((bg>>24)==255)return pm::ui::blendPattern(bg,fg);
    uint32_t out=(48+((bg>>24)*207)/255)<<24;
    for(int shift:{0,8,16})out|=((((fg>>shift)&255)*48+((bg>>shift)&255)*207)/255)<<shift;
    return out;
}
inline uint32_t sceneOver(uint32_t src,uint32_t bg){
    if(!src)return bg;
    const unsigned remaining=255-(src>>24);uint32_t out=0xff000000;
    for(int shift:{0,8,16})out|=(((src>>shift)&255)+(((bg>>shift)&255)*remaining)/255)<<shift;
    return out;
}
// Per-editor software depth buffer. Pixel centers and hit tests use the
// same projection. Static scenes survive repaints for parameter changes.
class Scene {
    art::Mesh mesh;
    std::vector<float> depth;
    std::vector<uint32_t> pixels;
    int width=0,height=0;
    bool dirty=true;
    void raster(int w,int h) {
        width=w; height=h;
        size_t count=size_t(w)*h;
        depth.assign(count,1);
        pixels.assign(count,0);
        float sx=float(w)/viewport.w,sy=float(h)/viewport.h;
        auto toScreen=[&](pulso::art::Vertex v) {
            v.x=w*.5f+v.x*sx-.5f;
            v.y=h*.5f-v.y*sy-.5f;
            return v;
        };
        const auto& t=mesh.triangles;
        for(int overlay=0;overlay<2;overlay++)for (size_t i=0;i<t.size();i+=3) {
            if(((t[i].color>>24)==48)!=overlay)continue;
            auto a=toScreen(t[i]),b=toScreen(t[i+1]),c=toScreen(t[i+2]);
            float det=(b.x-a.x)*(c.y-a.y)-(b.y-a.y)*(c.x-a.x);
            if (std::abs(det)<.0001f) continue;
            float ux=(c.y-a.y)/det,uy=(a.x-c.x)/det;
            float vx=(a.y-b.y)/det,vy=(b.x-a.x)/det;
            int x0=std::max(0,int(std::min({a.x,b.x,c.x})));
            int x1=std::min(w-1,int(std::max({a.x,b.x,c.x})));
            int y0=std::max(0,int(std::min({a.y,b.y,c.y})));
            int y1=std::min(h-1,int(std::max({a.y,b.y,c.y})));
            for (int y=y0;y<=y1;++y) for (int x=x0;x<=x1;++x) {
                float u=(x-a.x)*ux+(y-a.y)*uy,v=(x-a.x)*vx+(y-a.y)*vy;
                if (u<0 || v<0 || u+v>1) continue;
                float z=a.z+(b.z-a.z)*u+(c.z-a.z)*v;
                int index=y*w+x;
                if (z>=depth[index]) continue;
                if(!overlay)depth[index]=z;
                uint32_t argb=255;
                for (int k=0;k<24;k+=8)
                    argb=(argb<<8)|unsigned(((a.color>>k)&255)*(1-u-v)+
                                              ((b.color>>k)&255)*u+((c.color>>k)&255)*v);
                pixels[index]=overlay?scenePattern(pixels[index],argb):argb;
            }
        }
        dirty=false;
    }
public:
    // Every visible playable region auditions the selected hand's motion draft.
    // Non-playing hardware and the other hand still write depth and occlude it.
    // Shaker motion has no impact coordinates: the point only marks eligibility.
    void execution(pm::ui::ExecutionSurface& guide) const {
        guide.raster(mesh.triangles,mesh.triangles.size(),[&](pm::ui::Hit hit)->pm::ui::ExecutionSurface::Point {
            int region=mesh.articulation(hit.first);
            return region>=0&&region/strokes==guide.part?pm::ui::ExecutionSurface::Point{64,64,0}:pm::ui::ExecutionSurface::Point{};
        });
    }
    // Project the cutaway into the moving body. Use the actual mesh and
    // the same region IDs as picking, including after orbit and zoom.
    bool body(int hand,double& x,double& y,double& radius) const {
        float left=1e6f,right=-1e6f,top=-1e6f,bottom=1e6f;
        for(size_t i=0;i<mesh.triangles.size();++i){
            if(mesh.articulation(i)!=hand*strokes+Push)continue;
            auto v=mesh.triangles[i];
            left=std::min(left,v.x); right=std::max(right,v.x);
            bottom=std::min(bottom,v.y); top=std::max(top,v.y);
        }
        x=viewport.cx()+.5*(left+right);
        y=viewport.cy()-.5*(top+bottom);
        radius=.32*std::min(right-left,top-bottom);
        return radius>0 && x-radius>=viewport.x && x+radius<viewport.x+viewport.w &&
               y-radius>=viewport.y && y+radius<viewport.y+viewport.h;
    }
    void update(const art::Pose& pose) {
        mesh.build(pose);
        dirty=true;
        if (!pose.threeD) {
            std::vector<uint32_t>().swap(pixels);
            std::vector<float>().swap(depth);
            width=height=0;
        }
    }
    int pick(int x,int y,bool threeD) const {
        if(!threeD) return flatPad(0).contains(x,y)?0:flatPad(1).contains(x,y)?8:-1;
        if (!viewport.contains(x,y)) return -1;
        return pm::ui::pick(mesh,float(x-viewport.cx()),float(viewport.cy()-y));
    }
#ifdef SEMILLA_PORTABLE_UI
    // Composite the same depth-tested geometry into the portable pixel buffer.
    // A two-by-two resolve prevents thin rims disappearing at laptop scale.
    template<class Surface>
    void paint(Surface& surface) {
        if(pm::ui::browser::capture(mesh,viewport))return;
        const int x0=surface.pixel(viewport.x);
        const int y0=surface.pixel(viewport.cy()-viewport.h/2);
        const int w=surface.pixel(viewport.w), h=surface.pixel(viewport.h);
        if (w<1 || h<1) return;
        const int aa=w<=906 ? 2 : 1;
        const int rw=std::min(w*aa,2416),rh=std::min(h*aa,960);
        if (dirty || width!=rw || height!=rh) raster(rw,rh);
        for (int y=0;y<h;++y) {
            auto* dst=surface.screen[y+y0]+x0;
            int srcY=y*rh/h;
            for (int x=0;x<w;++x) {
                const auto* src=pixels.data()+srcY*rw+x*rw/w;
                if (aa==1) {
                    dst[x]=sceneOver(*src,dst[x]);
                } else {
                    unsigned rb=0,g=0;
                    for (int offset:{0,1,rw,rw+1}) {
                        unsigned rgb=sceneOver(src[offset],dst[x]);
                        rb+=rgb&0xff00ff;
                        g+=rgb&0xff00;
                    }
                    dst[x]=((rb>>2)&0xff00ff)|((g>>2)&0xff00);
                }
            }
        }
    }
#else
    void paint(cairo_t* c) {
        double sx=1,sy=1;
        cairo_surface_get_device_scale(cairo_get_target(c),&sx,&sy);
        double dx=viewport.w,dy=viewport.h;
        cairo_user_to_device_distance(c,&dx,&dy);
        double aa=dx*sx<=viewport.w*1.5 ? 2 : 1;
        int w=std::clamp(int(std::round(dx*sx*aa)),1,2416);
        int h=std::clamp(int(std::round(dy*sy*aa)),1,960);
        if (dirty || w!=width || h!=height) raster(w,h);
        cairo_save(c);
        cairo_translate(c,viewport.x,viewport.y);
        cairo_scale(c,double(viewport.w)/w,double(viewport.h)/h);
        auto image=cairo_image_surface_create_for_data(reinterpret_cast<unsigned char*>(pixels.data()),
                                                       CAIRO_FORMAT_ARGB32,w,h,4*w);
        cairo_set_source_surface(c,image,0,0);
        cairo_pattern_set_filter(cairo_get_source(c),CAIRO_FILTER_GOOD);
        cairo_paint(c);
        cairo_restore(c);
        cairo_surface_destroy(image);
    }
#endif
};
} // namespace semilla
