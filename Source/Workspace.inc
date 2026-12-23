// SPDX-License-Identifier: MIT
// Product geometry and parameter policy shared by the plug-in, WebAssembly and SDL.
static pm::ui::NativeWorkspace makeWorkspace(){
    return pm::ui::NativeWorkspace{{650,66,470,444},{16,84,628,80},{16,164,628,346},638,80,false};
}
static void configureWorkspace(pm::ui::NativeWorkspace& native,Panel& panel,pm::ui::Canvas<> canvas){
    native.mapRight=true;
#ifdef PULSO_BROWSER_UI
    if(pm::ui::browser::sceneOnly){native.setView(canvas,false);return;}
#endif
    native.setView(canvas,panel.stripVisible()&&!panel.studioPanel.open);
    if(native.orient(panel.pose))panel.cameraChanged();
}
static void populateWorkspace(pm::ui::NativeWorkspace& native,Panel& panel){
    native.catalog.clear();
    for(int i:dials){if(!panel.enabled(i))continue;auto k=specs[i];const int v=depthId(i);
        native.add({i,v,panel.assignedCC(i),v>=0?panel.assignedCC(v):-1,k.name,i<4?"Left Body Mix":i<8?"Right Body Mix":"Body Mix",{},panel.get(i),k.lo,k.hi,k.initial,v>=0?panel.get(v):0,units(i)});
    }
    native.add({motion::Friction,-1,-1,-1,"Friction","Body Mix",{},panel.get(motion::Friction),0,100,40,0,{"%"},false});
    native.filter();
}
