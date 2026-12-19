// SPDX-License-Identifier: MIT
// Linux VST3 processor check using DPF's bundled interface declarations.
#include "Engine.hpp"
#include <travesty/audio_processor.h>
#include <travesty/component.h>
#include <travesty/factory.h>
#include <travesty/events.h>
#include <dlfcn.h>
#include <cassert>
#include <cstdio>
#include <string>

using namespace semilla;
namespace {
int pitch;
// This DPF configuration reserves buffer size, sample rate and 130
// controller slots per channel before the unchanged product indices.
constexpr unsigned dpfCC=2, dpfPlugin=dpfCC+130*16;
struct Input : v3_param_value_queue_cpp {
    unsigned id;
    int frame;
    double normalized;
    Input(unsigned key,int offset,double value):v3_param_value_queue_cpp{},id(key),frame(offset),normalized(value) {
        queue.get_param_id=[](void* self){return (*static_cast<Input**>(self))->id;};
        queue.get_point_count=[](void*)->int32_t{return 1;};
        queue.get_point=[](void* self,int32_t,int32_t* offset,double* v)->v3_result{
            auto& q=**static_cast<Input**>(self);
            *offset=q.frame;*v=q.normalized;return V3_OK;
        };
    }
};
void check(const char* path, bool multi) {
    void* lib=dlopen(path,RTLD_NOW|RTLD_LOCAL);
    if (!lib) std::fprintf(stderr,"%s\n",dlerror());
    assert(lib);
    assert(reinterpret_cast<bool(*)(void*)>(dlsym(lib,"ModuleEntry"))(lib));
    auto factory=reinterpret_cast<v3_plugin_factory_cpp**(*)()>(dlsym(lib,"GetPluginFactory"))();
    v3_class_info info{};
    assert((*factory)->v1.get_class_info(factory,0,&info)==0);
    v3_component_cpp** component=nullptr;
    assert((*factory)->v1.create_instance(factory,info.class_id,v3_component_iid,
                                           reinterpret_cast<void**>(&component))==0);
    assert((*component)->base.initialize(component,nullptr)==0);
    auto& comp=(*component)->comp;
    int buses=multi ? 5 : 1;
    assert(comp.get_bus_count(component,V3_AUDIO,V3_OUTPUT)==buses);
    assert(comp.get_bus_count(component,V3_EVENT,V3_INPUT)==1);
    assert(comp.get_bus_count(component,V3_AUDIO,V3_INPUT)==0);
    for (int i=0; i<buses; ++i) {
        v3_bus_info bus{};
        assert(comp.get_bus_info(component,V3_AUDIO,V3_OUTPUT,i,&bus)==0);
        assert(bus.channel_count==2);
        std::string name;
        for (auto c:bus.bus_name) { if (!c) break; name+=char(c); }
        if (multi) assert(name==(i>2 ? (i==3 ? "Mic_B_1" : "Mic_B_2") : i==2 ? "Room" : parts[i]));
        assert(comp.activate_bus(component,V3_AUDIO,V3_OUTPUT,i,1)==0);
    }
    assert(comp.activate_bus(component,V3_EVENT,V3_INPUT,0,1)==0);
    v3_audio_processor_cpp** processor=nullptr;
    assert((*component)->query_interface(component,v3_audio_processor_iid,
                                          reinterpret_cast<void**>(&processor))==0);
    auto& proc=(*processor)->proc;
    // At 96 kHz the right room tap alone takes 37.5 ms. Allow time for
    // the hand to brake and the grains to arrive before that reflection.
    constexpr int frames=8192;
    v3_event_list_cpp events{};
    events.list.get_event_count=[](void*)->uint32_t { return 1; };
    events.list.get_event=[](void*,int32_t,v3_event* e)->v3_result {
        *e={}; e->type=V3_EVENT_NOTE_ON; e->sample_offset=317;
        e->note_on.pitch=pitch; e->note_on.velocity=108.f/127;
        return 0;
    };
    v3_event_list_cpp* list=&events;
    float audio[10][frames],expected[10][frames]{};
    float* channels[10],*reference[10];
    v3_audio_bus_buffers buffers[5]{};
    for (int i=0; i<buses*2; ++i) {
        channels[i]=audio[i]; reference[i]=expected[i];
        buffers[i/2].num_channels=2;
        buffers[i/2].channel_buffers_32=channels+(i/2)*2;
    }
    static v3_param_value_queue_cpp meter{};
    meter.queue.add_point=[](void*,int32_t,double value,int32_t*)->v3_result {
        assert(value>=0 && value<=1);
        return V3_OK;
    };
    static auto* queue=&meter;
    v3_param_changes_cpp feedback{};
    feedback.changes.add_param_data=[](void*,const v3_param_id*,int32_t*) {
        return reinterpret_cast<v3_param_value_queue**>(&queue);
    };
    auto* changes=&feedback;
    v3_process_data block{};
    block.output_params=reinterpret_cast<v3_param_changes**>(&changes);
    block.nframes=frames; block.num_output_buses=buses; block.outputs=buffers;
    block.input_events=reinterpret_cast<v3_event_list**>(&list);
    static Input mode(dpfPlugin+Inertia,0,0),left(dpfCC+22,317,0),right(dpfCC+23,317,1);
    static Input* inputs[]={&mode,&left,&right};
    v3_param_changes_cpp params{};
    params.changes.get_param_count=[](void*)->int32_t{return 3;};
    params.changes.get_param_data=[](void*,int32_t i){
        return reinterpret_cast<v3_param_value_queue**>(&inputs[i]);
    };
    auto* input=&params;
    block.input_params=reinterpret_cast<v3_param_changes**>(&input);
    float error=0;
    for (double sr:{44100.,48000.,96000.}) {
        v3_process_setup setup{V3_REALTIME,V3_SAMPLE_32,frames,sr};
        assert(proc.setup_processing(processor,&setup)==0);
        for(bool inertia:{false,true}) for (int n=36; n<52; ++n) {
            mode.normalized=inertia;
            pitch=n;
            assert(comp.set_active(component,1)==0);
            assert(proc.set_processing(processor,1)==0);
            for (auto& channel:audio) std::fill_n(channel,frames,123.f);
            assert(proc.process(processor,&block)==0);
            Engine engine;
            engine.studio.options.setup(pm::model::grain,0,multi);
            engine.set(Inertia,inertia);
            Event performance[]={{317,3,{0xb0,22,0}},{317,3,{0xb0,23,127}},
                                 {317,3,{0x90,uint8_t(n),108}}};
            engine.render(reference,frames,performance,3,sr,false);
            for (int ch=0; ch<2*buses; ++ch) {
                float peak=0;
                for (int i=0; i<frames; ++i) {
                    float x=audio[ch][i];
                    assert(std::isfinite(x) && std::abs(x)<=1 && (i>=317 || !x));
                    peak=std::max(peak,std::abs(x));
                    error=std::max(error,std::abs(x-expected[ch][i]));
                }
                bool active=action(n)%strokes!=Catch && ch<2;
                assert(active ? peak>0 : peak==0);
            }
            assert(proc.set_processing(processor,0)==0);
            assert(comp.set_active(component,0)==0);
        }
    }
    std::printf("%s: %d buses, max error %g\n",info.name,buses,error);
    assert(error<.00002);
    (*processor)->unref(processor);
    (*component)->base.terminate(component);
    (*component)->unref(component);
    (*factory)->unref(factory);
    assert(reinterpret_cast<bool(*)()>(dlsym(lib,"ModuleExit"))());
    dlclose(lib);
}
}
int main(int argc,char** argv) {
    assert(argc==3);
    check(argv[1],false);
    check(argv[2],true);
}
