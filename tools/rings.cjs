'use strict';
const {createCanvas}=require('@napi-rs/canvas');
module.exports=function paintRings(){
  const PI=Math.PI,TAU=2*PI,rad=PI/180;
  const {sin,cos,pow,min,max,floor,abs,round,sqrt,atan2,asin,exp}=Math;
  const sat=v=>v<0?0:v>1?1:v,lerp=(a,b,t)=>a+(b-a)*t,mod=(x,w)=>((x%w)+w)%w;
  function smooth(lo,hi,x){const f=sat((x-lo)/(hi-lo));return f*f*(3-2*f)}
  let state=473591;
  function rand(){state=(Math.imul(state,1664525)+1013904223)>>>0;return state/4294967296}
  function surface(w,h=w){return createCanvas(w,h).getContext('2d')}
  const noiseGrid=Float32Array.from({length:65536},()=>rand()*2-1);
  function noise(x,y){
    let u=floor(x),v=floor(y),a=x-u,b=y-v;
    a=a*a*(3-2*a);b=b*b*(3-2*b);
    const i=(v&255)<<8,j=((v+1)&255)<<8,l=u&255,r=(u+1)&255;
    return lerp(lerp(noiseGrid[i+l],noiseGrid[i+r],a),lerp(noiseGrid[j+l],noiseGrid[j+r],a),b);
  }
  const rgb=c=>[c>>16,(c>>8)&255,c&255],pack=(r,g,b)=>r<<16|g<<8|b;
  function blend(a,b,t){const u=1-t;return pack((a>>16)*u+(b>>16)*t,((a>>8)&255)*u+((b>>8)&255)*t,(a&255)*u+(b&255)*t)}
  function tint(a,d){return pack(max(0,min(255,(a>>16)+d)),max(0,min(255,((a>>8)&255)+d)),max(0,min(255,(a&255)+d)))}
  function glow(g,x,y,r,c,m){
    const v=g.createRadialGradient(x,y,0,x,y,r);v.addColorStop(0,c);if(m)v.addColorStop(.39,m);v.addColorStop(1,'rgba(0,0,0,0)');g.fillStyle=v;g.fillRect(x-r,y-r,2*r,2*r)
  }

  const A=16.8*rad,B=15.8*rad,ca=cos(A),sa=sin(A),cb=cos(B),sb=sin(B);

  const rr=438,ringWidth=1710,ringHeight=950;
  const back=surface(ringWidth,ringHeight),front=surface(ringWidth,ringHeight);
  function rings(){
    const bands=[
      [1.166,1.327,0x8b9acc,.02,.28],[1.328,1.375,0xb7b4ce,.25,.55],
      [1.378,1.432,0xe4ced1,.5,.71],[1.449,1.53,0xb8b3c8,.45,.76],
      [1.53,1.576,0xf1d9c6,.6,.89],[1.578,1.596,0xfff0cd,.93,.97],
      [1.607,1.621,0xdcb2a2,.1,.22],[1.642,1.658,0xb9afbc,.23,.45],
      [1.659,1.716,0xcdbfb9,.58,.82],[1.722,1.763,0x847e99,.45,.61],
      [1.768,1.78,0xe5ccb3,.57,.68],[1.783,1.82,0xb4a8af,.36,.64],
      [1.828,1.858,0xffdfba,.36,.13],[1.876,1.88,0xfedeb6,.28,.35]
    ];
    for(const g of [back,front]){
      g.save();g.translate(ringWidth/2,ringHeight/2);g.rotate(-A);g.scale(1,sb);
      for(const [r0,r1,c,low,high] of bands){
        const s0=r0*rr,s1=r1*rr;
        const [cr,cg,cb]=rgb(c);
        function band(r,s,light,alpha){
          const grd=g.createLinearGradient(-rr*1.89,0,rr*1.89,0);
          const base=(u,v,w)=>'rgba('+round(cr*light*u)+','+round(cg*light*v)+','+round(cb*light*w)+','+alpha+')';
          grd.addColorStop(0,base(1.14,1.1,1.02));grd.addColorStop(.28,base(1.08,1.03,.97));
          grd.addColorStop(.55,base(1.03,1.02,1.04));grd.addColorStop(.79,base(.86,.87,.98));
          grd.addColorStop(1,base(1.06,1.04,1.06));
          g.strokeStyle=grd;g.lineWidth=s;g.beginPath();
          if(g===front)g.arc(0,0,r,0,PI);else g.arc(0,0,r,PI,TAU);
          g.stroke()
        }
        band((s0+s1)/2,s1-s0,1,(high+low)*.36);
        let s=s0;
        while(s<s1-.1){
          const n=min(s1-s,rand()*2.34+.93);
          const a=lerp(low,high,(s-s0)/(s1-s0));
          band(s+n/2,n+.68,.68+rand()*.59,a*(.62+rand()*.6));
          s+=n+rand()*.4
        }
        if(high>.65)band(s1,.75,1.3,.76)
      }
      g.restore();
      g.globalCompositeOperation='source-atop';
      if(g===front)glow(g,ringWidth*.705,ringHeight*.59,rr*.68,'#11143770','#1c204247');
      else glow(g,ringWidth*.81,ringHeight*.28,rr*.54,'#19183862','#22244934');
      g.globalCompositeOperation='source-over';
      for(let i=0;i<820;i++){
        const theta=(g===front?0:PI)+rand()*PI,r=(1.16+rand()*.74)*rr,x=r*cos(theta),y=sb*r*sin(theta);
        g.fillStyle=rand()<.8?'#ffecd3':'#cceeff';g.globalAlpha=.12+rand()*.61;
        g.fillRect(ringWidth*.5+ca*x+sa*y,ringHeight*.5-sa*x+ca*y,rand()*1.65+.48,1.22)
      }
      g.globalAlpha=1
    }
  }
  rings();

  return { back:back.canvas, front:front.canvas };
}