'use strict';
// Low-resolution hand-coloured map symbols. Anchors are placed by the same
// elevation and catchment data that produced the orbital view.
const {createCanvas}=require('@napi-rs/canvas');
module.exports=({add})=>{
  const {round,floor,abs,sin,cos,min,max,PI}=Math;
  let state=30905,g;
  function rand(){state=(Math.imul(state,1664525)+1013904223)>>>0;return state/4294967296}
  function make(name,w,h,f){
    const c=createCanvas(w,h);g=c.getContext('2d');f();add(name,c)
  }
  function box(x,y,w,h,c){g.fillStyle=c;g.fillRect(round(x),round(y),w,h)}
  function line(x,y,a,b,c){
    const n=max(1,abs(x-a),abs(y-b));
    for(let i=0;i<=n;i++)box(x+(a-x)*i/n,y+(b-y)*i/n,1,1,c)
  }
  function tree(x,y,h){
    line(x+1,y,x+h*.58,y+1,'#14213791');
    line(x,y,x,y-h,'#122b2e');
    for(let i=1;i<h;i++){
      const half=round((i+2)*.28*rand()+1),at=y-h+i;
      line(x-half,at+1,x+half,at+1,'#113837');
      box(x-half,at,half+1,1,i<h*.45?'#769751':'#447d4c');
      if(rand()>.5)box(x,at,1,1,'#2c644b')
    }
    box(x,y-h,1,1,'#a8bb60')
  }
  for(let i=0;i<4;i++)make('Grove'+i,19,16,()=>{
    for(let j=0;j<4;j++)tree(3+rand()*11,10+j,4+round(rand()*5))
  });
  for(let i=0;i<8;i++)make('Peak'+i,43,33,()=>{
    const h=i<4?18+i:23+i%4;
    const rock=['#253042','#393a47','#594c50','#7b6250','#9e7556','#d49a68','#f5d08c'],
          ice=['#576681','#74829a','#a4bac5','#d5e2dd','#fff3d2'];
    const bias=rand()-.55;
    for(let j=0;j<6;j++)box(12+round(rand()*8),26+j,18+round(rand()*4),1,'#201e3340');
    for(let y=0;y<h;y++){
      const w=(y+1)/h,center=round(20+(1-w)*bias*11+sin(y*.75)*1.4);
      const right=round((w**1.21)*18+rand()*1.6),left=round((w**1.09)*19+rand()*1.4);
      for(let x=-left;x<=right;x++){
        const ridge=sin((x+1.8)*8/(y+2)+bias)*1.26+sin(x*1.4+y*.37)*.57;
        let light=x<0?4.25:1.1;
        if(x===-left)light=5.9;
        if(x===right)light=.45;
        const tone=min(6,max(0,floor(light+ridge+rand()*1.62)));
        const frost=(i>=4 && w<.34+.14*ridge+rand()*.06 && x<right);
        const color=frost?ice[round(tone*.666)]:rock[tone];
        if(y>h-4 && rand()>.58)continue;
        box(x+center,y+29-h,1,1,color)
      }
    }
    for(let k=0;k<6;k++){
      const x=5+round(rand()*31);
      if(rand()>.39)tree(x,28+round(rand()*3),2+round(rand()*3))
    }
  });
  make('Ripple',22,8,()=>{
    for(let i=0;i<3;i++)for(let j=0;j<7;j++){
      const x=2+i*5+j;
      box(x,i*2+(j<3?1:0),1,1,j<4?'#86d1c791':'#f5ecd482')
    }
  });
  function cottage(x,y,large=false){
    const w=large?7:5,h=large?7:4;
    box(x-w,y-h,2*w+1,h+2,'#211e2b');
    box(x-w+1,y-h+1,w,h,'#f2cd80');
    box(x+1,y-h+1,w-1,h,'#975238');
    box(x-2,y-2,3,3,'#513332');
    box(x+3,y-3,1,2,'#ffcc67');
    for(let i=-w-2;i<=w+2;i++){
      const a=abs(i/(w+2)),roof=y-h-round(4*(1-a)**1.6+2*a**6);
      const foot=y-h+1-round(2*a**7);
      box(x+i,roof,1,foot-roof+1,'#222332');
      box(x+i,roof,1,1,i<0?'#f8bb59':'#7e4631');
      if(foot-roof>1)box(x+i,roof+1,1,foot-roof-1,i<0?'#a23d24':'#59272a')
    }
  }
  for(let i=0;i<3;i++)make('Village'+i,47,40,()=>{
    for(let j=0;j<12;j++){
      const w=round(Math.sqrt(1-((j-6)/7)**2)*21);
      box(23-w,j+23,2*w,1,j<10?'#412616a1':'#26232499');
      box(23-w,j+22,2*w-3,1,j%2?'#cd9e51':'#b68c45')
    }
    tree(8,27,12);tree(36,24,8);
    if(i>0)cottage(15,23);
    if(i===2)cottage(33,21);
    cottage(23,28,true);
    if(i>0)cottage(33,31);
    if(i===2)cottage(12,32);
    line(23,17,23,4,'#232228');
    box(24,5,8,4,'#8d2525');box(25,5,6,1,'#ffd369');box(31,7,4,2,'#d44e2a')
  });
}

