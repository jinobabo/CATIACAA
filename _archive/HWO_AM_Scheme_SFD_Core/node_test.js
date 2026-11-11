const fs=require('fs'), C=require('./scheme_core.js');
const T0=JSON.parse(fs.readFileSync('tables.json')); const num=o=>Object.fromEntries(Object.entries(o).map(([k,v])=>[+k,v]));
const T=new C.Tables(num(T0.FR),num(T0.LPY),num(T0.LPZ),{proj:'5485'});
const files=fs.readdirSync('sch').map(f=>({name:f,text:fs.readFileSync('sch/'+f,'utf8')}));
const F=C.readFolder(files);
let hull=null; if(process.argv[2]){ hull=C.loadHull(fs.readFileSync(process.argv[2],'latin1'),'hull'); console.log('hull',hull.surfaces,hull.scale,hull.lo.map(Math.round),hull.hi.map(Math.round)); }
const R=C.resolveAll(F,T,hull);
for(const p of R.panels){ console.log(p.name, p.status, 'pla',p.plates.length,'sea',p.seams.length,'sti',p.stiffs.length,'fla',p.flanges.length,'hol',p.holes.length, p.status!=='ok'?'WHY '+p.why.join(' | '):'', p.assume.length?'ASSUME '+p.assume.join(' | '):''); if(p.notes.length) console.log('   notes:',p.notes.slice(0,6).join(' || ')); }
for(const g of R.ghosts) console.log('ghost',g.name,g.plates.length,g.stiffs.length);
const v1=JSON.parse(fs.readFileSync('v01_geo.json'));
for(const p of R.panels.filter(p=>p.status==='ok')){ const q=v1.panels.find(x=>x.name===p.name); if(!q) continue;
  const key=s=>s.a.map(Math.round).join()+'>'+s.b.map(Math.round).join();
  const A=new Set(p.stiffs.map(key)), B=new Set(q.stiffs.map(key)); const miss=[...B].filter(x=>!A.has(x)), extra=[...A].filter(x=>!B.has(x));
  console.log('vs v01',p.name,'stiff same',[...A].filter(x=>B.has(x)).length,'/',B.size,'missing',miss.slice(0,4),'extra',extra.slice(0,4));
  const pa=p.plates.map(x=>x.poly3.map(v=>v.map(Math.round).join()).sort().join('|')).sort(), pb=q.plates.map(x=>x.poly3.map(v=>v.map(Math.round).join()).sort().join('|')).sort();
  console.log('   plates same', JSON.stringify(pa)===JSON.stringify(pb), p.plates.length, q.plates.length, 'holes',p.holes.length,q.holes.length,'fla',p.flanges.length,q.flanges.length);
}
fs.writeFileSync('r.json',JSON.stringify(R));
