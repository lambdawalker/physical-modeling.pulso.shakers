// SPDX-License-Identifier: MIT
#include "DistrhoPlugin.hpp"
#include "Engine.hpp"
#include <cstring>

START_NAMESPACE_DISTRHO
using namespace semilla;
class Semilla final : public Plugin {
    static constexpr unsigned fxCount=pm::dsp::studio::count;
    static constexpr unsigned fxStart=total;
    Engine engine;
    bool running=false;
    pm::midi::EventOrder<MidiEvent> midi;
public:
    Semilla(): Plugin(fxStart+fxCount+pm::dsp::studio::extension(1),0,0) {}
    void setState(const char* key,const char*) override {
        if(std::strcmp(key,"stopPlayback")==0){engine.uiCommand.store(uiStop);return;}
    }
    const char* getLabel() const override { return DISTRHO_PLUGIN_NAME; }
    const char* getMaker() const override { return "Pulso"; }
    const char* getLicense() const override { return "MIT"; }
    uint32_t getVersion() const override { return d_version(1,0,0); }
#ifdef SEMILLA_MULTI
    void initPortGroup(uint32_t i, PortGroup& g) override {
        const char* names[]={"Left","Right","Room"};
        g.name=g.symbol=names[i];
    }
    void initAudioPort(bool, uint32_t i, AudioPort& p) override {
        char name[32];
        snprintf(name,sizeof name,"Output_%u",i+1);
        p.groupId=i/2;
        p.name=p.symbol=name;
    }
#endif
    void initParameter(uint32_t i, Parameter& p) override {
        if(i>=fxStart){
            auto& control=p;
            unsigned field=i-fxStart;
#include "vendor/pulso/common/include/pm/dsp/studio_parameter.inc"
            return;
        }
        auto& executionParam=p;
#include <pm/play/parameter.inc>
        if(i>=depthStart){
            int field=Depths::source(i);
            bool map=Depths::mapping(i);
            char name[80],symbol[64];
            const char* label=specs[field].name;
            snprintf(name,sizeof name,"%s variation%s",label,map?" CC":"");
            snprintf(symbol,sizeof symbol,"depth_%d%s",field,map?"_cc":"");
            p.name=name;p.symbol=symbol;p.unit=map?"":"%";
            p.hints=kParameterIsAutomatable;
            if(map)p.hints|=kParameterIsHidden|kParameterIsInteger;
            p.ranges.min=p.ranges.def=0;p.ranges.max=map?120:100;
            return;
        }
        if(i>=mapStart){
            const auto& target=specs[i-mapStart];
            char name[64],symbol[64];
            snprintf(name,sizeof name,"%s CC",target.name);
            snprintf(symbol,sizeof symbol,"%s_cc",target.symbol);
            p.name=name;p.symbol=symbol;
            p.hints=kParameterIsInteger|kParameterIsHidden|kParameterIsAutomatable;
            p.ranges.min=p.ranges.def=0;p.ranges.max=120;
            return;
        }
        const auto& s=specs[i];
        p.name=s.name; p.symbol=s.symbol; p.unit=s.unit;
        p.hints=i>=count ? kParameterIsOutput|kParameterIsHidden : kParameterIsAutomatable;
        if (discrete(i)) {
            const unsigned choices=i==Division?std::size(divisions):std::size(profiles);
            p.hints|=kParameterIsInteger;
            auto* items=new ParameterEnumerationValue[choices];
            p.enumValues.values=items;
            p.enumValues.count=choices;
            p.enumValues.restrictedMode=true;
            for (unsigned k=0; k<choices; ++k) {
                items[k].value=float(k); items[k].label=i==Division?divisions[k]:profiles[k].name;
            }
        }
        p.ranges.min=s.lo; p.ranges.max=s.hi; p.ranges.def=s.initial;
    }
    float getParameterValue(uint32_t i) const override {
        if(i>=fxStart)return engine.studio.get(i-fxStart,fxCount);
        return engine.get(i); }
    void setParameterValue(uint32_t i, float v) override {
        if(i>=fxStart){engine.studio.set(i-fxStart,v,fxCount);return;}
        engine.set(i,v); }
    void activate() override { running=false; engine.activate(); }
    void run(const float**, float** out, uint32_t frames, const MidiEvent* events, uint32_t size) override {
        auto& time=getTimePosition();
        if (running && !time.playing) engine.endRolls();
        running=time.playing;
        const double bpm=time.bbt.valid?time.bbt.beatsPerMinute:120;
        engine.render(out,frames,midi.prepare(events,size),size,getSampleRate(),DISTRHO_PLUGIN_NUM_OUTPUTS==6,bpm);
    }
};
Plugin* createPlugin() { return new Semilla; }
END_NAMESPACE_DISTRHO
