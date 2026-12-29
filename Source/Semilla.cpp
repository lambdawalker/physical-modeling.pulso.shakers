// SPDX-License-Identifier: MIT
#include "DistrhoPlugin.hpp"
#include "vendor/pulso/common/include/pm/vst3/identity.hpp"
#include "Engine.hpp"
#include <cstring>
#include <sstream>

START_NAMESPACE_DISTRHO
using namespace semilla;
class Semilla final : public Plugin {
    static constexpr unsigned fxCount=pm::dsp::studio::count;
    static constexpr unsigned modelStart=total;
    Engine engine;
    bool running=false;
    pm::midi::EventOrder<MidiEvent> midi;
public:
    Semilla(): Plugin(motion::storageEnd,0,1) {
        engine.studio.options.setup(pm::model::grain,modelStart,DISTRHO_PLUGIN_NUM_OUTPUTS>2);
    }
    void initState(uint32_t,State& state) override{
        state.key="pulsoIR";state.label="Room impulse WAV";state.hints=kStateIsFilenamePath;
    }
    void setState(const char* key,const char* value) override {
        if(!std::strcmp(key,"pulsoIR")){engine.studio.measured.load(value,getSampleRate());return;}
        if(!std::strcmp(key,"executionPreview")){
            motion::Audition d;std::istringstream in(value);in>>d.part>>d.velocity;
            if(d.part<0||d.part>=2||d.velocity<1||d.velocity>127)return;
            for(int f=0;f<motion::Fields;++f){double x;if(!(in>>x)||!std::isfinite(x)||x<motion::specs[f].lo||x>motion::specs[f].hi)return;d.recipe.set(f,x);}
            std::string trailing;if(in>>trailing)return;engine.drafts.push(d);return;
        }
        if(std::strcmp(key,"stopPlayback")==0){engine.uiCommand.store(uiStop);return;}
    }
    const char* getLabel() const override { return DISTRHO_PLUGIN_NAME; }
    const char* getMaker() const override { return "Pulso"; }
    const char* getLicense() const override { return "MIT"; }
    const char* getName() const override {
        static const auto name = pm::vst3::display(DISTRHO_PLUGIN_NUM_OUTPUTS > 2 ? "Semilla Multi" : "Semilla", getVersion());
        return name.data();
    }
    int64_t getUniqueId() const override {
        return pm::vst3::id(getVersion(), DISTRHO_PLUGIN_NUM_OUTPUTS > 2);
    }
    uint32_t getVersion() const override { return d_version(1,3,0); }
#ifdef SEMILLA_MULTI
    void initPortGroup(uint32_t i, PortGroup& g) override {
        const char* names[]={"Left","Right","Room","Mic_B_1","Mic_B_2"};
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
        if(i>=motion::first){
            char name[64],symbol[64];
            std::snprintf(name,sizeof name,"Execution storage %u",i-motion::first);
            std::snprintf(symbol,sizeof symbol,"motion_%u",i-motion::first);
            p.name=name;p.symbol=symbol;p.hints=kParameterIsHidden|kParameterIsInteger|kParameterIsAutomatable;
            p.ranges.min=p.ranges.def=0;p.ranges.max=16777215;
            if(motion::output(i)){p.hints=kParameterIsOutput|kParameterIsHidden;p.ranges.min=-10;p.ranges.max=1000;}
            if(i==motion::Friction){p.name="Material friction";p.symbol="grain_friction";p.unit="%";p.hints=kParameterIsAutomatable;p.ranges.max=100;p.ranges.def=40;}
            return;
        }
        if(i>=modelStart){
            auto& control=p;
#include "vendor/pulso/common/include/pm/dsp/model_parameter.inc"
        }
        if(studioId(i)){
            auto& control=p;
            unsigned field=i-studioStart;
#include "vendor/pulso/common/include/pm/dsp/studio_parameter.inc"
            return;
        }
        if(executionId(i)){
            auto& executionParam=p;
#include <pm/play/parameter.inc>
        }
        if(depthField(i)){
            int field=depthSource(i);
            bool map=!isDepth(i);
            char name[80],symbol[64];
            const char* label=specs[field].name;
            snprintf(name,sizeof name,"%s variation%s",label,map?" CC":"");
            snprintf(symbol,sizeof symbol,"depth_%d%s",field,map?"_cc":"");
            p.name=name;p.symbol=symbol;p.unit=map?"":"%";
            p.hints=kParameterIsAutomatable;
            if(map||retired(i))p.hints|=kParameterIsHidden;
            if(map)p.hints|=kParameterIsInteger;
            p.ranges.min=p.ranges.def=0;p.ranges.max=map?120:100;
            return;
        }
        if(routeId(i)){
            const auto& target=specs[dialFor(i)];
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
        p.hints=outputId(i) ? kParameterIsOutput|kParameterIsHidden : kParameterIsAutomatable;
        if(retired(i))p.hints|=kParameterIsHidden;
        if (discrete(i)) {
            const unsigned choices=i==Division?std::size(divisions):i==Inertia?std::size(methods):std::size(profiles);
            p.hints|=kParameterIsInteger;
            auto* items=new ParameterEnumerationValue[choices];
            p.enumValues.values=items;
            p.enumValues.count=choices;
            p.enumValues.restrictedMode=true;
            for (unsigned k=0; k<choices; ++k) {
                items[k].value=float(k); items[k].label=i==Division?divisions[k]:i==Inertia?methods[k]:profiles[k].name;
            }
        }
        p.ranges.min=s.lo; p.ranges.max=s.hi; p.ranges.def=s.initial;
    }
    float getParameterValue(uint32_t i) const override {
        if(i>=motion::first)return engine.get(i);
        if(i>=modelStart)return engine.studio.options.v[i-modelStart];
        if(studioId(i))return engine.studio.get(i-studioStart,fxCount);
        return engine.get(i); }
    void setParameterValue(uint32_t i, float v) override {
        if(i>=motion::first){engine.set(i,v);return;}
        if(i>=modelStart){if(i<modelStart+pm::model::fields)engine.studio.options.set(i-modelStart,v);return;}
        if(studioId(i)){engine.studio.set(i-studioStart,v,fxCount);return;}
        engine.set(i,v); }
    void activate() override { running=false; engine.activate(); }
    void run(const float**, float** out, uint32_t frames, const MidiEvent* events, uint32_t size) override {
        // Preserve the original A/room pair indices. In one-mix mode all
        // additional buses, including the newly appended B pairs, are silent.
        for(unsigned ch=2;ch<DISTRHO_PLUGIN_NUM_OUTPUTS;++ch)std::fill_n(out[ch],frames,0.f);
        auto& time=getTimePosition();
        if (running && !time.playing) engine.endRolls();
        running=time.playing;
        const double bpm=time.bbt.valid?time.bbt.beatsPerMinute:120;
        engine.render(out,frames,midi.prepare(events,size),size,getSampleRate(),engine.studio.options.grouped(),bpm);
    }
};
Plugin* createPlugin() { return new Semilla; }
END_NAMESPACE_DISTRHO
