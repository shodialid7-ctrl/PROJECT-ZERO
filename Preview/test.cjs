// Run from repo root with node and @napi-rs/canvas. No browser or UE required.
const fs=require('fs'),vm=require('vm'),assert=require('node:assert/strict'),{createCanvas}=require('@napi-rs/canvas');
const canvas=createCanvas(800,450),map=createCanvas(460,260),panel={};
const store=new Map(),document={querySelector:s=>s==='#scene'?canvas:s==='#map'?map:panel,
 createElement:()=>createCanvas(256,256),addEventListener(){}};
const source=fs.readFileSync(process.argv[2]||'Zero-Playtest.html','utf8').split('<script>')[1].split('</script>')[0];
const window={},localStorage={getItem:k=>store.get(k),setItem:(k,v)=>store.set(k,v)};
const context=vm.createContext({window,document,localStorage,performance,requestAnimationFrame(){},assert,console});
vm.runInContext(source,context);
const evaluate=s=>vm.runInContext(s,context);
evaluate('action("new");render()');
if(process.argv[3])fs.writeFileSync(process.argv[3],canvas.toBuffer('image/png'));
evaluate(`
function key(code){window.onkeydown({code,preventDefault(){}});window.onkeyup({code})}
function walk(x,y,quiet=true){
 for(let n=0;n<700&&state==='play';n++){
  if(hypot(x-run.x,y-run.y)<.064) return;
  run.a=atan2(y-run.y,x-run.x);held={KeyW:true,KeyC:quiet};update(.04)
 }
 throw Error(JSON.stringify({state,run,enemy,x,y}))
}
function take(id){
 run.a=atan2(points[id].y-run.y,points[id].x-run.x);
 assert.equal(findTarget(),id);key('KeyE');if(id!=='X')assert.ok(has(id));if(state==='log')key('Tab')
}
walk(2.65,6.5);take('L');key('KeyF');key('Tab');assert.equal(state,'log');key('Tab');
walk(3.45,6.1);take('N');walk(2.5,5.5);walk(2.5,3);take('K');
walk(2.5,6.5);walk(7.5,6.5);walk(7.5,2.5);walk(9.5,2.4);take('F');
walk(8.5,2.7);take('P');walk(9.75,3.45);take('G');
walk(7.5,3.45);walk(7.5,6.5);assert.ok(run.changed);
walk(4.5,6.5);take('T');walk(11.35,6.5);take('D');
walk(14.45,6.5);held={};for(let i=0;i<200&&state==='play';i++){held={KeyW:true};update(.04)}
assert.equal(state,'dead');action('load');assert.ok(has('D'));assert.equal(enemy.phase,'sleep');
walk(14.45,6.5);walk(14.45,1.5);walk(17.5,1.5);walk(17.5,4.5);walk(19.5,4.5);walk(19.5,2.5);walk(20.7,2.5);take('X');
assert.equal(state,'win');console.log('PASS: start, lamp, log, card, fuse, power, anomaly, camera, door, pursuit, death, checkpoint, stealth route, exit');
`);
