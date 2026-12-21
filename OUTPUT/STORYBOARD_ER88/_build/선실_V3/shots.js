const {open}=require('./base'); const fs=require('fs');
const SPEC=JSON.parse(fs.readFileSync('specs.json','utf8'));
const only=process.argv.slice(2);
const DEP={'OUT-126':['OUT-110'],'OUT-111':['OUT-126'],'OUT-121':['OUT-126'],'OUT-109':['OUT-126'],'OUT-119':['OUT-111'],'OUT-123':['OUT-119'],'OUT-122':['OUT-111'],'OUT-124':['OUT-126'],'OUT-125':['OUT-124'],'OUT-120':['OUT-123'],'OUT-116':['OUT-126'],'OUT-112':['OUT-109','OUT-119','OUT-124'],'OUT-113':['OUT-109'],'OUT-114':['OUT-122','OUT-124','OUT-125','OUT-119'],'OUT-127':['OUT-118'],'OUT-115':['OUT-118']};
(async()=>{
  const {b,p,errs}=await open(1440,810);
  fs.mkdirSync('img',{recursive:true});
  for(const [pp,steps] of Object.entries(SPEC)){ if(only.length && !only.includes(pp)) continue;
    for(let i=0;i<steps.length;i++){ const s=steps[i];
      await p.reload(); await p.waitForTimeout(500);
      await p.evaluate(async ({s,DEP})=>{
        const W=ms=>new Promise(r=>setTimeout(r,ms));
        const ucEl=id=>[...document.querySelectorAll('#nav .uc')].find(e=>e.querySelector('.id').textContent.trim()===id);
        const sel=id=>ucEl(id).click();
        const run=()=>document.getElementById('ucRun').click();
        document.getElementById('resetAll').click(); await W(50);
        const order=[]; const walk=id=>{(DEP[id]||[]).forEach(d=>{walk(d); if(!order.includes(d)) order.push(d);});}; walk(s.uc);
        for(const d of order){ sel(d); run(); await W(30); }
        sel(s.uc); await W(30);
        if(s.run){ run(); await W(60); }
        if(s.extra==='spOn'){ const c=document.getElementById('g_spOn'); if(c&&!c.checked){ c.checked=true; c.dispatchEvent(new Event('change',{bubbles:true})); c.dispatchEvent(new Event('input',{bubbles:true})); } run(); await W(50); }
        if(s.extra==='y_back'){ const e=document.getElementById('y_back'); if(e) e.click(); await W(50); }
        const seg=(id,k,v)=>{const e=document.querySelector(`#${id} button[data-${k}="${v}"]`); if(e) e.click();};
        seg('viewSeg','v',s.view); await W(30);
        if(s.dw){ seg('dwSeg','m',s.dw); }
        if(s.opt){ seg('optSeg','o',s.opt); }
        const tb=document.querySelector(`.cs-tabs button[data-t="${s.side}"]`); if(tb) tb.click();
        if(s.cam){ const ib=[...document.querySelectorAll('.cs-ab .ib')].find(x=>x.querySelector('span').textContent.trim()===(s.cam==='top'?'Top':'Iso')); if(ib) ib.click(); }
        const dlg=document.querySelector('.cs-dlg');
        if(s.view==='2d') s.dlg=0;
        if(s.dlg && dlg.hidden){ const ib=[...document.querySelectorAll('.cs-ab .ib')].find(x=>x.querySelector('span').textContent.trim()==='Use Case'); ib.click(); }
        if(!s.dlg && !dlg.hidden) dlg.querySelector('.cs-x').click();
        const t=document.getElementById('toast'); if(t) t.style.display='none';
        document.querySelectorAll('.toast,[class*="toast"]').forEach(e=>e.style.display='none');
      },{s,DEP});
      await p.waitForTimeout(400);
      const f=`img/${pp}_${i+1}.png`; await p.screenshot({path:f});
      console.log(f, errs.length?errs.splice(0).join('|'):'');
    } }
  await b.close();
})();
