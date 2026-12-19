'use strict';
// Times are demodulated levels, starting low. No synthetic final idle gap.
function decode(d) {
  const near=(v,t)=>Math.abs(v-t)<=t*.26+65;
  const raw={name:'RAW',bits:'',khz:38};
  function result(name,bits,khz=38,toggle=-1) {
    return {name,bits,khz,toggle};
  }
  for(const [name,n,lead,pause,mark,zero,one,khz] of [
    ['NEC',32,9000,4500,560,560,1690,38],
    ['Samsung',32,4500,4500,560,560,1690,38],
    ['Panasonic',48,3456,1728,432,432,1296,37],
    ['JVC',16,8400,4200,525,525,1575,38]
  ]) {
    const start=name==='JVC' && d.length===33 && near(d[0],mark) ? 0 : 2;
    if(d.length!==2*n+start+1 || (start && (!near(d[0],lead)||!near(d[1],pause)))) continue;
    let bits='';
    for(let i=start;i<d.length;i+=2) {
      if(!near(d[i],mark)) return raw;
      if(i+1<d.length) {
        if(near(d[i+1],zero)) bits+='0';
        else if(near(d[i+1],one)) bits+='1';
        else return raw;
      }
    }
    return result(name,bits,khz);
  }
  if([25,31,41].includes(d.length) && near(d[0],2400) && d[1]<740) {
    let bits='';
    for(let i=2;i<d.length;i+=2){
      if(!near(d[i-1],600)) return raw;
      if(near(d[i],600)) bits+='0';
      else if(near(d[i],1200)) bits+='1';
      else return raw;
    }
    return result('Sony SIRC',bits,40);
  }
  // RC5 starts with an unobservable high half-bit. RC6 has a double-width trailer bit.
  const rc6=near(d[0],2666)&&near(d[1],889);
  const unit=rc6?444:889;
  let levels=rc6?'':'1',bits='';
  for(let i=rc6?2:0;i<d.length;i++){
    const count=Math.round(d[i]/unit);
    if(count<1||count>(rc6?3:2)||Math.abs(d[i]-count*unit)>unit*.4) return raw;
    levels+=String(i%2).repeat(count);
  }
  const size=rc6?44:28;
  if(levels.length===size-1) levels+='1';
  if(levels.length!==size) return raw;
  for(let i=0;i<size;) {
    const w=rc6&&bits.length===4?2:1;
    const pair=levels.slice(i,i+2*w);
    const one=(rc6?'0':'1').repeat(w)+(rc6?'1':'0').repeat(w);
    if(pair===one) bits+='1';
    else if(pair===one.split('').reverse().join('')) bits+='0';
    else return raw;
    i+=2*w;
  }
  if(!bits.startsWith(rc6?'1000':'1')) return raw;
  return result(rc6?'RC6':'RC5',bits,36,rc6?4:2);
}

function alternating(frames){
  if(frames.length!==5) return [];
  const first=frames[0];
  if(frames.some(f=>f.name!==first.name||f.bits.length!==first.bits.length)) return [];
  return [...first.bits].flatMap((b,i)=>frames.every((f,k)=>Number(f.bits[i])===(Number(b)^(k%2)))?[i+1]:[]);
}

if(typeof module!=='undefined') module.exports={decode,alternating};
if(typeof document!=='undefined') {
document.body.innerHTML=`
<style>
*{box-sizing:border-box}body{margin:auto;max-width:1120px;padding:20px;background:#08121c;color:#e3edf8;font:15px system-ui}
header,section{display:flex;align-items:center;gap:9px;flex-wrap:wrap}header{justify-content:space-between}
a,#state,summary{color:#61e5d4}h1{font-size:25px}h2{font-size:17px;margin:18px 0 8px}
article{background:#102131;border:1px solid #264459;border-radius:12px;padding:14px;margin:12px 0}
button,select,input{font:inherit;background:#18364b;color:inherit;padding:8px;border:1px solid #426078;border-radius:6px;max-width:100%}
button,summary{cursor:pointer}button:hover,button.sel{background:#75efda;color:#08121c}button:disabled{opacity:.5}
canvas{width:100%;height:240px;background:#071621;touch-action:none;cursor:grab}#pan{width:100%}
pre,code{overflow-wrap:anywhere;white-space:pre-wrap}pre{max-height:180px;overflow:auto}#test{color:#ffb561}
small{color:#adc2d7}#library{max-width:200px}#rows code{flex:1;min-width:170px}#rows section{margin:5px 0}
</style>
<header><h1>Analizator IR</h1><a href="/ir/klima">Klimatyzacja IR</a><a href="/3main">Sandwitch</a><span id="state" role="status">Nasłuch wyłączony</span></header>
<section><button id="pause">Włącz nasłuch</button><button id="clear">Nowa seria</button>
<small>TSOP1738 · Naciśnij przycisk 5 razy, co najmniej 0,3 s między naciśnięciami.</small></section>
<article><section><strong id="info">Oczekiwanie na sygnał</strong><span id="test"></span></section>
<p><code id="bits"></code></p>
<canvas id="wave"></canvas><input id="pan" aria-label="Przesunięcie" type="range" min="0" max="0" value="0">
<section><button id="minus">−</button><button id="plus">+</button><button id="fit">Cała ramka</button>
<span id="measure">Najedź na przebieg, aby zmierzyć impuls.</span></section>
<details><summary>Czasy stanów 0 i 1 · µs</summary><pre id="times"></pre></details></article>
<section><label>Samsung TV · seria D <select id="samsung"><option value="11">Ciszej −</option><option value="7">Głośniej +</option><option value="15">Wycisz</option><option value="2">POWER</option><option value="18">Kanał +</option><option value="16">Kanał −</option><option value="1">Źródło</option><option value="26">Menu</option><option value="31">Info</option><option value="45">Powrót</option><option value="104">OK</option><option value="96">Góra</option><option value="97">Dół</option><option value="101">Lewo</option><option value="98">Prawo</option></select></label><button id="tvLoad">Załaduj kod</button></section>
<dialog id="importRaw" style="background:#102334;color:white;border:1px solid #477080;border-radius:12px">
<label>Czasy w µs oddzielone spacjami. Pierwszy i ostatni stan to 0.<br>
<textarea id="inputRaw" rows="7" style="width:100%"></textarea></label>
<p id="errorRaw" role="alert"></p>
<button id="displayRaw">Wyświetl wykres</button> <button id="cancelRaw">Anuluj</button></dialog>
<section><button id="copy">Kopiuj RAW</button><button id="paste">Wklej RAW</button><button id="csv">Eksport CSV</button>
<input id="label" placeholder="Nazwa przycisku" maxlength="60"><button id="save">Zapisz lokalnie</button>
<select id="library" aria-label="Zapisane ramki"></select><button id="load">Wczytaj</button></section>
<article><div id="frameNote"></div><section><label for="port">Wyjście IR</label><select id="port" style="min-width:145px" disabled></select><button id="ports">Odśwież</button>
<select id="freq" aria-label="Nośna">${[36,36.7,37,38,39,40].map(n=>`<option value="${n}">${n} kHz</option>`).join('')}</select>
<button id="send" disabled>Odtwórz</button><button id="loop" disabled>Test TX → RX</button></section>
<section><button id="onFlash" disabled>Zapisz do FLASH – IR ON</button>
<button id="offFlash" disabled>Zapisz do FLASH – IR OFF</button></section>
<p><small>Skieruj diodę na odbiornik. Turkus oznacza oryginał, pomarańczowy sygnał odebrany. Nośna jest szacowana z protokołu.</small></p>
<div id="message" role="status"></div></article>
<h2>Ostatnie naciśnięcia · kolejność transmisji</h2><div id="rows"></div><p id="toggle"></p>`;
const $=id=>document.getElementById(id);
const canvas=$('wave'),ctx=canvas.getContext('2d');
const total=d=>d.reduce((a,b)=>a+b,0);
let data=[],echo=[],history=[],scale=1,offset=0,drag=null;
let paused=true,busy=false,cursor=null,last=null;
const msg=s=>$('message').textContent=s;
const duration=()=>Math.max(1,total(data),total(echo));
const span=()=>duration()/scale;
function draw(){
  const w=canvas.clientWidth,h=240,r=devicePixelRatio;
  canvas.width=w*r; canvas.height=h*r;ctx.scale(r,r);
  offset=Math.max(0,Math.min(offset,duration()-span()));
  $('pan').max=Math.ceil(duration()-span()); $('pan').value=offset;
  const x=t=>30+(t-offset)*(w-40)/span();
  ctx.font='12px monospace';ctx.fillStyle='#bad0e0';ctx.strokeStyle='#213b4e';
  const step=Math.max(1,Math.ceil(span()/Math.max(1,Math.floor(w/95))));
  for(let t=Math.ceil(offset/step)*step;t<offset+span();t+=step){
    ctx.fillText(t+' µs',x(t),228);ctx.fillRect(x(t),24,.25,180);
  }
  ctx.fillText('1',7,55);ctx.fillText('0',7,168);
  ctx.beginPath();ctx.rect(29,0,w-29,210);ctx.clip();
  function trace(values,color,dy){
    let t=0;ctx.beginPath();ctx.moveTo(x(0),50+dy);
    ctx.strokeStyle=ctx.fillStyle=color;ctx.lineWidth=2;
    values.forEach((v,i)=>{
      const y=(i%2?50:165)+dy;
      ctx.lineTo(x(t),y);ctx.lineTo(x(t+v),y);
      if(!dy && x(v)-x(0)>45) ctx.fillText(v,x(t)+3,y-9);
      t+=v;
    });
    ctx.lineTo(x(t),50+dy);ctx.stroke();
  }
  trace(data,'#61e5d4',0);if(echo.length)trace(echo,'#ffb561',6);
}
function zoom(f,anchor=.5){
  const t=offset+span()*anchor;
  scale=Math.max(1,Math.min(128,scale*f));offset=t-span()*anchor;draw();
}
$('plus').onclick=()=>zoom(2);$('minus').onclick=()=>zoom(.5);
$('fit').onclick=()=>zoom(0);$('pan').oninput=e=>{offset=+e.target.value;draw()};
canvas.onwheel=e=>{e.preventDefault();zoom(e.deltaY<0?1.5:1/1.5,(e.offsetX-30)/(canvas.clientWidth-40))};
canvas.onpointerdown=e=>{canvas.setPointerCapture(e.pointerId);drag=[e.clientX,offset]};
canvas.onlostpointercapture=()=>drag=null;
canvas.onpointermove=e=>{
  const ratio=span()/(canvas.clientWidth-40);
  if(drag){offset=drag[1]+(drag[0]-e.clientX)*ratio;draw()}
  const t=offset+(e.offsetX-30)*ratio;
  let start=0;
  for(const [i,v] of data.entries()){
    if(t>=start&&t<start+v) $('measure').textContent=`#${i+1} · stan ${i%2} · ${v} µs · od ${start} µs`;
    start+=v;
  }
};
window.onresize=draw;
function show(d){
  data=d;echo=[];
  $('frameNote').textContent=canSend(d)?'':'Czasy poza zakresem nadajnika.';
  controls();
  scale=1;offset=0;
  const f=decode(d);
  $('info').textContent=`${f.name} · ${f.bits.length} bit · ${total(d)} µs`;
  $('bits').textContent=f.bits+(f.toggle>=0?' · Toggle '+f.bits[f.toggle]:'');
  $('test').textContent='';$('freq').value=f.khz;
  $('times').textContent=d.map((v,i)=>`#${i+1}  ${i%2}  ${v} µs`).join('\n');
  draw();
}
function rows(){
  $('rows').replaceChildren();
  history.forEach((f,i)=>{
    const row=document.createElement('section'),button=document.createElement('button'),code=document.createElement('code');
    button.textContent=(i+1)+' · '+f.name;
    button.onclick=()=>{if(!busy){pause(true);show(f.data)}};
    code.textContent=f.bits||f.data.join(' ');
    row.append(button,code);$('rows').append(row);
  });
  const a=alternating(history);
  $('toggle').textContent=history.length<5?`${history.length}/5`:a.length?'Naprzemienne bity (od 1) · '+a.join(', '):'Brak stałej alternacji w pięciu ramkach';
}
function pause(value){
  paused=value;$('pause').textContent=paused?'Włącz nasłuch':'Wstrzymaj';
  $('state').textContent=paused?'Pauza':'Nasłuch';
}
$('pause').onclick=()=>{
  if(busy)return;
  pause(!paused);
  if(paused)return;
  cursor=last=drag=null;
  data=[];echo=[];scale=1;offset=0;
  for(const id of ['times','bits','measure','test','frameNote','message'])$(id).textContent='';
  $('info').textContent='Oczekiwanie na ramkę…';
  controls();draw();
};
$('clear').onclick=()=>{if(!busy){history=[];last=null;cursor=null;rows()}};
// Samsung32, Flipper-IRDB LN32D403E2GCTC (see Samsung32.txt).
$('tvLoad').onclick=()=>{
  if(busy)return;
  const key=$('samsung'),cmd=Number(key.value),d=[4480,4480];
  for(const byte of [7,7,cmd,cmd^255]){
    for(let i=0;i<8;i++)d.push(560,byte&(1<<i)?1680:560);
  }
  d.push(560);
  pause(true);show(d);
  $('label').value='Samsung '+key.selectedOptions[0].text;
  msg($('label').value+' · 38 kHz · wybierz port i kliknij Odtwórz');
};
const packed=d=>d.map(t=>t.toString(16).padStart(4,'0')).join('');
function download(text,name){
  const a=document.createElement('a');a.href=URL.createObjectURL(new Blob([text]));a.download=name;a.click();setTimeout(()=>URL.revokeObjectURL(a.href),1000);
}
$('copy').onclick=async()=>{
  if(!data.length)return;
  const text=data.join(' ');
  try{await navigator.clipboard.writeText(text);msg('Skopiowano')}catch{prompt('Skopiuj czasy w µs',text)}
};
function canSend(d){
  return d.length<=1024 && total(d)<=800000 && d.every((v,i)=>v>=60 && v<=(i%2?65535:32000));
}
function displayRaw(text){
  const d=text.trim().split(/\s+/).map(Number);
  if(d.length<3||d.length>1024||!(d.length%2)||total(d)>800000||
     d.some(v=>!Number.isInteger(v)||v<1||v>65535)){
    $('errorRaw').textContent='Podaj nieparzystą liczbę czasów (3–1023), po 1–65535 µs, razem do 800 ms.';
    return;
  }
  $('importRaw').close();
  pause(true);show(d);
  canvas.scrollIntoView({block:'center'});
}
$('paste').onclick=()=>{
  if(busy)return;
  $('errorRaw').textContent='';
  $('importRaw').showModal();
  $('inputRaw').select();
};
$('cancelRaw').onclick=()=>$('importRaw').close();
$('displayRaw').onclick=()=>displayRaw($('inputRaw').value);
$('csv').onclick=()=>{
  if(!data.length)return;
  let csv='nr,stan,start_us,czas_us,rx_start_us,rx_czas_us\r\n',t=0,r=0;
  for(let i=0;i<Math.max(data.length,echo.length);i++){
    csv+=[i+1,i%2,data[i]?t:'',data[i],echo[i]?r:'',echo[i]].join(',')+'\r\n';
    t+=data[i]||0;r+=echo[i]||0;
  }
  download(csv,'ir.csv');
};
const key='sandwitch.ir.v1';
let saved=[];
try{saved=JSON.parse(localStorage.getItem(key)||'[]')}catch{msg('Brak dostępu do pamięci lokalnej')}
function library(){
  $('library').replaceChildren(...saved.map((f,i)=>new Option(f.label,i)));
}
library();
$('save').onclick=()=>{
  if(!data.length)return;
  const label=$('label').value.trim()||decode(data).name+' '+(saved.length+1);
  try{
    const next=[{label,data,khz:$('freq').value},...saved];
    localStorage.setItem(key,JSON.stringify(next));saved=next;library();msg('Zapisano w tej przeglądarce');
  }catch{msg('Błąd zapisu lokalnego')}
};
$('load').onclick=()=>{
  const f=saved[$('library').value];
  if(f&&!busy){pause(true);show(f.data);$('freq').value=f.khz}
};
const wait=ms=>new Promise(resolve=>setTimeout(resolve,ms));
async function request(path){
  const res=await fetch('/ir/'+path,{headers:{'X-IR':'1'},cache:'no-store',signal:AbortSignal.timeout(6000)});
  if(res.status===503) throw Error('Trwa wysyłka SMTPS. Spróbuj ponownie po zakończeniu sesji.');
  if(!res.ok) throw Error('HTTP '+res.status);
  return (await res.text()).trim();
}
async function read(id){
  const s=await request('r'+id);
  if(s==='-') return null;
  if(!/^\d+,\d+,(?:[0-9a-f]{4})+$/.test(s)) throw Error('Błąd danych IR');
  const [seq,time,raw]=s.split(',');
  return {seq:+seq,time:+time,data:raw.match(/..../g).map(v=>parseInt(v,16))};
}
let pending=null;
function setOutputs(options){
  const select=$('port'),old=select.value;
  select.replaceChildren(...options);
  if(options.some(o=>o.value===old))select.value=old;
  select.disabled=!options.length;
  controls();
}
function controls(){
  const disabled=!data.length||!canSend(data)||!$('port').options.length;
  $('send').disabled=$('loop').disabled=disabled;
  $('onFlash').disabled=$('offFlash').disabled=disabled||data.length>1019;
  if(data.length>1019)$('frameNote').textContent='FLASH mieści do 1019 czasów.';
}
async function outputs(start){
  try{
    const s=await request(start?'start':'ports');
    if(!/^\d+,\d+(?:,(?:[0-9a-f]{2}){0,30})*$/.test(s))throw Error('Błąd danych wyjść IR');
    const [id,mask,...names]=s.split(',');
    const options=[],decoder=new TextDecoder('windows-1250');
    for(let i=0;i<7;i++){
      if(!(Number(mask)&(1<<i)))continue;
      const bytes=(names.shift()||'').match(/../g)||[];
      const name=decoder.decode(Uint8Array.from(bytes,v=>parseInt(v,16))).trim();
      options.push(new Option('Port '+(21+i)+' IR'+(i+1)+(name?' '+name:''),i));
    }
    setOutputs(options);
    msg(options.length?'':'Brak wyjść skonfigurowanych jako Sterowanie IR');
    if(start)cursor=Number(id);
  }catch(e){setOutputs([]);throw e}
}
async function refreshOutputs(){
  if(busy||pending)return;
  busy=true;
  try{await outputs(false)}catch(e){msg(e.message)}finally{busy=false}
}
$('ports').onclick=refreshOutputs;
// Let the ESP finish closing the HTML connection before fetching metadata.
setTimeout(()=>{if(paused&&!$('port').options.length)refreshOutputs()},1200);
async function poll(){
  if(cursor===null){
    await outputs(true);
  }else{
    const f=await read(cursor);
    if(paused||busy||cursor===null)return;
    if(f){
      if(f.seq!==cursor+1){history=[];msg('Przepełnienie bufora. Rozpoczęto nową serię.')}
      cursor=f.seq;
      const repeat=last!==null && ((f.time-last)>>>0)<280;
      last=f.time;
      if(!repeat){
        history.push({...decode(f.data),data:f.data});
        history=history.slice(-5);rows();show(f.data);
      }
    }
  }
  if(!paused)$('state').textContent='Nasłuch';
}
async function run(){
  if(!paused&&!busy&&!document.hidden){
    try{pending=poll();await pending}catch(e){pause(true);$('state').textContent=e.message;cursor=null}
    finally{pending=null}
  }
  setTimeout(run,350);
}
$('onFlash').onclick=()=>send(false,'ON');
$('offFlash').onclick=()=>send(false,'OFF');
async function send(test,slot){
  if(busy||!data.length||!canSend(data))return;
  if(!$('port').value){msg('Brak wybranego wyjścia IR');return}
  const port=$('port').value,hz=Math.round(1000*$('freq').value);
  const target=$('port').selectedOptions[0].text+' · IR '+slot;
  if(slot&&!confirm('Nadpisać kod PROGRAMUJ IR dla '+target+'? '+data.length+' czasów, '+hz+' Hz.'))return;
  busy=true;pause(true);echo=[];draw();$('test').textContent='';
  try{
    if(pending)await pending;
    msg(slot?'Zapisywanie…':'Nadawanie…');
    const id=(crypto.getRandomValues(new Uint32Array(1))[0]||1).toString(16).padStart(8,'0');

    const packet=async(i,f,body)=>{
      if(await request('ac/'+id+packed([i,f])+body)!=='OK')throw Error('Brak potwierdzenia TX');
    };
    for(let i=0;i<data.length;i+=80)await packet(i,0,packed(data.slice(i,i+80)));
    if(slot){
      await packet(data.length,hz,port+(slot==='ON'?'n':'f'));
      msg('Zapisano i sprawdzono FLASH · '+target);
      return;
    }
    await packet(data.length,hz,port+(test?'x':''));
    msg('Wysłano');
    if(!test)return;
    const rx=[];
    let n;
    do{
      const answer=await request('echo/'+id+packed([rx.length]));
      if(!/^\d+,(?:[0-9a-f]{4})*$/.test(answer))throw Error('Błąd pomiaru TSOP. Powtórz test.');
      const [size,raw]=answer.split(',');
      n=+size;
      if(!n){$('test').textContent='Brak sygnału RX · skieruj diodę na TSOP';return}
      if(n>1024||!raw)throw Error('Niepełny odczyt RX');
      rx.push(...raw.match(/..../g).map(v=>parseInt(v,16)));
    }while(rx.length<n);
    echo=rx;
    const same=data.filter((v,k)=>Math.abs(v-echo[k])<=v*.25+100).length;
    $('test').textContent='TX → RX · '+(same===n&&n===data.length?'zgodne':'różnice')+
      ' · TX '+data.length+' / RX '+n+' · '+same+' zgodnych czasów';
    scale=1;offset=0;draw();
    canvas.scrollIntoView({block:'center'});
   }catch(e){msg(slot?'Brak potwierdzenia zapisu FLASH · '+target:e.message);$('test').textContent=e.message}
  finally{busy=false;cursor=null}
}
$('send').onclick=()=>send(false);$('loop').onclick=()=>send(true);
draw();run();
if(location.hash==='#klima'){
  const raw=sessionStorage.getItem('acRaw');
  if(raw){
    displayRaw(raw);
    const freq=sessionStorage.getItem('acHz')/1000;
    if([36,36.7,37,38,39,40].includes(freq))$('freq').value=freq;
  }
}
}
