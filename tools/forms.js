(async function(){
 let teaching=false;
 document.addEventListener('click',async event=>{
  const button=event.target.closest('button[data-learn]');
  if(!button || teaching)return;
  teaching=true;
  const title=button.textContent;
  const request=async path=>{
   const r=await fetch('/ir/'+path,{headers:{'X-IR':'1'},cache:'no-store'});
   if(!r.ok)throw Error();
   return r.text();
  };
  try{
   button.textContent='Uruchamianie...';
   const id=await request('learn/'+button.dataset.learn);
   if(!/^\d{4}$/.test(id))throw Error();
   button.textContent='Nacisnij pilot (10 s)';
   for(let i=0;i<30;i++){
    await new Promise(resolve=>setTimeout(resolve,400));
    const status=await request('status/'+id);
    if(status==='OK'){alert(title+' - zapisano do FLASH (38 kHz)');return}
    if(status!=='WAIT')break;
   }
   throw Error();
  }catch{alert(title+' - brak potwierdzenia zapisu. Sprawdz odbior IR i sprobuj ponownie.')}
  finally{button.textContent=title;teaching=false}
 });
 const nodes=[...document.querySelectorAll('script.cfg')];
 if(!nodes.length) return;
 const form=nodes[0].closest('form');
 try {
  if(!form || !document.getElementById('cfgEnd')) throw Error('Incomplete form');
  const compressed=Uint8Array.from(atob('PACKED_FORMS'),c=>c.charCodeAt(0));
  const stream=new Blob([compressed]).stream().pipeThrough(new DecompressionStream('gzip'));
  const templates=await new Response(stream).json();
  const decoder=new TextDecoder('windows-1250');
  const bytes=s=>Uint8Array.from(s,c=>c.charCodeAt(0));
  const hex=s=>Uint8Array.from(s.match(/../g)||[],v=>parseInt(v,16));
  const pad=i=>String(i).padStart(3,'0');
  function text(s){
   const el=document.createElement('span');
   el.textContent=decoder.decode(hex(s));
   return el.innerHTML;
  }
  function limits([_,number,unit], rows){
   let html='<div class="corner-radius4" style="width:550px;height:830px"><div class="corner-radius3" style="width:520px;height:800px"><b class="css-font-style">Progi Alarmowe dla powiadamiania</b><br><br>';
   rows.forEach((values,j)=>{
    for(let i=0;i<2;i++){
     const field=(part,len,value)=>`<input class="textbox" type="text" style="width:${len*10}px" size="${len}" maxlength="${len}" name="n_s_pEtr${'gdtm'[j]}${part}${i+1}_${pad(number)}" value="${value}">`;
     const label=['godzinny','dobowy','tygodniowy','miesieczny'][j];
     html+=`<span class="css_list">Prog ${i+1} (${label}) ${field('d',7,values[i*2])} . ${field('u',5,values[i*2+1])} ${text(unit)}</span><br>`;
    }
    html+='<br>';
   });
   return html+'</div></div>';
  }
  function portName(name,saved){
   return text(name)+(saved==null || +saved===3?'':' <small style="color:#ffbd66">Brak '+['ON i OFF','OFF','ON'][+saved]+'</small>');
  }
  function rotationSave(rows){
   // Compact all 104 checkboxes into a single bounded field for both CGI parsers.
   form.addEventListener('formdata',({formData:d})=>{
    const masks=Array(13).fill(0);
    for(const key of [...d.keys()]){
     const m=/^n_s_Rot_akt(00[1-8])_(\d{3})$/.exec(key);
     if(m){ masks[+m[2]-1]|=1<<(+m[1]-1); d.delete(key) }
    }
    d.delete('n_s_xxROTxx');
    d.set('n_s_Rplan_001',masks.map(pad).join(''));
    d.delete('n_109_zapisz');
    d.append('n_109_zapisz','');
   });
   form.addEventListener('submit',e=>{
    const value=k=>form.elements.namedItem('n_s_Rot_'+k+'_001').value;
    const plan=new FormData(form).get('n_s_Rplan_001');
    if(!Number(plan))return;
    const missing=rows.find(([,i,,,name,saved])=>saved!=null && +saved!==3 && +plan.slice(3*i-3,3*i));
    let msg='';
    if(missing)msg='Port '+missing[0]+' - zaprogramuj obie ramki IR (ON i OFF).';
    else if(!/^([01]?[0-9]|2[0-3]):[0-5][0-9]$/.test(value('sta')))msg='Sprawdz godzine startu.';
    else if(!+value('dob') && (!/^\d{1,2}:[0-5]\d$/.test(value('int')) || !+value('int').replace(':','')))msg='Ustaw niezerowy interwal gg:mm.';
    else if(!/^\d{1,2}:[0-5]\d$/.test(value('rea')))msg='Sprawdz opoznienie mm:ss.';
    if(msg){e.preventDefault();alert(msg)}
   });
  }
  function classicRotation(rows){
   let html='<input type=checkbox name=n_s_xxROTxx class="regular-checkbox checkbox" checked><table style="color:#ccc"><tr><th>Port</th><th>Typ</th>';
   for(let j=1;j<=8;j++) html+='<th width=30>'+j+'</th>';
   html+='<th>Nazwa portu</th></tr>';
   for(const [port,index,mode,mask,name,saved] of rows){
    html+=`<tr><td>${port}</td><td>${+mode?'IR':'PK'}</td>`;
    for(let j=0;j<8;j++){
     const id=pad(j+1)+'_'+pad(index);
     html+=`<td><input type=checkbox id="wr_checkboxS${id}" name="n_s_Rot_akt${id}" class="regular-checkbox checkbox" ${mask>>j&1?'checked':''}><label for="wr_checkboxS${id}"></label></td>`;
    }
    html+='<td>'+portName(name,saved)+'</td></tr>';
   }
   return html+'</table><p style="color:#eee">Puste etapy i niezaznaczone porty sa pomijane.</p>';
  }
  function rotation(rows){
   const matrix=document.createElement('section');
   let html='<h2>Rotacja</h2><p>Zaznacz wyj&#347;cia aktywne w kolejnych etapach cyklu. Puste etapy s&#261; pomijane.</p><input hidden type=checkbox name=n_s_xxROTxx checked><div class=steps><table><thead><tr><th>Port</th><th>Typ</th>';
   for(let j=1;j<=8;j++) html+='<th>'+j+'</th>';
   html+='<th>Nazwa portu</th></tr></thead><tbody>';
   for(const [port,index,mode,mask,name,saved] of rows){
    html+='<tr><th>'+Number(port)+'</th><td><b>'+(+mode?'IR':'PK')+'</b></td>';
    for(let j=0;j<8;j++){
     const id=pad(j+1)+'_'+pad(index);
     html+='<td><input aria-label="Port '+Number(port)+', etap '+(j+1)+'" type=checkbox name="n_s_Rot_akt'+id+'" '+(mask>>j&1?'checked':'')+'></td>';
    }
    html+='<td>'+portName(name,saved)+'</td></tr>';
   }
   matrix.innerHTML=html+'</tbody></table></div>'+(rows.length?'':'<p>Ustaw co najmniej jeden port jako przeka&#378;nik lub sterowanie IR.</p>');
   return matrix;
  }
  function rotationLayout(matrix){
   const style=document.createElement('style');
   style.textContent=`
    #rot{max-width:980px;margin:20px auto;color:#e5eff8;font:16px system-ui;text-align:left}
    #rot section{background:#102131;border:1px solid #264459;border-radius:14px;padding:18px;margin:12px 0}
    #rot h2,#rot h3{margin:0 0 12px}#rot p{color:#abc3d5;margin:6px 0 14px;font-size:14px}
    #rot .steps{overflow:auto}#rot table{border-collapse:collapse;width:100%;color:inherit;font:inherit}
    #rot th,#rot td{text-align:center;padding:6px;min-width:34px;border-bottom:1px solid #284253}
    #rot thead,#rot tr:hover{background:#19344a}#rot thead{color:#a6c4d9}
    #rot tr>:last-child{text-align:left;min-width:128px}#rot b{color:#75efda;font-size:13px}
    #rot input[type=checkbox]{width:25px;height:25px;accent-color:#61e5d4;cursor:pointer;vertical-align:middle}
    #rot .fields{display:grid;grid-template-columns:repeat(auto-fit,minmax(230px,1fr));gap:16px}
    #rot label{display:grid;gap:6px;color:#bad0e0;font-size:14px}
    #rot select,#rot input[type=text]{box-sizing:border-box;width:100%!important;height:42px;padding:8px 12px;background:#081621;color:white;border:1px solid #426078;border-radius:7px;font:17px system-ui}
    #rot button{background:#75efda;color:#081621;border:0;border-radius:8px;padding:12px 26px;font:bold 16px system-ui;cursor:pointer}
   `;
   const fields=(title,items,note)=>{
    const card=document.createElement('section');
    card.innerHTML='<h3>'+title+'</h3><div class=fields></div><p>'+note+'</p>';
    for(const [key,caption] of items){
     const label=document.createElement('label');
     label.innerHTML=caption;
     label.append(form.elements.namedItem('n_s_Rot_'+key+'_001').cloneNode(true));
     card.querySelector('.fields').append(label);
    }
    return card;
   };
   const save=form.querySelector('button[name=n_109_zapisz]');
   const schedule=fields('Harmonogram',[['dob','Cykl dobowy'],['int','Interwa&#322; (gg:mm)'],['sta','Godzina startu (gg:mm)']],'Interwa&#322; obowi&#261;zuje przy wy&#322;&#261;czonym cyklu dobowym.');
   const alarm=fields('Temperatura i alarm',[['max','Pr&#243;g alarmu (&deg;C)'],['min','Zatrzymanie rotacji (&deg;C)'],['rea','Op&#243;&#378;nienie (mm:ss)'],['hist','Histereza (&deg;C)']],'Port 1 ustaw jako Temperatura, a port 33 jako Termostat (alarm).');
   const originalId=form.id;
   const tile=document.createElement('section');
   tile.className='corner-radius';
   tile.style.cssText='box-sizing:border-box;width:min(980px,calc(100% - 20px));height:auto;margin:0 10px 20px;padding:14px 18px 22px;font-size:16px';
   tile.innerHTML=`<style>
    #rotationClassic header{display:flex;align-items:center;justify-content:space-between;gap:12px;flex-wrap:wrap;margin-bottom:16px}
    #rotationClassic table{margin:auto}
    #rotationClassic .rot-settings>table:first-of-type{width:100%;border-spacing:0 6px}
    #rotationClassic th{color:#9edf0f;padding:6px}
    #rotationClassic tr+tr td{border-top:1px solid #ffffff20;padding:4px}
    #rotationClassic .rot-settings{overflow-x:auto}
   </style><header><strong class="css-font-style">Rotacja</strong></header><div class="rot-settings"></div>`;
   tile.id='rotationClassic';
   const bar=tile.querySelector('header');
   tile.lastElementChild.append(...form.childNodes);
   const modern=[style,matrix,schedule,alarm,save.cloneNode(true)];
   modern[4].className='';
   const toggle=document.createElement('button');
   toggle.type='button';
   toggle.className='css_button';
   let alternate=false;
   function caption(){
    toggle.textContent=alternate?'Widok klasyczny':'Nowy widok';
   }
   toggle.onclick=()=>{
    const values=new Map(Array.from(form.elements,e=>[e.name,e.type==='checkbox'?e.checked:e.value]));
    alternate=!alternate;
    form.id=alternate?'rot':originalId;
    if(alternate)form.replaceChildren(toggle,...modern);
    else {bar.append(toggle);form.replaceChildren(tile)}
    for(const e of form.elements){
     if(!e.name || !values.has(e.name) || e===save || e===modern[4])continue;
     if(e.type==='checkbox')e.checked=values.get(e.name);
     else e.value=values.get(e.name);
    }
    caption();
   };
   caption();
   bar.append(toggle);
   form.append(tile);
  }
  function logic(selected,rows){
   let txtA=`<select name="n_s_SWX " ><option value='0'          >--- --- --- </option>`;
   let txtWy=`<select name="n_s_SigWy">`;
   const ops=[];
   let outputName='',outputMode,irReady;
   const two=n=>String(n).padStart(2,'0');
   for(const row of rows){
    if(row[0]==='G'){
     const [,op,bits,out,...pairs]=row.map(Number);
     const id='ABCDEFG'[ops.length];
     ops.push(op);
     window['tabSel'+id]=pairs.filter((_,i)=>!(i%2));
     window['tabSelI'+id]=pairs.filter((_,i)=>i%2);
     window['Bin'+id]=window['tabSel'+id].map((_,i)=>bits>>i&1);
     window['Out'+id]=out&1;
     continue;
    }
    const i=+row[0], mode=+row[1], name=text(row[2]);
    if([2,9,3,4,10].includes(mode)){
     txtA+=`<option value='${i+1}'          >${mode===9?'T: ':''}${name}</option>`;
     if(mode===9) txtA+=`<option value='${i+61}'          >W: ${name}</option>`;
    }
    if(i>=20 && (mode===0 || (mode===8 && i<27))){
     const label=name || 'Port '+(i+1);
     if(i-20===+selected){
      outputName=label;
      outputMode=mode;
      irReady=+row[3]===3;
     }
     txtWy+=`<option value='${i-20}' ${i-20===+selected?'selected':''}>${label}</option>`;
    }
   }
   function send(value){
    const url=new URL(form.action,document.baseURI);
    url.search='?n_s_LG='+value;
    location.assign(url.href);
   }
   form.addEventListener('change',e=>{
    if(e.target.name==='n_s_SigWy') send(two(e.target.value));
   });
   form.addEventListener('submit',e=>{
    e.preventDefault();
    const data=new FormData(form);
    if(data.get('n_s_SigWy')!==String(selected)) return;
    const field=key=>two(data.get('n_s_'+key));
    const active=+field('OL0g')!==0;
    if(active && outputMode===8 && !irReady)
     return alert('Zaprogramuj najpierw obie ramki IR ON i OFF.');
    // One complete record, in s_Logic order. Changing ports only sends the ID.
    let value=two(selected)+outputMode, valid=0;
    for(const [letters,width] of [['abcd',8],['ef',4],['g',2]]){
     let next=0;
     for(const [index,id] of [...letters].entries()){
      let inputs='',buffers='',linked=false;
      for(let j=1;j<=width;j++){
       const source=field((width===8?'SW':'SP')+j+id),buffer=field('OL'+j+id);
       inputs+=source; buffers+=buffer;
       if(+source && +buffer && (width===8 || valid&(1 << (+source-1)))) linked=true;
      }
      const op=field('OL0'+id);
      if(active && +op && !linked) return alert('Brak aktywnego wejscia bramki '+id.toUpperCase());
      if(+op) next|=1<<index;
      value+=inputs+buffers+op;
     }
     valid=next;
    }
    send(value);
   });
   Object.assign(window,{txtA:txtA+'</select>',txtWy:txtWy+'</select>',txtB:[],txtC:[],txtD:[],txtE:[],txt:[],ZdAkt:'',tabSelLog1:ops.slice(0,4),tabSelLog2:ops.slice(4,6),tabSelLog3:ops.slice(6)});
   return decoder.decode(bytes(templates.HttpScriptLogic_1)).replace('<div id="tu_selWy">',
    `<div id="logicResult" style="position:absolute;left:1598px;top:602px;width:272px;color:white;font:15px Arial;overflow-wrap:anywhere">${outputName}</div><div id="tu_selWy">`);
  }
  function outputForm(key, number){
   const fragment=document.createElement('template');
   const name=key==='timer'?'HttpTimer':'HttpTermost';
   fragment.innerHTML=decoder.decode(bytes(templates[name])).replace(/_000\b/g,'_'+pad(number));
   return fragment.content;
  }
  function timerFields(fragment, number, mask, times){
   times.forEach((value,i)=>{
    const part=i<4?'ON':'OF';
    fragment.querySelector(`[name=n_s_Tim_godz${part}${i%4+1}_${pad(number)}]`).defaultValue=value;
   });
   for(let day=1;day<=7;day++){
    fragment.querySelector(`[name=n_s_Tim_akt${day}_${pad(number)}]`).defaultChecked=Boolean(mask>>>(day-1)&1);
   }
   fragment.querySelector(`[name=n_s_Tim_akt8_${pad(number)}]`).value=mask&128?'tak':'nie';
  }
  function thermostatFields(fragment, [number,port,threshold,hysteresis,delay], [selected,...ports]){
   const field=name=>fragment.querySelector(`[name=n_s_Term_${name}_${pad(number)}]`);
   fragment.querySelector(`#n_s_Term_nr_wy_${pad(number)}`).textContent=String(port).padStart(2,'0');
   field('prog').defaultValue=threshold;
   field('hist').defaultValue=hysteresis;
   field('czas_reak').defaultValue=delay;
   const sensor=field('seltempwilg');
   const units=['prog','hist'].map(key=>field(key).nextElementSibling);
   function updateUnits(){
    for(const unit of units)unit.textContent=sensor.value.startsWith('W')?'%':'\u00b0C';
   }
   sensor.addEventListener('change',updateUnits);
   sensor.replaceChildren(...[0,...ports.map(Number)].map(code=>{
    const port=code&127;
    const prefix=code&128?'W':'T';
    const label=code&128?'Wilgot. port ':'Temp. port ';
    return new Option(port?label+port:' ---- ',prefix+String(port).padStart(2,'0'),+selected===code,+selected===code);
   }));
   updateUnits();
  }
  let draw=false,matrix;
  for(const node of nodes){
   const [header,...rows]=node.textContent.split('\n').map(line=>line.split(','));
   const [key,...changes]=header;
   let html;
   if(key==='timer'||key==='thermostat'){
    const [number, ...settings]=changes;
    const fragment=outputForm(key,number);
    if(key==='timer') timerFields(fragment,number,Number(settings[0]),settings.slice(1));
    else thermostatFields(fragment,changes,rows[0]);
    node.before(fragment);
    node.remove();
    continue;
   }
   if(key==='limits') html=limits(header,rows);
   else if(key==='rotation'){rotationSave(rows);matrix=rotation(rows);html=classicRotation(rows);}
   else if(key==='logic'){html=logic(header[1],rows);draw=true}
   else {
    const data=bytes(templates[key]);
    for(const change of changes){
     const [offset,value]=change.split(':');
     data.set(hex(value),+offset);
    }
    html=decoder.decode(data);
    if(key==='HttpWeCyfr'){
     const [selected,...ports]=rows[0].map(Number);
     const options=[0,...ports].map(port=>
      `<option value="P${pad(port).slice(-2)}" ${selected===port?'selected':''}>${port?'port '+port:' ---- '}</option>`);
     html=html.replace('v_selautowe',options.join(''));
    }
   }
   node.insertAdjacentHTML('beforebegin',html);
   node.remove();
  }
  const rx=form.querySelector('select[name^="n_s_Lora_rx_"]');
  if(rx){
   const fields=[...form.querySelectorAll('select[name^="n_s_Lora_"]')];
   const save=form.querySelector('button[name=n_109_zapisz]');
   const tile=document.createElement('section');
   tile.id='radioSettings';
   tile.innerHTML=`
    <style>
     #radioSettings{box-sizing:border-box;width:min(720px,100%);margin:14px auto;padding:22px;border:1px solid #49545d;border-radius:18px;background:#22282e;color:#f5f8fa;font:16px/1.35 Arial;text-align:left;color-scheme:dark}
     #radioSettings .fields{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:14px 20px}
     #radioSettings label{display:grid;gap:6px;min-width:0;color:#cedae2;font:15px Arial}
     #radioSettings :is(select,input){box-sizing:border-box;width:100%;min-width:0;height:40px;padding:0 10px;background:#11171c;color:white;border:1px solid #53606a;border-radius:7px;font:16px Arial;appearance:auto}
     #radioSettings button{cursor:pointer;border:0;border-radius:9px;padding:11px 24px;font:bold 16px Arial;background:#67c6ff;color:#092238}
     #radioSettings button:disabled{opacity:.55}
     #radioSettings footer,#lora-test-panel{border-top:1px solid #46515b;margin-top:18px;padding-top:16px}
     #radioSettings footer{text-align:right}
     #radioSettings h2,#radioSettings h3{margin:0 0 16px;color:#90d7ff}
     #radioSettings #lora-test-send{margin:14px 12px 0 0;background:#344957;color:white}
     @media(max-width:650px){#radioSettings .fields{grid-template-columns:minmax(0,1fr)}#radioSettings{padding:14px}}
    </style>
    <h2>Ustawienia LoRa</h2><div class="fields"></div>
    <div id="lora-test-panel"><h3>Test transmisji</h3>
     <div class="fields">
      <label>Nr ident. odbiornika (16 HEX)<input id="lora-test-id" maxlength="16" autocomplete="off" spellcheck="false"></label>
      <label>Port (1-33)<input id="lora-test-port" type="number" min="1" max="33" value="1"></label>
      <label>Typ ramki<select id="lora-test-type"><option value="1">Temperatura (DS18B20)</option><option value="2">Temp. i wilgotno&#347;&#263; (DHT)</option><option value="5">Zwarcie / rozwarcie</option><option value="4">PK ON/OFF</option></select></label>
      <label id="lora-test-temp-row">Temperatura (&#176;C)<input id="lora-test-temp" type="number" min="-55" max="99.9" step="0.1" value="23.5"></label>
      <label id="lora-test-hum-row">Wilgotno&#347;&#263; (%)<input id="lora-test-hum" type="number" min="0" max="100" step="1" value="55"></label>
      <label id="lora-test-state-row">Stan<select id="lora-test-state"><option value="0">OFF / rozwarcie</option><option value="1">ON / zwarcie</option></select></label>
     </div>
     <button type="button" id="lora-test-send">Wy&#347;lij</button><span role="status" id="lora-test-result"></span>
    </div><footer></footer>`;
   const names=['Odbi&#243;r pakiet&#243;w','Wysy&#322;anie Synchro','Cz&#281;stotliwo&#347;&#263;','Moc nadajnika','Wsp&#243;&#322;czynnik rozpraszania (SF)','Szeroko&#347;&#263; pasma','D&#322;ugo&#347;&#263; pakietu'];
   fields.forEach((field,i)=>{
    const label=document.createElement('label');
    label.innerHTML=names[i];
    label.append(field);
    tile.querySelector('.fields').append(label);
   });
   save.className='';
   tile.querySelector('footer').append(save);
   form.replaceChildren(tile);
   const get=id=>document.getElementById('lora-test-'+id);
   get('id').value=deviceId.textContent.trim();
   const type=get('type'),button=get('send'),result=get('result');
   const enabled=rx.value==='1';
   function update(){
    const sync=fields[1];
    sync.parentElement.style.display=rx.value==='1'?'grid':'none';
    if(rx.value!=='1')sync.value='0';
    get('panel').style.display=rx.value==='1'?'block':'none';
    get('temp-row').style.display=['1','2'].includes(type.value)?'grid':'none';
    get('hum-row').style.display=type.value==='2'?'grid':'none';
    get('state').options[0].text=type.value==='5'?'Rozwarcie':'OFF';
    get('state').options[1].text=type.value==='5'?'Zwarcie':'ON';
    get('state-row').style.display=['4','5'].includes(type.value)?'grid':'none';
    button.disabled=!enabled;
    result.textContent=enabled?'':'Najpierw zapisz ustawienia';
   }
   rx.onchange=type.onchange=update;
   update();
   button.onclick=async ()=>{
    const id=get('id').value.trim();
    if(!/^[a-f0-9]{16}$/i.test(id)){result.textContent='Nr ident. wymaga 16 znakow 0-9, A-F';return}
    const port=Number(get('port').value);
    if(!Number.isInteger(port)||port<1||port>33){result.textContent='Port musi byc 1-33';return}
    let measurements='';
    if(type.value==='1'||type.value==='2'){
     const temp=get('temp'),hum=get('hum');
     if(!temp.value||!temp.validity.valid){result.textContent='Temperatura od -55 do 99,9 co 0,1';return}
     if(type.value==='2'&&(!hum.value||!hum.validity.valid)){result.textContent='Wilgotnosc 0-100%, liczba calkowita';return}
     measurements='&v='+Math.round(temp.valueAsNumber*10)+'&h='+(type.value==='2'?hum.valueAsNumber:0);
    }
    button.disabled=true;
    result.textContent='Wysylanie...';
    try{
     const response=await fetch('/loratest?p='+port+'&t='+type.value+'&s='+get('state').value+'&id='+id+measurements,{cache:'no-store'});
     if(!response.ok || await response.text()!=='TX_DONE')throw Error();
     result.textContent='Wyslano ramke testowa';
    }catch{result.textContent='Blad wysylania'}
    finally{button.disabled=false}
   };
  }
  if(matrix)rotationLayout(matrix);
  if(draw){
   const board=document.getElementById('logicBoard');
   const viewport=board.parentElement;
   // Keep the canvas and native controls in one coordinate system.
   const fit=()=>board.style.zoom=Math.min(1,Math.max(.8,(viewport.clientWidth-2)/1890));
   fit();
   window.addEventListener('resize',fit);
   const script=document.createElement('script');
   script.textContent=(templates.HttpScriptLogic_2+templates.HttpScriptLogic_3+templates.HttpScriptLogic_4).split('</script>')[0].replace('setInterval(loadXMLDoc, 10)','setTimeout(loadXMLDoc, 0)');
   document.body.append(script);
  }
 } catch(error){
  if(form) form.remove();
  document.body.insertAdjacentHTML('beforeend','<button onclick="location.reload()">Blad formularza. Ponow w aktualnej przegladarce</button>');
  console.error(error);
 }
})();
