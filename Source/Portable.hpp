// SPDX-License-Identifier: MIT
#pragma once
#include "Panel.hpp"
#include "standalone/font.inc"
#include <map>
#define STB_TRUETYPE_IMPLEMENTATION
#define STBTT_STATIC
#include "vendor/bgfx/3rdparty/stb/stb_truetype.h"
#include <pm/ui/software_surface.inc>

namespace semilla {
// All coordinates are in the same logical space as the native editor.
// The GL and SDL adapters center the finished buffer in the host drawable.
struct Portable final : pm::ui::SoftwareSurface {
    std::map<std::pair<int,pm::ui::Type>, Face> fonts;
    void begin(Canvas view,unsigned color) {
        if (density!=view.scale()) {
            density=view.scale();
            fonts.clear();
        }
        screen.resize(pixel(Canvas::width),pixel(Canvas::height));
        std::fill(screen.data.begin(),screen.data.end(),color);
    }
    Face& font(int size,pm::ui::Type type){
        const auto* data=type==pm::ui::mono?monoFont:type==pm::ui::regular?regularFont:heavyFont;
        auto [it,added]=fonts.try_emplace({size,type},data,size);
        if (added) it->second.rebuild(density);
        return it->second;
    }
    void label(double x,double y,const char* s,int size,unsigned color,int align,bool bold,double alpha) {
        drawText(x,y,s,color,font(size,bold?pm::ui::bold:pm::ui::regular),align*.5,alpha);
    }
    void arc(double x,double y,double radius,double from,double to,unsigned rgb,double width) {
        int steps=std::max(1,int(std::ceil((to-from)*radius*density*.4)));
        double px=x+radius*std::cos(from),py=y+radius*std::sin(from);
        for (int i=1; i<=steps; ++i) {
            double a=from+(to-from)*i/steps;
            double nx=x+radius*std::cos(a),ny=y+radius*std::sin(a);
            stroke(px,py,nx,ny,rgb,width);
            px=nx; py=ny;
        }
    }
};
} // namespace semilla
