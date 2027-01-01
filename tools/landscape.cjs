'use strict';
// Small native pixels keep the mountains and the orbital artwork in the same family.
const {createCanvas}=require('@napi-rs/canvas');
const {sin,cos,hypot,exp,abs,round,pow,floor,min,max}=Math;
let seed=386012;
function rand(){seed=(Math.imul(seed,1664525)+1013904223)>>>0; return seed/4294967296}
const v=Float32Array.from({length:65536},rand);
function n(x,y){
  const k=floor(x),l=floor(y),a=(l&255)*256,b=((l+1)&255)*256,i=k&255,j=(k+1)&255;
  let f=x-k,h=y-l;
  f=f*f*(3-2*f);h=h*h*(3-2*h);
  return ((1-h)*(v[a+i]*(1-f)+v[a+j]*f)+h*(v[b+i]*(1-f)+v[b+j]*f))-.5
}
function glow(g,x,y,r,c){
  const d=g.createRadialGradient(x,y,0,x,y,r); d.addColorStop(0,c);d.addColorStop(1,c.slice(0,7)+'00');
  g.fillStyle=d; g.fillRect(x-r,y-r,2*r,2*r)
}
function sky(){
  const w=1440,h=810,c=createCanvas(w,h),g=c.getContext('2d');
  const p=g.createImageData(w,h);
  for(let y=0,i=0;y<h;y++)for(let x=0;x<w;x++,i+=4){
    const u=x/w,b=y/h,fx=x/183,fy=y/125;
    const l=n(fx,fy),m=n(fx*2.6,fy*2.6),j=n(fx*7,fy*7),k=n(fx*19,fy*19);
    const f=l+.61*m+.35*j+.18*k+.09*n(x*.55,y*.55);
    const dust=abs(b+u*.82-.971+f*.26+.05*sin(fx*1.2));
    const band=(.52*exp(-dust*20)+.69*exp(-dust*6))*(.83+f*.84+m*.72);
    const cloud=exp(-abs(.98-b+f*.075)*9)*(.9+f*.55);
    const sky=1.1*exp(-hypot((u-.7)*1.5,b-.55)*2.9),dim=.32+.68*min(1,max(0,u*3-.66));
    const fade=dim*(.64+.36*b),hue=n(fx+.5,fy+.8),s=rand()*2;
    p.data[i]   =6+s+sky*19+dim*cloud*180+fade*band*(54+40*hue)+b*4;
    p.data[i+1] =10+s+sky*38+dim*cloud*80+fade*band*(44-19*hue)+b*5;
    p.data[i+2] =26+s+sky*70+dim*cloud*71+fade*band*(86-12*hue)+b*9;
    p.data[i+3]=255;
  }
  g.putImageData(p,0,0);
  for(let i=0;i<4900;i++){
    const x=floor(rand()*w),y=floor(rand()*h),p=rand(),a=rand(),sz=p>.973?2:1;
    const ink=rand()<.25?'#ffd7ae':'#ccdeff';
    g.globalAlpha=(.14+.68*a)*min(1,.4+x/w*.8);
    if(sz===2)glow(g,x+1,y+1,6,ink+'6a');
    g.fillStyle=ink;g.fillRect(x,y,sz,sz)
  }
  for(let i=0;i<3900;i++){
    const x=rand()*w,y=(.98-x/w*.82)*h+(rand()+rand()-1)*160;
    g.globalAlpha=rand()*.52;g.fillStyle='#f8ddc5';g.fillRect(round(x),round(y),1,1)
  }
  g.globalAlpha=1;
  return c;
}
function hills(){
  const W=1152,H=300,c=createCanvas(W,H),g=c.getContext('2d');
  function box(x,y,w,h,col){g.fillStyle=col;g.fillRect(round(x),round(y),round(w),round(h))}
  function line(x1,y1,x2,y2,col,w=1){
    const m=max(1,abs(x2-x1),abs(y2-y1));
    for(let i=0;i<=m;i++)box(x1+i*(x2-x1)/m,y1+i*(y2-y1)/m,w,w,col)
  }
  function pine(x,y,h,color){
    const f=rand()*3-1;line(x,y,x+f,y-h,color);
    for(let i=2;i<h;i+=1+round(rand()*2)){
      const w=(.8+i*.24)*(.55+rand()*.55);
      line(x+f*(1-i/h)-w,y-h+i+1,x+f*(1-i/h),y-h+i-1,color,2);
      line(x+f*(1-i/h)+w,y-h+i+1,x+f*(1-i/h),y-h+i-1,color,2)
    }
  }
  // A few thin gold cloud banks, then receding ranges, each with its own treeline.
  for(let i=0;i<72;i++){
    let x=rand()*W,y=158+rand()*65;
    if(x<350)y+=20;
    for(let j=0;j<9;j++)box(x+rand()*38,y+rand()*5,rand()*64,rand()*1.4,'#eca5a318')
  }
  for(let a=0;a<5;a++){
    const ink=['#524269','#353459','#26294c','#161d39','#0a1127'][a];
    const top=['#9e6b83','#635477','#464167','#273259','#192442'][a];
    let heights=[];
    for(let x=0;x<W;x++){
      const base=205+a*19+sin(x*.013+a)*12-21*abs(x-500)/500;
      const d=116*n(x/104,3*a+18)+53*n(x/33,4*a+3)+24*n(x/13,a*2)+9*n(x*.24,29+a)+rand()*2;
      let y=base+d*(.51+a*.04);
      if(a===4)y+=37-96*exp(-((x-980)**2)/11200)-78*exp(-((x-110)**2)/9000);
      if(a===3)y+=18-42*exp(-((x-980)**2)/4300);
      heights.push(y)
    }
    for(let x=0;x<W;x++){
      const y=heights[x], slope=heights[max(0,x-3)]-y;
      box(x,y,1,H-y,ink);
      if(slope>.1)box(x,y,1,1+rand()*slope*1.52,top);
      if(rand()<.23&&a>1)pine(x,y+2,rand()*(a-1)*3+3,ink);
      if(rand()<.068&&a>=1&&a<4){
        for(let j=0;j<7;j++)box(x+rand()*19,y+3+rand()*5,1+rand(),1,rand()<.5?'#ffa451':'#facb6c')
      }
    }
  }
  // A watch pavilion on a cliff. All coordinates are half-resolution.
  const ox=981,oy=207;
  for(let x=-71;x<87;x++){
    const y=oy+4+abs(x)*.5+7*n(x/12,6)+rand()*4;
    box(ox+x,y,1,H-y,'#0c1126');
    box(ox+x,y,1,rand()*4,'#2a2943');
    if(x<0&&rand()<.4)box(ox+x,y+4,1,rand()*17,'#1e2038');
    if(x>25&&rand()<.1)pine(ox+x,y+2,rand()*34+12,'#080f21');
    if(x<-27&&rand()<.18)pine(ox+x,y+2,rand()*18+10,'#080f21');
  }
  line(ox,oy-85,ox,oy-114,'#161629',2);
  for(let i=0;i<4;i++)box(ox-2,oy-106+i*3,6,1,'#302033');
  box(ox,oy-115,2,2,'#ffda77');
  for(let j=0;j<4;j++){
    const y=oy-67+j*22,half=12+j*2,r=24+j*4;
    box(ox-half,y,half*2,23,'#1a1429');
    box(ox-half,y+8,half*2,8,'#873b28');
    for(let x=-half+1;x<half-1;x+=4){
      box(ox+x,y+8,3,7,'#de7032');box(ox+x,y+10,2,5,'#ffce76');
      box(ox+x,y+12,2,1,'#8a4334')
    }
    for(let x=-half;x<=half;x+=half)box(ox+x,y+2,2,21,'#441d23');
    box(ox-half-5,y+18,half*2+10,2,'#582939');
    for(let x=-half-5;x<half+6;x+=4)box(ox+x,y+15,1,6,'#221a2b');
    const pitch=j===0?22:11;
    for(let x=-r;x<=r;x++){
      const p=abs(x/r),d=y+3-7*pow(p,6),k=y-pitch*pow(1-p,2)-6*pow(p,8);
      box(ox+x,k,1,d-k+3,'#0d1227');
      box(ox+x,k,1,1,x<0?'#a97b51':'#414261');
      box(ox+x,d,1,1,'#854539');box(ox+x,d+2,1,1,'#542933')
    }
    for(let sign of [-1,1]){
      const x=ox+sign*(r-4);
      line(x,y+1,x,y+10,'#411924');
      box(x-1,y+6,3,4,'#e35623');box(x,y+7,1,2,'#ffdb75');
      glow(g,x,y+8,8,'#ff821957');
      line(x+sign*3,y-4,x+sign*5,y-9,'#19172b')
    }
    glow(g,ox-4,y+11,21,'#ff872539')
  }
  box(ox-28,oy+14,62,4,'#17182c');
  for(let i=0;i<44;i++)pine(1000+rand()*82,243+rand()*22,18+rand()*41,'#090f21');
  for(let i=0;i<34;i++)pine(50+rand()*120,240+rand()*41,15+rand()*42,'#070e20');
  return c
}
module.exports={sky,hills,glow};

