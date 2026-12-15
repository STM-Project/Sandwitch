const assert=require('node:assert/strict');
const {decode,alternating}=require('./ir_ui');
function check(d,name,bits) {
  for(const sample of [d,d.map((n,i)=>n+(i%2?-50:50))]){
    const f=decode(sample);
    assert.equal(f.name,name);
    assert.equal(f.bits,bits);
  }
}
for(const [name,n,h,g,u] of [
  ['NEC',32,9000,4500,560],['Samsung',32,4500,4500,560],
  ['Panasonic',48,3456,1728,432],['JVC',16,8400,4200,525]
]){
  const bits='10110001'.repeat(n/8);
  const d=[h,g,...[...bits].flatMap(b=>[u,b==='1'?3*u:u]),u];
  check(d,name,bits);
  if(name==='JVC')check(d.slice(2),name,bits);
  assert.equal(decode(d.slice(0,-1)).name,'RAW');
}
for(const n of [12,15,20]){
  const bits='10111001000111001101'.slice(0,n);
  check([2400,...[...bits].flatMap(b=>[600,b==='1'?1200:600])],'Sony SIRC',bits);
}
for(const rc6 of [false,true]){
  const frames=[];
  for(const toggle of [0,1,0,1,0]){
    const bits=rc6?'1000'+toggle+'0010001111010001':'11'+toggle+'00001110001';
    let line=rc6?'00000011':'';
    [...bits].forEach((b,i)=>{
      const w=rc6&&i===4?2:1;
      line+=(+b^Number(rc6)?'10':'01').split('').map(v=>v.repeat(w)).join('');
    });
    const d=line.replace(/^1|1$/g,'').match(/0+|1+/g).map(s=>s.length*(rc6?444:889));
    check(d,rc6?'RC6':'RC5',bits);
    frames.push(decode(d));
  }
  assert.deepEqual(alternating(frames),[rc6?5:3]);
}
check([320,600,300],'RAW','');
console.log('IR decoder and Toggle vectors passed');
