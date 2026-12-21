/* three-lite: minimal Canvas2D stand-in for the THREE r128 subset used by the HWO demos (screenshot rendering only) */
(function(){
'use strict';
class Vector2{ constructor(x=0,y=0){this.x=x;this.y=y;} set(x,y){this.x=x;this.y=y;return this;} }
class Vector3{
  constructor(x=0,y=0,z=0){this.x=x;this.y=y;this.z=z;}
  set(x,y,z){this.x=x;this.y=y;this.z=z;return this;}
  copy(v){this.x=v.x;this.y=v.y;this.z=v.z;return this;}
  clone(){return new Vector3(this.x,this.y,this.z);}
  add(v){this.x+=v.x;this.y+=v.y;this.z+=v.z;return this;}
  sub(v){this.x-=v.x;this.y-=v.y;this.z-=v.z;return this;}
  subVectors(a,b){return this.set(a.x-b.x,a.y-b.y,a.z-b.z);}
  addVectors(a,b){return this.set(a.x+b.x,a.y+b.y,a.z+b.z);}
  multiplyScalar(s){this.x*=s;this.y*=s;this.z*=s;return this;}
  dot(v){return this.x*v.x+this.y*v.y+this.z*v.z;}
  cross(v){return this.crossVectors(this,v);}
  crossVectors(a,b){const x=a.y*b.z-a.z*b.y,y=a.z*b.x-a.x*b.z,z=a.x*b.y-a.y*b.x;return this.set(x,y,z);}
  lengthSq(){return this.dot(this);} length(){return Math.sqrt(this.dot(this));}
  normalize(){const l=this.length()||1;return this.multiplyScalar(1/l);}
  setLength(l){return this.normalize().multiplyScalar(l);}
  distanceTo(v){return Math.hypot(this.x-v.x,this.y-v.y,this.z-v.z);}
  applyMatrix4(m){const e=m.e,x=this.x,y=this.y,z=this.z;const w=e[3]*x+e[7]*y+e[11]*z+e[15]||1;
    return this.set((e[0]*x+e[4]*y+e[8]*z+e[12])/w,(e[1]*x+e[5]*y+e[9]*z+e[13])/w,(e[2]*x+e[6]*y+e[10]*z+e[14])/w);}
  project(cam){cam.updateMatrices();return this.applyMatrix4(cam._vp);}
}
// column-major 4x4
class Matrix4{
  constructor(){this.e=[1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1];}
  mul(a,b){const r=new Array(16),A=a.e,B=b.e;for(let c=0;c<4;c++)for(let rr=0;rr<4;rr++){let s=0;for(let k=0;k<4;k++)s+=A[k*4+rr]*B[c*4+k];r[c*4+rr]=s;}this.e=r;return this;}
  compose(p,rot,s){const cx=Math.cos(rot.x),sx=Math.sin(rot.x),cy=Math.cos(rot.y),sy=Math.sin(rot.y),cz=Math.cos(rot.z),sz=Math.sin(rot.z);
    // Euler XYZ: R = Rx*Ry*Rz
    const m11=cy*cz,m12=-cy*sz,m13=sy,
          m21=cx*sz+sx*sy*cz,m22=cx*cz-sx*sy*sz,m23=-sx*cy,
          m31=sx*sz-cx*sy*cz,m32=sx*cz+cx*sy*sz,m33=cx*cy;
    this.e=[m11*s.x,m21*s.x,m31*s.x,0, m12*s.y,m22*s.y,m32*s.y,0, m13*s.z,m23*s.z,m33*s.z,0, p.x,p.y,p.z,1];return this;}
}
class Color{constructor(c){this.set(c==null?0xffffff:c);} set(c){if(c instanceof Color){this.r=c.r;this.g=c.g;this.b=c.b;}else if(typeof c==='string'){const n=parseInt(c.replace('#',''),16);this.setHex(n);}else this.setHex(c);return this;}
  setHex(n){this.r=((n>>16)&255)/255;this.g=((n>>8)&255)/255;this.b=(n&255)/255;return this;} getHex(){return (Math.round(this.r*255)<<16)|(Math.round(this.g*255)<<8)|Math.round(this.b*255);} }
let _id=0;
class Object3D{
  constructor(){this.id=++_id;this.position=new Vector3();this.rotation={x:0,y:0,z:0,set(x,y,z){this.x=x;this.y=y;this.z=z;}};this.scale=new Vector3(1,1,1);this.children=[];this.parent=null;this.userData={};this.visible=true;this.up=new Vector3(0,1,0);this.matrixWorld=new Matrix4();this.renderOrder=0;}
  add(...o){o.forEach(c=>{if(c.parent)c.parent.remove(c);c.parent=this;this.children.push(c);});return this;}
  remove(...o){o.forEach(c=>{const i=this.children.indexOf(c);if(i>=0){this.children.splice(i,1);c.parent=null;}});return this;}
  traverse(f){f(this);this.children.forEach(c=>c.traverse(f));}
  updateWorld(pm){const l=new Matrix4().compose(this.position,this.rotation,this.scale);this.matrixWorld=pm?new Matrix4().mul(pm,l):l;this.children.forEach(c=>c.updateWorld(this.matrixWorld));}
  lookAt(x,y,z){const t=x instanceof Vector3?x:new Vector3(x,y,z);this._target=t.clone();}
}
class Group extends Object3D{} class Scene extends Object3D{constructor(){super();this.background=null;}}
class PerspectiveCamera extends Object3D{
  constructor(fov=50,aspect=1,near=.1,far=2000){super();this.fov=fov;this.aspect=aspect;this.near=near;this.far=far;this._target=new Vector3();}
  updateProjectionMatrix(){}
  updateMatrices(){const eye=this.position,t=this._target;const zA=new Vector3().subVectors(eye,t).normalize();if(zA.lengthSq()===0)zA.z=1;
    let xA=new Vector3().crossVectors(this.up,zA);if(xA.lengthSq()<1e-12){xA=new Vector3(1,0,0);}xA.normalize();const yA=new Vector3().crossVectors(zA,xA);
    const v=new Matrix4();v.e=[xA.x,yA.x,zA.x,0, xA.y,yA.y,zA.y,0, xA.z,yA.z,zA.z,0, -xA.dot(eye),-yA.dot(eye),-zA.dot(eye),1];
    const f=1/Math.tan(this.fov*Math.PI/360),n=this.near,fa=this.far,p=new Matrix4();
    p.e=[f/this.aspect,0,0,0, 0,f,0,0, 0,0,(fa+n)/(n-fa),-1, 0,0,2*fa*n/(n-fa),0];
    this._view=v;this._proj=p;this._vp=new Matrix4().mul(p,v);}
}
class Light extends Object3D{constructor(c,i){super();this.color=new Color(c);this.intensity=i==null?1:i;}}
class HemisphereLight extends Light{constructor(s,g,i){super(s,i);this.groundColor=new Color(g);this.isHemi=true;}}
class DirectionalLight extends Light{constructor(c,i){super(c,i);this.isDir=true;this.position.set(0,1,0);}}
class AmbientLight extends Light{constructor(c,i){super(c,i);this.isAmb=true;}}
class Material{constructor(o={}){this.color=new Color(o.color==null?0xffffff:o.color);this.opacity=o.opacity==null?1:o.opacity;this.transparent=!!o.transparent;this.side=o.side||0;this.vertexColors=!!o.vertexColors;this.depthWrite=o.depthWrite!==false;}dispose(){}}
class MeshStandardMaterial extends Material{constructor(o){super(o);this.isMeshStandardMaterial=true;}}
class MeshBasicMaterial extends Material{constructor(o){super(o);this.basic=true;}}
class MeshLambertMaterial extends Material{}
class LineBasicMaterial extends Material{constructor(o){super(o);this.isLineBasicMaterial=true;}}
class BufferAttribute{constructor(a,n){this.array=a;this.itemSize=n;this.count=a.length/n;}}
class Float32BufferAttribute extends BufferAttribute{constructor(a,n){super(Float32Array.from(a),n);}}
class BufferGeometry{constructor(){this.attributes={};this.faces=null;}
  setAttribute(n,a){this.attributes[n]=a;return this;} getAttribute(n){return this.attributes[n];}
  setFromPoints(pts){const a=[];pts.forEach(p=>a.push(p.x,p.y,p.z));return this.setAttribute('position',new Float32BufferAttribute(a,3));}
  computeVertexNormals(){} dispose(){} setIndex(i){this.index=i;}
  polys(){ if(this.faces) return this.faces; const p=this.attributes.position.array,out=[];
    const idx=this.index?(this.index.array||this.index):null; const V=i=>[p[i*3],p[i*3+1],p[i*3+2]];
    const n=idx?idx.length:p.length/3; for(let i=0;i+2<n;i+=3){const a=idx?idx[i]:i,b=idx?idx[i+1]:i+1,c=idx?idx[i+2]:i+2;out.push([V(a),V(b),V(c)]);} return out; }
}
class BoxGeometry extends BufferGeometry{constructor(w=1,h=1,d=1){super();const x=w/2,y=h/2,z=d/2;
  const v=(a,b,c)=>[a*x,b*y,c*z];
  this.faces=[[v(1,-1,-1),v(1,1,-1),v(1,1,1),v(1,-1,1)],[v(-1,-1,1),v(-1,1,1),v(-1,1,-1),v(-1,-1,-1)],
    [v(-1,1,1),v(1,1,1),v(1,1,-1),v(-1,1,-1)],[v(-1,-1,-1),v(1,-1,-1),v(1,-1,1),v(-1,-1,1)],
    [v(-1,-1,1),v(1,-1,1),v(1,1,1),v(-1,1,1)],[v(1,-1,-1),v(-1,-1,-1),v(-1,1,-1),v(1,1,-1)]];}}
class CylinderGeometry extends BufferGeometry{constructor(rt=1,rb=1,h=1,seg=8){super();const f=[],hy=h/2,P=(r,a,y)=>[r*Math.sin(a),y,r*Math.cos(a)];
  for(let i=0;i<seg;i++){const a0=i/seg*2*Math.PI,a1=(i+1)/seg*2*Math.PI;f.push([P(rb,a0,-hy),P(rb,a1,-hy),P(rt,a1,hy),P(rt,a0,hy)]);}
  const top=[],bot=[];for(let i=0;i<seg;i++){top.push(P(rt,i/seg*2*Math.PI,hy));bot.unshift(P(rb,i/seg*2*Math.PI,-hy));}
  if(rt>0)f.push(top); if(rb>0)f.push(bot); this.faces=f;}}
class ConeGeometry extends CylinderGeometry{constructor(r=1,h=1,s=8){super(0,r,h,s);}}
class SphereGeometry extends BufferGeometry{constructor(r=1,ws=8,hs=6){super();const f=[],P=(t,p)=>[-r*Math.cos(p)*Math.sin(t),r*Math.cos(t),r*Math.sin(p)*Math.sin(t)];
  for(let j=0;j<hs;j++)for(let i=0;i<ws;i++){const t0=j/hs*Math.PI,t1=(j+1)/hs*Math.PI,p0=i/ws*2*Math.PI,p1=(i+1)/ws*2*Math.PI;f.push([P(t0,p0),P(t1,p0),P(t1,p1),P(t0,p1)]);}this.faces=f;}}
class PlaneGeometry extends BufferGeometry{constructor(w=1,h=1){super();this.faces=[[[-w/2,-h/2,0],[w/2,-h/2,0],[w/2,h/2,0],[-w/2,h/2,0]]];}}
class Mesh extends Object3D{constructor(g,m){super();this.geometry=g||new BufferGeometry();this.material=m||new MeshBasicMaterial();this.isMesh=true;}}
class LineSegments extends Object3D{constructor(g,m){super();this.geometry=g;this.material=m||new LineBasicMaterial();this.isLine=true;this.segs=true;}}
class Line extends LineSegments{constructor(g,m){super(g,m);this.segs=false;}}
class ArrowHelper extends Object3D{constructor(dir,origin,len=1,color=0xffff00,hl,hw){super();hl=hl||.2*len;hw=hw||.2*hl;
  this.position.copy(origin||new Vector3());const d=dir.clone().normalize();const m=new LineBasicMaterial({color});
  const g=new BufferGeometry().setFromPoints([new Vector3(),d.clone().multiplyScalar(len-hl)]);this.add(new LineSegments(g,m));
  // cone oriented along d
  const cone=new Mesh(new ConeGeometry(hw/2*1.6,hl,10),new MeshBasicMaterial({color}));cone.position.copy(d.clone().multiplyScalar(len-hl/2));
  if(Math.abs(d.x)>.9)cone.rotation.z=-Math.sign(d.x)*Math.PI/2;else if(Math.abs(d.z)>.9)cone.rotation.x=Math.sign(d.z)*Math.PI/2;else if(d.y<0)cone.rotation.x=Math.PI;
  this.add(cone);}}
class Raycaster{setFromCamera(){} intersectObjects(){return [];} intersectObject(){return [];}}
class OrbitControls{constructor(cam,el){this.object=cam;this.domElement=el;this.target=new Vector3();this.enableDamping=false;this.dampingFactor=.05;this.enabled=true;}
  update(){this.object.lookAt(this.target);return false;} dispose(){} addEventListener(){} }

class WebGLRenderer{
  constructor(o={}){this.domElement=document.createElement('canvas');this.ctx=this.domElement.getContext('2d');this.pr=1;this.alpha=!!o.alpha;this.clear=null;this.domElement.style.display='block';}
  setPixelRatio(p){this.pr=p;} getPixelRatio(){return this.pr;}
  setClearColor(c,a){this.clear=new Color(c);this.clearA=a==null?1:a;}
  setSize(w,h,us){this.w=w;this.h=h;this.domElement.width=Math.max(1,Math.round(w*this.pr));this.domElement.height=Math.max(1,Math.round(h*this.pr));if(us!==false){this.domElement.style.width=w+'px';this.domElement.style.height=h+'px';}}
  getSize(v){return v?v.set(this.w,this.h):{x:this.w,y:this.h};}
  dispose(){}
  render(scene,cam){
    const cv=this.domElement,ctx=this.ctx,W=cv.width,H=cv.height; if(!W||!H) return;
    ctx.setTransform(1,0,0,1,0,0); ctx.clearRect(0,0,W,H);
    if(scene.background){ctx.fillStyle='#'+scene.background.getHex().toString(16).padStart(6,'0');ctx.fillRect(0,0,W,H);} else if(this.clear&&this.clearA>0){ctx.globalAlpha=this.clearA;ctx.fillStyle='#'+this.clear.getHex().toString(16).padStart(6,'0');ctx.fillRect(0,0,W,H);ctx.globalAlpha=1;}
    scene.updateWorld(null); cam.updateMatrices();
    const V=cam._view.e,P=cam._proj.e;
    const lights=[];scene.traverse(o=>{if(o instanceof Light&&o.visible)lights.push(o);});
    const camPos=cam.position;
    const prims=[];
    const tw=(m,p)=>{const e=m.e;return [e[0]*p[0]+e[4]*p[1]+e[8]*p[2]+e[12],e[1]*p[0]+e[5]*p[1]+e[9]*p[2]+e[13],e[2]*p[0]+e[6]*p[1]+e[10]*p[2]+e[14]];};
    const toView=p=>[V[0]*p[0]+V[4]*p[1]+V[8]*p[2]+V[12],V[1]*p[0]+V[5]*p[1]+V[9]*p[2]+V[13],V[2]*p[0]+V[6]*p[1]+V[10]*p[2]+V[14]];
    const near=cam.near;
    const scr=v=>{const x=P[0]*v[0],y=P[5]*v[1],w=-v[2];return [(x/w+1)/2*W,(1-y/w)/2*H];};
    const shade=(c,n,basic)=>{ if(basic) return [c.r,c.g,c.b]; let r=0,g=0,b=0;
      lights.forEach(L=>{ if(L.isHemi){const k=.5+.5*n[1];r+=L.intensity*(L.color.r*k+L.groundColor.r*(1-k));g+=L.intensity*(L.color.g*k+L.groundColor.g*(1-k));b+=L.intensity*(L.color.b*k+L.groundColor.b*(1-k));}
        else if(L.isDir){const d=L.position.clone().normalize();const k=Math.max(0,n[0]*d.x+n[1]*d.y+n[2]*d.z)*L.intensity;r+=L.color.r*k;g+=L.color.g*k;b+=L.color.b*k;}
        else if(L.isAmb){r+=L.color.r*L.intensity;g+=L.color.g*L.intensity;b+=L.color.b*L.intensity;} });
      return [Math.min(1,c.r*r),Math.min(1,c.g*g),Math.min(1,c.b*b)]; };
    const vis=o=>{for(let p=o;p;p=p.parent) if(!p.visible) return false; return true;};
    scene.traverse(o=>{ if(!vis(o)) return;
      if(o.isMesh){ const m=o.material, polys=o.geometry.polys(); const op=m.transparent?m.opacity:1; if(op<=0.001) return;
        polys.forEach(poly=>{ const wp=poly.map(p=>tw(o.matrixWorld,p)); const vp=wp.map(toView); if(vp.some(v=>-v[2]<near)) return;
          const a=wp[0],b=wp[1],c=wp[2]; let n=[(b[1]-a[1])*(c[2]-a[2])-(b[2]-a[2])*(c[1]-a[1]),(b[2]-a[2])*(c[0]-a[0])-(b[0]-a[0])*(c[2]-a[2]),(b[0]-a[0])*(c[1]-a[1])-(b[1]-a[1])*(c[0]-a[0])];
          const nl=Math.hypot(...n); if(nl<1e-12){ if(wp.length>3){} return; } n=n.map(x=>x/nl);
          const toCam=[camPos.x-a[0],camPos.y-a[1],camPos.z-a[2]]; const facing=n[0]*toCam[0]+n[1]*toCam[1]+n[2]*toCam[2];
          if(facing<0){ if(m.side===0 && op>=1) return; n=n.map(x=>-x); }
          let z=0; vp.forEach(v=>z+=v[2]); z/=vp.length; let zmin=Math.min(...vp.map(v=>v[2]));
          prims.push({t:0,z:z+(zmin-z)*0.15,o:o.renderOrder,pts:vp.map(scr),col:shade(m.color,n,!!m.basic),a:op});
        }); }
      else if(o.isLine){ const m=o.material,pa=o.geometry.attributes.position; if(!pa) return; const ca=o.geometry.attributes.color; const arr=pa.array; const op=m.transparent?m.opacity:1;
        const cnt=arr.length/3, step=o.segs?2:1;
        for(let i=0;i+1<cnt;i+=step){ const p0=tw(o.matrixWorld,[arr[i*3],arr[i*3+1],arr[i*3+2]]),p1=tw(o.matrixWorld,[arr[i*3+3],arr[i*3+4],arr[i*3+5]]);
          let v0=toView(p0),v1=toView(p1); if(-v0[2]<near&&-v1[2]<near) continue;
          if(-v0[2]<near||-v1[2]<near){ const [A,B]=-v0[2]<near?[v0,v1]:[v1,v0]; const t=(-near-B[2])/(A[2]-B[2]); const C=[B[0]+(A[0]-B[0])*t,B[1]+(A[1]-B[1])*t,-near]; if(-v0[2]<near) v0=C; else v1=C; }
          const col=(m.vertexColors&&ca)?[ca.array[i*3],ca.array[i*3+1],ca.array[i*3+2]]:[m.color.r,m.color.g,m.color.b];
          prims.push({t:1,z:Math.max(v0[2],v1[2])+0.002,o:o.renderOrder,pts:[scr(v0),scr(v1)],col,a:op}); } } });
    prims.sort((p,q)=>(p.o-q.o)||(p.z-q.z));
    const css=(c)=>`rgb(${Math.round(c[0]*255)},${Math.round(c[1]*255)},${Math.round(c[2]*255)})`;
    ctx.lineJoin='round';
    prims.forEach(p=>{ ctx.globalAlpha=p.a; const c=css(p.col);
      if(p.t===0){ ctx.beginPath(); ctx.moveTo(p.pts[0][0],p.pts[0][1]); for(let i=1;i<p.pts.length;i++) ctx.lineTo(p.pts[i][0],p.pts[i][1]); ctx.closePath(); ctx.fillStyle=c; ctx.fill(); if(p.a>=1){ ctx.strokeStyle=c; ctx.lineWidth=.6; ctx.stroke(); } }
      else { ctx.beginPath(); ctx.moveTo(p.pts[0][0],p.pts[0][1]); ctx.lineTo(p.pts[1][0],p.pts[1][1]); ctx.strokeStyle=c; ctx.lineWidth=Math.max(1,this.pr*0.9); ctx.stroke(); } });
    ctx.globalAlpha=1;
  }
}
window.THREE={REVISION:'128-lite',Vector2,Vector3,Matrix4,Color,Object3D,Group,Scene,PerspectiveCamera,HemisphereLight,DirectionalLight,AmbientLight,
  MeshStandardMaterial,MeshBasicMaterial,MeshLambertMaterial,LineBasicMaterial,BufferAttribute,Float32BufferAttribute,BufferGeometry,BoxGeometry,CylinderGeometry,ConeGeometry,SphereGeometry,PlaneGeometry,
  Mesh,LineSegments,Line,ArrowHelper,Raycaster,OrbitControls,WebGLRenderer,FrontSide:0,BackSide:1,DoubleSide:2};
})();
