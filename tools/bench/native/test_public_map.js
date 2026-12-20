// Exercise the public map's actual status renderer with synthetic HTTP replies.
const assert=require('node:assert/strict');
const vm=require('node:vm');
const html=require('node:fs').readFileSync(require('node:path').join(__dirname,'../../../components/web_ui/index.html'),'utf8');
const js=html.split('<script>')[1].split('</script>')[0];
new vm.Script(js);
assert.doesNotMatch(html,/\/api\/system\/ota|otaUpload|otaConfirm|otaRefresh|otaFile/);
assert.match(html,/id="systemReboot"/);
function section(start,end){
 const a=html.indexOf(start), b=html.indexOf(end,a);
 assert(a>=0&&b>a,start);
 return html.slice(a,b);
}
const map=section('<section id="map"','</section>');
assert.match(map,/class="map-toolbar"[\s\S]*id="mapRadarStatus"[\s\S]*id="publicStatusHome"/);
assert.match(section('id="compactStatus"','</section>'),/wifiHealth[\s\S]*wgHealth[\s\S]*receiverHealth[\s\S]*beastHealth[\s\S]*dashboardMlat[\s\S]*id="uptime"/);
assert.equal(html.match(/id="uptime"/g).length,1);
assert(html.includes("$('publicStatusHome').append($('compactStatus'))"));
assert(html.includes("$('privateStatusHome').after($('compactStatus'))"));
const nodes={}, events={}, timers=new Set();
function $(id){
 if(!nodes[id]){
  const label={};
  nodes[id]={label,querySelector:()=>label};
 }
 return nodes[id];
}
let reply;
const ctx=vm.createContext({
 $,AbortController,authenticated:false,mapSession:1,mapViewVisible:()=>true,
 document:{hidden:false,addEventListener:(key,fn)=>events[key]=fn},
 setTimeout:(fn,ms)=>{assert.equal(ms,3000);timers.add(fn);return fn;},
 clearTimeout:fn=>timers.delete(fn),
 fetch:(url,opts)=>{
  assert.equal(url,'/api/map/status');
  assert.equal(opts.cache,'no-store');
  return reply();
 }
});
vm.runInContext(section('function serviceStatus(','function dashboardUnavailable(')+
 section('let publicOriginDue=','function mapZoomBy('),ctx);
const live={uptime_s:90060,station_connected:true,wg_enabled:true,wg_connected:true,
 beast_enabled:true,beast_connected:true,mlat_timestamps_enabled:true,mlat_sync:'synchronized'};
const response=data=>({ok:true,json:async()=>data});
const send=async changes=>{
 reply=()=>response({...live,...changes});
 await ctx.refreshPublicStatus(1);
};
const sync=()=>$('dashboardMlat').label.textContent;
async function run(){
 await send({});
 assert.equal(sync(),'Synchronized');
 assert.equal($('uptime').textContent,'1d 1h 1m');
 reply=()=>({ok:false});
 await ctx.refreshPublicStatus(1);
 assert.equal(sync(),'Unknown');
 assert.equal($('uptime').textContent,'\u2014');
 await send({uptime_s:2,mlat_sync:'unknown'});
 assert.equal(sync(),'Sync unknown');
 assert.equal($('uptime').textContent,'0h 0m');
 for(const key of ['beast_connected','wg_connected','station_connected']){
  await send({[key]:false});
  assert.equal(sync(),'Sync unknown');
 }
 await send({mlat_timestamps_enabled:false});
 assert.equal(sync(),'Disabled');
 await send({mlat_sync:undefined});
 assert.equal(sync(),'Sync unknown');
 await send({});
 let finish;
 reply=()=>new Promise(resolve=>finish=resolve);
 const late=ctx.refreshPublicStatus(1);
 assert.equal(timers.size,1);
 [...timers][0]();
 assert.equal(sync(),'Unknown');
 await send({uptime_s:65,mlat_sync:'synchronizing'});
 finish(response(live));
 await late;
 assert.equal(sync(),'Synchronizing');
 assert.equal($('uptime').textContent,'0h 1m');
 vm.runInContext('publicMapBusy=true',ctx);
 reply=()=>response({...live,uptime_s:121});
 await ctx.refreshPublicMap(false);
 await new Promise(resolve=>setImmediate(resolve));
 assert.equal(sync(),'Synchronized');
 assert.equal($('uptime').textContent,'0h 2m');
 ctx.document.hidden=true;
 events.visibilitychange();
 assert.equal(sync(),'Unknown');
 ctx.document.hidden=false;
 ctx.authenticated=true;
 await send({});
 assert.equal(sync(),'Unknown');
 assert.equal(timers.size,0);
 console.log('Public map layout, restart, timeout and feedback regression: PASS');
}
run().catch(e=>{console.error(e);process.exitCode=1;});
