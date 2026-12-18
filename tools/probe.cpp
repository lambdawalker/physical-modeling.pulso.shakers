// SPDX-License-Identifier: MIT
// Run from a disposable output directory. Write one dry mono probe per profile.
#include "Engine.hpp"
#include <cstdio>
#include <vector>
using namespace semilla;
int main() {
    for(int i=0;i<int(std::size(profiles));++i) {
        Engine e;
        e.set(ModelA,i); e.set(Room,0); e.set(PanA,0);
        std::vector<float> a(24000),b(24000);
        float* o[]={a.data(),b.data()};
        char name[64]; std::snprintf(name,sizeof name,"%d.f32",i);
        auto file=std::fopen(name,"wb");
        if(!file) return 1;
        double sum=0,peak=0;
        for(int n=0;n<18;++n) {
            Event event{120,3,{0x90,36,108}};
            e.render(o,24000,&event,1,48000);
            for(double x:a) {sum+=x*x; peak=std::max(peak,std::abs(x));}
            if(std::fwrite(o[0],sizeof(float),24000,file)!=24000) return 1;
        }
        std::fclose(file);
        if(!(peak>0.01 && peak<=1 && std::isfinite(sum))) return 2;
        std::printf("%15s %.4f %.4f\n",profiles[i].name,peak,std::sqrt(sum/(18*24000)));
    }
}
