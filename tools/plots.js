(async function(){
 const root=document.getElementById('plots'), el=id=>document.getElementById(id);
 if(!root)return;
 document.head.appendChild(document.createElement('style')).textContent=`
 body{background:#bbb;color:#20242a;font:17px Arial;margin:16px}
 main{max-width:1550px;margin:auto}section{border:4px solid #808080;border-radius:26px;background:#eee;padding:18px;margin:14px 0}
 h2{margin:0 0 12px;font-size:23px}form[hidden]{display:none}form,nav,.row{display:flex;align-items:center;gap:12px;flex-wrap:wrap}
 button,select,input,a{font:inherit;border:1px solid #777;padding:7px;border-radius:7px;color:#18262d;background:white}
 button,a{cursor:pointer;background:#255e80;color:white;text-decoration:none}button:disabled{opacity:.5;cursor:default}
 input{width:85px}output{font-weight:bold}canvas{display:block;background:white}#now{width:100%}
 .scroll{overflow-x:auto;margin:14px 0;border:1px solid #999}p{margin:10px 0}label{line-height:2.4}
 #values span{padding:6px 12px;border-left:5px solid;background:white}#fault{color:#8f0019}
 `;
 root.innerHTML=`
 <nav><a href="/pomiar">Dane pomiarowe</a><a href="/rej">Rejestrator</a><a href="/main">Panel odczytowy</a><output id="record"></output></nav>
 <section><h2>Wykres bieżący</h2>
 <form id="live"><label>Kanał <select id="channel"></select></label>
 <label>Ostatnie <select id="windowSec"><option value="60">1 min</option><option value="300" selected>5 min</option><option value="900">15 min</option><option value="3600">60 min</option></select></label>
 <label>Odświeżanie <select id="rate"><option value="1">1 s</option><option value="2">2 s</option><option value="5">5 s</option><option value="10">10 s</option></select></label>
 <button id="pause" type="button">Wstrzymaj podgląd</button></form>
 <p class="row" id="values"></p><canvas id="now" height="305"></canvas><p id="fault"></p></section>
 <section><h2>Wykres archiwalny</h2>
 <div class="row"><label>Kanał <select id="sensor"></select></label><button id="prev">Wcześniejsze</button>
 <button id="next">Późniejsze</button><button id="latest">Najnowsze</button><output id="range"></output></div>
 <div class="scroll" id="scroll"><canvas id="past" height="405"></canvas></div>
 <p id="limits"></p><form id="settings" action="/lpc.cgi/A117" method="get" hidden>
 <label>Górna granica <input id="prgmax" type="number" min="10" max="1100" required></label>
 <label>Dolna granica −<input id="prgmin" type="number" min="0" max="200" required></label>
 <label>Próbek na jednostkę <input id="zaw" type="number" min="1" max="500" required></label>
 <label>Szerokość (px) <input id="sze" type="number" min="1000" max="30000" required></label>
 <button name="n_109_zapisz" type="submit">Ustaw</button></form></section>`;
 // The ESP and ENC each serve one response at a time.
 let queue=Promise.resolve(),leaving=false;
 function get(path){
  const task=queue.then(async()=>{
   if(leaving)throw Error();
   const controller=new AbortController(),timer=setTimeout(()=>controller.abort(),6000);
   try{
    const response=await fetch('/plot/'+path,{cache:'no-store',signal:controller.signal});
    if(!response.ok)throw Error();
    return await response.text();
   }finally{clearTimeout(timer)}
  });
  queue=task.catch(()=>{});
  return task;
 }
 const pad=v=>String(v).padStart(2,'0');
 const clock=t=>new Date(t).toLocaleTimeString('pl-PL',{hour12:false});
 const clamp=(v,a,b)=>Math.max(a,Math.min(v,b));
 const colors=['#006f96','#c24b08'];
 function axes(canvas,lo,hi,unit){
  const ctx=canvas.getContext('2d'),height=canvas.height-78;
  ctx.clearRect(0,0,canvas.width,canvas.height);
  ctx.font='13px Arial';ctx.fillStyle='#25262a';ctx.fillText(unit,8,17);
  const y=v=>25+height*(hi-v)/(hi-lo);
  function grid(v){
   ctx.strokeStyle=v===0?'#687483':'#d6dee6';ctx.beginPath();
   ctx.moveTo(54,y(v));ctx.lineTo(canvas.width,y(v));ctx.stroke();
   ctx.fillText(+v.toFixed(1),5,y(v)+5);
  }
  for(let i=0;i<=6;i++)grid(lo+(hi-lo)*i/6);
  if(lo<0 && hi>0)grid(0);
  return {ctx,y};
 }
 try{
  const lines=(await get('m')).split('\n'),[n,interval,state,selected]=lines.shift().split(',').map(Number);
  if(lines.length!==n)throw Error();
  el('record').textContent=(state===1?'Zapis co '+interval+' s':state===3?'Zapis wstrzymany':'Zapis wyłączony');
  if(!n){root.querySelectorAll('section').forEach(e=>e.remove());root.append('Brak skonfigurowanych czujników.');return}
  const decoder=new TextDecoder('windows-1250');
  const channels=lines.map((line,i)=>{
   const [id,p,kind,demo,hex]=line.split(',');
   const name=decoder.decode(Uint8Array.from(hex.match(/../g)||[],x=>parseInt(x,16)));
   const label='P'+p+' · '+(+demo?'DEMO · ':'')+name+(kind==='10'?' (%)':'');
   for(const key of ['channel','sensor'])el(key).add(new Option(label,i));
   return {id:+id,p:+p,demo:+demo,label,unit:kind==='10'?'%':'°C',scale:kind==='3'?1:16};
  });
  const duo=channels.map((c,i)=>c.demo?i:-1).filter(i=>i>=0);
  if(duo.length===2)el('channel').add(new Option('P1 + P2 · DEMO',-1,true,true),0);
  el('sensor').value=Math.max(0,channels.findIndex(c=>c.id===selected));
  const history=[];
  let paused=false,timer,active=false,total=0;
  function draw(){
   const canvas=el('now'),t=history.at(-1)?.t||Date.now(),span=1000*el('windowSec').value;
   const picks=+el('channel').value<0?duo:[+el('channel').value];
   const data=history.filter(row=>row.t>=t-span);
   const c=channels[picks[0]],vals=data.map(r=>r.values[picks[0]]).filter(Number.isFinite);
   const lo=c.demo?-15:Math.min(0,...vals)-2,hi=c.demo?40:Math.max(35,...vals)+2;
   canvas.width=Math.max(340,Math.round(canvas.clientWidth));
   const {ctx,y}=axes(canvas,lo,hi,c.unit);
   const x=ms=>55+(canvas.width-72)*(1+(ms-t)/span);
   const ticks=Math.max(2,Math.floor(canvas.width/115));
   for(let j=0;j<=ticks;j++){
    const ms=t-span*j/ticks;
    ctx.fillText(clock(ms),Math.min(x(ms)-22,canvas.width-59),canvas.height-18);
   }
   el('values').replaceChildren();
   picks.forEach((index,k)=>{
    const ch=channels[index],badge=document.createElement('span'),value=data.at(-1)?.values[index];
    badge.textContent=ch.label+'   '+(Number.isFinite(value)?value.toFixed(1):'—')+' '+ch.unit;
    badge.style.borderColor=colors[k];el('values').append(badge);
    ctx.strokeStyle=ctx.fillStyle=colors[k];ctx.lineWidth=2;ctx.beginPath();
    let last=0;
    for(const row of data){
     const v=row.values[index];
     if(!Number.isFinite(v)){last=0;continue}
     if(row.t-last>row.gap)ctx.moveTo(x(row.t),y(v));else ctx.lineTo(x(row.t),y(v));
     last=row.t;
    }
    ctx.stroke();
    if(Number.isFinite(value)){
     ctx.beginPath();ctx.arc(x(t),y(value),4,0,2*Math.PI);ctx.fill();
    }
   });
  }
  async function poll(){
   clearTimeout(timer);
   if(active||paused||document.hidden||leaving)return;
   active=true;
   try{
    const [count,...raw]=(await get('l')).split(',').map(Number);
    if(raw.length!==n||!raw.every(Number.isFinite))throw Error();
    total=count;
    const t=Date.now();
    history.push({t,gap:el('rate').value*2500+2000,values:raw.map((v,i)=>v===32767?null:v/channels[i].scale)});
    while(history.length && history[0].t<t-3600000)history.shift();
    draw();el('fault').textContent='';
   }catch{el('fault').textContent='Brak odczytu. Ponawiam połączenie…'}
   finally{active=false;if(!paused&&!leaving)timer=setTimeout(poll,el('rate').value*1000)}
  }
  el('live').onsubmit=e=>e.preventDefault();
  el('pause').onclick=()=>{
   paused=!paused;el('pause').textContent=paused?'Wznów podgląd':'Wstrzymaj podgląd';poll();
  };
  el('rate').onchange=poll;el('channel').onchange=el('windowSec').onchange=draw;
  window.addEventListener('resize',draw);
  document.addEventListener('visibilitychange',poll);
  window.addEventListener('pagehide',()=>{leaving=true;clearTimeout(timer)});
  window.addEventListener('pageshow',()=>{if(leaving){leaving=false;poll()}});
  let first=0,capacity=96,busy=false;
  async function archive(target,configure=false){
   if(busy)return;
   busy=true;
   const index=+el('sensor').value,c=channels[index];
   const controls=['sensor','prev','next','latest'];
   controls.forEach(k=>el(k).disabled=true);
   el('range').textContent='Pobieranie…';
   const canvas=el('past');canvas.width=800;
   try{
    const latest=target<0;let start=target<0?Math.max(0,total-capacity):target,records=[],end,high,low,step,width,alarmHi,alarmLo;
    while(true){
     const [header,data]=(await get('a'+index+'/'+start)).split('\n');
     const [count,offset,max,min,z,w,top,bottom,rows]=header.split(',').map(Number);
     if(offset!==start||data.length!==rows*12||!Number.isInteger(count))throw Error();
     if(!records.length){
      high=clamp(max,10,1100);low=clamp(min,0,200);step=clamp(z,1,500);width=clamp(w,1000,30000);
      alarmHi=top/c.scale;alarmLo=bottom/c.scale;
      capacity=Math.min(960,Math.floor((width-90)*step/27.2));
      if(target<0 && start!==Math.max(0,count-capacity)){start=Math.max(0,count-capacity);target=start;continue}
      first=start;end=Math.min(count,first+capacity);total=count;
      if(configure){
       for(const [key,value] of Object.entries({prgmax:high,prgmin:low,zaw:step,sze:width})){
        el(key).value=value;el(key).name='n_s_Wykr_'+key+'_'+String(c.id+1).padStart(3,'0');
       }
       el('settings').hidden=false;
      }
     }
     for(let i=0;i<rows && start<end;i++,start++){
      const stamp=parseInt(data.slice(i*12,i*12+8),16),v=parseInt(data.slice(i*12+8,i*12+12),16);
      const time=pad(stamp>>12&31)+':'+pad(stamp>>6&63)+':'+pad(stamp&63);
      const date=pad(stamp>>17&31)+'.'+pad(stamp>>22&15)+'.'+pad(stamp>>>26);
      records.push({time,date,value:v===32767?null:(v>=32768?v-65536:v)/c.scale});
     }
     if(start>=end)break;
     if(!rows)throw Error();
    }
    canvas.width=width;
    const {ctx,y}=axes(canvas,-low,high,c.unit);
    const dx=27.2/step;
    el('limits').textContent='Progi: '+alarmLo+' / '+alarmHi+' '+c.unit+' · fioletowy poniżej, zielony w zakresie, czerwony powyżej';
    records.forEach(({time,date,value},i)=>{
     const x=72+i*dx;
     if(i%(3*step)===0){
      ctx.fillStyle='#20242a';ctx.fillText(time,x-18,canvas.height-25);ctx.fillText(date,x-18,canvas.height-8);
     }
     if(value===null)return;
     ctx.fillStyle=value>alarmHi?'#ff0066':value<alarmLo?'#6633ff':'#55b65a';
     const cap=y(clamp(value,-low,high));
     ctx.fillRect(x,Math.min(cap,y(0)),Math.max(1,dx/2),Math.max(1,Math.abs(y(0)-cap)));
     if(step===1){ctx.fillStyle='#222';ctx.font='11px Arial';ctx.fillText(value.toFixed(1),x-5,cap+(value<0?13:-5))}
    });
    el('scroll').scrollLeft=latest?Math.max(0,records.length*dx+110-el('scroll').clientWidth):0;
    el('range').textContent=records.length?(first+1)+'–'+end+' / '+total:'Brak zapisów w wybranym zakresie';
   }catch{el('range').textContent='Nie udało się odczytać archiwum. Wybierz Najnowsze.'}
   finally{
    busy=false;controls.forEach(k=>el(k).disabled=false);
    el('prev').disabled=first===0;el('next').disabled=first+capacity>=total;
   }
  }
  el('sensor').onchange=()=>{el('settings').hidden=true;archive(-1,true)};
  el('prev').onclick=()=>archive(Math.max(0,first-capacity));
  el('next').onclick=()=>archive(first+capacity);
  el('latest').onclick=()=>archive(-1,el('settings').hidden);
  el('settings').onsubmit=()=>{leaving=true;clearTimeout(timer)};
  await poll();await archive(-1,true);
 }catch{root.innerHTML='<a href="/wykres1">Ponów pobieranie wykresów</a>'}
})();
