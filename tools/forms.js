(async function(){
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
  function rotation(rows){
   let html='<input type=checkbox name=n_s_xxROTxx class="regular-checkbox checkbox" checked><table style="color:#ccc"><tr><th>Port</th><th>Typ</th>';
   for(let j=1;j<=8;j++) html+='<th width=30>'+j+'</th>';
   html+='<th>Nazwa portu</th></tr>';
   for(const [port,index,mode,mask,name] of rows){
    html+=`<tr><td>${port}</td><td>${+mode?'IR':'PK'}</td>`;
    for(let j=0;j<8;j++){
     const id=pad(j+1)+'_'+pad(index);
     html+=`<td><input type=checkbox id="wr_checkboxS${id}" name="n_s_Rot_akt${id}" class="regular-checkbox checkbox" ${mask>>j&1?'checked':''}><label for="wr_checkboxS${id}"></label></td>`;
    }
    html+='<td>'+text(name)+'</td></tr>';
   }
   return html+'</table><p style="color:#eee">Wybrane porty ustawic jako Przekaznik lub Sterowanie IR</p>';
  }
  function logic(selected,rows){
   let txtA=`<select name="n_s_SWX " ><option value='0'          >--- --- --- </option>`;
   let txtWy=`<select name="n_s_SigWy" onchange='this.form.submit()'>`;
   const ops=[];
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
    if([2,9,3,4,13,7,10].includes(mode)){
     txtA+=`<option value='${i+1}'          >${mode===9?'T: ':''}${name}</option>`;
     if(mode===9) txtA+=`<option value='${i+61}'          >W: ${name}</option>`;
    }
    if(i>=20 && [0,1,8].includes(mode)) txtWy+=`<option value='${i-20}' ${i-20===+selected?'selected':''}>${name}</option>`;
   }
   Object.assign(window,{txtA:txtA+'</select>',txtWy:txtWy+'</select>',txtB:[],txtC:[],txtD:[],txtE:[],txt:[],ZdAkt:'Zdarzenie zaistniale SMS',tabSelLog1:ops.slice(0,4),tabSelLog2:ops.slice(4,6),tabSelLog3:ops.slice(6)});
   return decoder.decode(bytes(templates.HttpScriptLogic_1));
  }
  let draw=false;
  for(const node of nodes){
   const [header,...rows]=node.textContent.split('\n').map(line=>line.split(','));
   const [key,...changes]=header;
   let html;
   if(key==='limits') html=limits(header,rows);
   else if(key==='rotation') html=rotation(rows);
   else if(key==='logic'){html=logic(header[1],rows);draw=true}
   else {
    const data=bytes(templates[key]);
    for(const change of changes){
     const [offset,value]=change.split(':');
     data.set(hex(value),+offset);
    }
    html=decoder.decode(data);
    if(key==='HttpWeCyfr'||key==='HttpTermost'){
     const relay=key==='HttpWeCyfr';
     const [selected,...ports]=rows[0].map(Number);
     const options=[0,...ports].map(code=>{
      const port=code&127;
      const prefix=relay?'P':code&128?'W':'T';
      const label=relay?'port ':code&128?'Wilgot. port ':'Temp. port ';
      return `<option value="${prefix}${pad(port).slice(-2)}" ${selected===code?'selected':''}>${port?label+port:' ---- '}</option>`;
     });
     html=html.replace(relay?'v_selautowe':'v_seltempwilg',options.join(''));
    }
   }
   node.insertAdjacentHTML('beforebegin',html);
   node.remove();
  }
  if(draw){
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
