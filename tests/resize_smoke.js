// Node simulation of the events issued by the three native draggable panels.
// Usage: node tests/resize_smoke.js [extracted source]
const fs=require('fs'),vm=require('vm'),assert=require('assert');
const source=fs.readFileSync(process.argv[2] || __dirname+'/../addon/panorama/scripts/hud/swift_demo_voice.js','utf8');
const xml=fs.readFileSync(__dirname+'/../addon/panorama/layout/hud/huddemocontroller.xml','utf8');
function run(width,height,dpi) {
    const panels={},tasks=[],errors=[];
    function panel(id){
        return panels[id]={id,style:{},SetHasClass(k,b){this[k]=b},SetPanelEvent(k,f){this[k]=f},
            AddClass(k){this[k]=true},DeleteAsync(){delete panels[id]}};
    }
    const root=Object.assign(panel('root'),{FindChildTraverse:id=>panels[id],actualuiscale_x:dpi,actualuiscale_y:dpi,
        actuallayoutwidth:width,actuallayoutheight:height,IsPlayingDemo:()=>true,GetDemoControllerState:()=>({})});
    const dock=Object.assign(panel('SwiftDemoVoiceDock'),{actualxoffset:300*dpi,actualyoffset:100*dpi});
    const menu=panel('SwiftDemoVoiceMenu');
    const native=id=>{
        assert(xml.match(new RegExp('id="'+id+'"[^>]*draggable="true"')));
        return panel(id);
    };
    const title=native('SwiftDemoVoiceHeaderToggle'),speaker=native('SwiftDemoVoiceDragHandle');
    const grip=native('SwiftResizeGrip');
    const $={GetContextPanel:()=>root,Msg:m=>errors.push(m),Schedule:(delay,fn)=>{if(delay===0)fn();else tasks.push([delay,fn])},
        RegisterEventHandler:(name,p,fn)=>p[name]=fn,CreatePanel:(type,parent,id)=>panel(id)};
    const ctx={$,GameInterfaceAPI:{ConsoleCommand(){}},GameStateAPI:{GetPlayerDataJSO:()=>[]}};
    vm.runInNewContext(source,ctx);
    const api=ctx.SwiftDemoVoice;
    const scale=n=>assert.equal(dock.style.transform,'scaleX('+n+') scaleY('+n+')');
    function frame(delay) {
        const active=tasks.splice(0);
        for(const task of active) if(task[0]===delay) task[1]();else tasks.push(task);
    }
    assert(grip.DragStart && grip.DragEnd,JSON.stringify(errors));
    assert(!grip.style.backgroundColor);
    scale(.68);
    function resize(w,h,initial,ratio,fast=false){
        const d={};
        assert(grip.DragStart(grip.id,d));
        const g=d.displayPanel;
        function set(n){
            const inset=(h===650?12:7)*initial;
            g.actualxoffset=(300+w*n-inset)*dpi;
            g.actualyoffset=(100+h*n-inset)*dpi;
        }
        if(!fast) {
            set(.64);frame(.016);scale(.64);
        }
        set(ratio); // no animation frame between final movement and drop
        grip.DragEnd(grip.id,g);
        assert(!panels.SwiftResizeHint);
        grip.onactivate(); // some clients deliver activation after drag
        frame(.016);frame(.12);
    }
    resize(360,650,.68,.52);
    scale(.52);
    resize(360,650,.52,.76,true);
    scale(.76);
    api.ToggleOpen();
    assert.equal(dock.style.width,'104px');
    assert.equal(panels.SwiftGripStroke0.style.opacity,'0');
    grip.onmouseover();
    assert.equal(panels.SwiftGripStroke0.style.opacity,'1');
    resize(104,56,.87,.1);
    scale(.60);
    api.ToggleOpen();
    scale(.76);
    grip.oncontextmenu();scale(.68);
    grip.onactivate();scale(.6);
    grip.oncontextmenu();scale(.68);
    for(const handle of [title,speaker]) {
        const d={};
        assert(handle.DragStart(handle.id,d));
        assert.equal(menu.visible,false);
        assert.equal(grip.visible,false);
        d.displayPanel.actualxoffset=160*dpi;
        d.displayPanel.actualyoffset=204*dpi;
        handle.DragEnd(handle.id,d.displayPanel);
        assert.equal(menu.visible,true);
        assert.equal(grip.visible,true);
        assert.equal(dock.style.position,'160px 204px 0px');
        if(handle===title){api.ToggleOpen();assert.equal(dock.style.width,'360px');}
        frame(.12);
    }
    assert(!errors.some(s=>s.includes("TypeError")),errors.join("\n"));
    console.log(width+'x'+height+': move, shrink, rapid drop, restore, click, compact and independent scale OK');
}
run(1920,1440,1440/1080);
run(1920,1080,1);
run(2560,1440,1440/1080);
run(3840,2160,2);
