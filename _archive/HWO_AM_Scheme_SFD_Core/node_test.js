const fs=require('fs'), C=require('./scheme_core.js');
const T0=JSON.parse(fs.readFileSync('tables.json')); const num=o=>Object.fromEntries(Object.entries(o).map(([k,v])=>[+k,v]));
const T=new C.Tables(num(T0.FR),num(T0.LPY),num(T0.LPZ),{proj:'5485'});
const files=fs.readdirSync('sch').map(f=>({name:f,text:fs.readFileSync('sch/'+f,'latin1')}));
const F=C.readFolder(files);
const yf=x=>10700+(x-T.fr(67))*(16250-10700)/(T.fr(71)-T.fr(67));
const rows=[66,67,68,69,70,71,72].map(fr=>({fr, yf:Math.round(yf(T.fr(fr))), deg:12}));
const approx={on:process.argv[2]==='on', rows, ttDeg:10, ttY0:11040};
const R=C.resolveAll(F,T,null,{approx});
for(const p of R.panels){ console.log(p.name.padEnd(13), p.status, 'pla',p.plates.length,'sea',p.seams.length,'sti',p.stiffs.length,'fla',p.flanges.length,'hol',p.holes.length, p.status!=='ok'?'WHY '+p.why.join(' | '):'');
  if(p.approx&&p.approx.length) console.log('   APPROX:',p.approx.join(' || ')); if(p.notes.length && p.status==='ok') console.log('   notes:',p.notes.slice(0,8).join(' || ')); }
console.log('ghosts',R.ghosts.map(g=>g.name));
fs.writeFileSync('r_'+(approx.on?'on':'off')+'.json',JSON.stringify(R)); console.log(JSON.stringify(rows));
