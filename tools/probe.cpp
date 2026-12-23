// SPDX-License-Identifier: MIT
// Run from a disposable output directory. Write one dry mono probe per profile.
#include "Engine.hpp"
#include <cstdio>
#include <string_view>
#include <vector>
using namespace semilla;
// Independent dry probes for the velocity layers reserved by measure.py.
int contacts() {
    for(int model:{9,10,13})for(int note:{36,38,39})for(int velocity:{43,85,127}){
        Engine e;
        e.set(ModelA,model);e.set(PanA,0);
        std::vector<float> a(12000),b(12000);
        float* channels[]={a.data(),b.data()};
        Event event{0,3,{0x90,uint8_t(note),uint8_t(velocity)}};
        e.render(channels,12000,&event,1,48000);
        char name[64];std::snprintf(name,sizeof name,"%d-%d-%d.f32",model,note,velocity);
        auto file=std::fopen(name,"wb");
        if(!file)return 1;
        const auto written=std::fwrite(a.data(),sizeof(float),a.size(),file);
        if(std::fclose(file)||written!=a.size())return 1;
    }
    return 0;
}
int main(int argc,char** argv) {
    if(argc==2&&std::string_view(argv[1])=="--contacts")return contacts();
    if(argc!=1)return 1;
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
