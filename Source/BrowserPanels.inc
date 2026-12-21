// SPDX-License-Identifier: MIT
// Native presentation and actions for the shared HTML shell.
int browserCatalogSlot=-1,browserVisiblePanel=0;
bool browserFocus=false;
void browserWrite(int id,float value){
    if(id<0||id>=motion::storageEnd||!std::isfinite(value)||motion::output(id))return;
    if(id>=total&&id<motion::first){editParameter(id,true);parameterChanged(id,value);setParameterValue(id,value);editParameter(id,false);}
    else if(studioId(id))writeStudio(id,value);
    else write(id,value);
}
void browserLayout(bool catalog) override {
    namespace fx=pm::dsp::studio;
    if(panel.keyEditor.open()&&panel.keyEditor.sceneEdit)panel.selected=panel.keyEditor.selection(panel.book()).part;
    auto& p=panel.studioPanel;const auto mic=panel.micStrip();
    bool rebuild=catalog||browserCatalogSlot!=panel.selected;browserCatalogSlot=panel.selected;
    pm::ui::browser::studio(p,rebuild);pm::ui::browser::recording(p,mic,rebuild,browserVisiblePanel==1);
    pm::ui::browser::execution(panel.keyEditor,panel.book());
    if(rebuild){
        EM_ASM({Module.semillaCatalog=({groups:{Play:[],Body:[],Mix:[]},owners:{},categories:{},choices:{},profiles:[]});});
        for(int d=0;d<2;++d)for(int f=0;f<4;++f){
            int id=d*4+f;const char* group=f<2?"Body":"Mix";
            EM_ASM({Module.semillaCatalog.owners[$0]={slot:$1};Module.semillaCatalog.categories[$0]=([UTF8ToString($2),"Instrument"]);},id,d,group);
            if(d==panel.selected)EM_ASM({Module.semillaCatalog.groups[UTF8ToString($0)].push(String($1));},group,id);
        }
        for(int id:{int(Hardness),int(Bounce),motion::Friction})EM_ASM({Module.semillaCatalog.groups.Body.push(String($0));Module.semillaCatalog.categories[$0]=(["Body","Material","Particles"]);},id);
        EM_ASM({Module.semillaCatalog.groups.Mix.push(String($0));Module.semillaCatalog.categories[$0]=(["Mix","Output"]);},Master);
        EM_ASM({Module.semillaCatalog.groups.Play.push(String($0),String($1));},panel.selected*4+LevelA,Master);
        for(int i=0;i<int(std::size(profiles));++i)EM_ASM({Module.semillaCatalog.profiles.push({id:$0,name:UTF8ToString($1)});},i,profiles[i].name);
        for(int d=0;d<2;++d)EM_ASM({Module.semillaCatalog.owners[$0]={slot:$1};Module.semillaCatalog.categories[$0]=(["Body","Shell","Instrument"]);Module.semillaCatalog.choices[$0]=Module.semillaCatalog.profiles.map(p=>p.name);},ModelA+d,d);
        for(int f=pm::model::hands;f<=pm::model::rightTouch;++f)if(p.options.exposes(f))EM_ASM({(Module.semillaCatalog.groups.Player||=[]).push(String($0));Module.semillaCatalog.categories[$0]=(["Player","Hands","Variation"]);},p.options.base+f);
        for(int f=0;f<fx::globalCount;++f)EM_ASM({Module.semillaCatalog.categories[$0]=[$1?"Room Space FX Recording":"Shape FX Recording"];},p.global(f),f>=fx::syncNote&&f<=fx::impulse);
        for(int f=0;f<fx::count;++f)EM_ASM({Module.semillaCatalog.categories[$0]=(["Microphones","FX","Recording"]);},studioStart+f);
        for(int f=0;f<fx::localCount;++f)EM_ASM({Module.semillaCatalog.categories[$0]=(["Microphones","Recording"]);},p.local(mic,f));
        for(int f=0;f<pm::model::fields;++f)if(p.options.exposes(f))EM_ASM({(Module.semillaCatalog.categories[$0]||=[]).push("Studio","Model","I/O");},p.options.base+f);
    }
    EM_ASM({Module.semillaLayout=({slot:$0,count:2,max:2,slots:[],profile:$1,profileNote:$2,catalog:Module.semillaCatalog,studio:Module.pulsoStudio,recording:Module.pulsoRecording,key:Module.pulsoExecution,camera:{yaw:$3,pitch:$4,zoom:$5,x:$6,y:$7,focus:!!$8,vibration:!!$13},work:{factoryKits:[],mode:$9,modeId:$10,positions:[$11,$12]}});},panel.selected,int(panel.values[ModelA+panel.selected]),first+panel.padIndex(),panel.pose.yaw,panel.pose.pitch,panel.pose.zoom,panel.pose.pan.x,panel.pose.pan.y,browserFocus,panel.book().mode(),Executions::first+pm::play::Book::modeId,panel.get(motion::PositionA),panel.get(motion::PositionB),panel.pose.motion);
    for(int d=0;d<2;++d){
        const int model=int(panel.values[ModelA+d]);
        EM_ASM({Module.semillaLayout.slots.push({name:UTF8ToString($0),code:UTF8ToString($1)});},profiles[model].name,codes[model]);
    }
    for(int i=0;i<int(std::size(kits));++i)EM_ASM({Module.semillaLayout.work.factoryKits.push({id:$0,label:UTF8ToString($1)});},i,kits[i].name);
    EM_ASM({Module.onLayout(Module.semillaLayout);});
}
void browserAction(int action,float value,float other) override {
    auto write=[&](int id,float v){browserWrite(id,v);};
    if(pm::ui::browser::executionAction(panel.keyEditor,panel.book(),action,value,other,write,panel.selected)){flushExecution();repaint();return;}
    if(pm::ui::browser::recordingAction(panel.studioPanel,panel.micStrip(),action,value,write)){panel.cameraChanged();repaint();return;}
    switch(action){
    case 0:panel.selected=std::clamp(int(value),0,1);break;
    case 2:write(ModelA+panel.selected,value);break;
    case 3:write(ModelA+panel.selected,(int(panel.values[ModelA+panel.selected])+int(std::size(profiles))+(value<0?-1:1))%int(std::size(profiles)));break;
    case 7:play(first+panel.padIndex());break;
    case 8:browserFocus=!browserFocus;panel.pose.zoom=browserFocus?1.35:1;break;
    case 9:panel.pose.resetView();browserFocus=false;break;
    case 10:panel.pose.motion=!panel.pose.motion;break;
    case 12:panel.pose.yaw=value;panel.pose.pitch=std::clamp(other,-.81f,1.06f);break;
    case 13:panel.pose.zoom=std::clamp(value,.6f,1.8f);browserFocus=other!=0;break;
    case 14:panel.pose.pan.x=value;panel.pose.pan.y=other;break;
    case 80:if(value>=0&&value<int(std::size(kits)))panel.load(int(value),write);break;
    case 90:browserVisiblePanel=std::clamp(int(value),0,2);break;
    default:break;
    }
    panel.cameraChanged();repaint();
}
