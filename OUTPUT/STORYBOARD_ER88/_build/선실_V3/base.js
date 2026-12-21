const { chromium } = require('playwright');
const fs=require('fs');
const LITE=fs.readFileSync('/home/claude/acc/lib/three-lite.js','utf8');
exports.open = async (W=1600,H=900)=>{
  const b=await chromium.launch(); const ctx=await b.newContext({viewport:{width:W,height:H},deviceScaleFactor:1.5,colorScheme:'light'});
  const p=await ctx.newPage();
  await p.route('**/*', r=>{ const u=r.request().url();
    if(u.includes('three.min.js')) return r.fulfill({body:LITE,contentType:'application/javascript'});
    if(u.includes('OrbitControls')) return r.fulfill({body:'',contentType:'application/javascript'});
    if(u.startsWith('file:')) return r.continue(); return r.abort(); });
  const errs=[]; p.on('pageerror',e=>errs.push(String(e)));
  await p.goto('file:///mnt/user-data/uploads/Claude/OUTPUT/DEMO/HWO_Accommodation_Integrated_Demo_v02_CATIA-UI.html');
  await p.waitForTimeout(800);
  return {b,p,errs};
};
