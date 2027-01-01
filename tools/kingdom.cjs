'use strict';
const {createCanvas}=require('@napi-rs/canvas');
const {round,abs,sin,cos,max,min,floor,PI}=Math;
module.exports=({add,glow,rand})=>{
  let g;
  const ink='#110e22',shade='#2d1830',rust='#913033',gold='#ffbc5d',hot='#fff3af',edge='#ff7541';
  function sprite(name,w,h,draw){
    const c=createCanvas(w,h);g=c.getContext('2d');draw();add(name,c)
  }
  function box(x,y,w,h,c){g.fillStyle=c;g.fillRect(round(x),round(y),round(w),round(h))}
  function l(x,y,u,v,c,w=1){
    const n=max(1,abs(round(x-u)),abs(round(y-v)));
    for(let i=0;i<=n;i++)box(x+(u-x)*i/n,y+(v-y)*i/n,w,w,c)
  }
  function poly(c,...p){
    const ys=p.map(a=>a[1]);
    for(let y=round(min(...ys));y<=max(...ys);y++){
      const xs=[];
      for(let i=0;i<p.length;i++){
        const [x1,y1]=p[i],[x2,y2]=p[(i+1)%p.length];
        if((y1<=y)!==(y2<=y))xs.push(x1+(x2-x1)*(y-y1)/(y2-y1))
      }
      xs.sort((a,b)=>a-b);
      for(let i=0;i<xs.length;i+=2)box(round(xs[i]),y,round(xs[i+1])-round(xs[i])+1,1,c)
    }
  }
  function roof(x,y,r,h){
    for(let i=-r;i<=r;i++){
      const s=abs(i/r),a=y-h*(1-s)**1.8-4*s**7,b=y+3-s**6*5;
      box(x+i,a,1,round(b)-round(a)+1,'#16162e');box(x+i,a,1,1,i<0?'#9993a0':'#6a4763');
      if(i%3===0)box(x+i,a+1,1,max(1,b-a-2),'#302841');
      box(x+i,b,1,1,'#c56240');box(x+i,b+1,1,1,'#662030')
    }
    for(let s of [-1,1]){l(x+r*s,y-4,x+(r+2)*s,y-7,ink);box(x+r*s,y+1,1,3,gold)}
  }
  function tower(x,y,r,floors,glass=false){
    const ht=round(r*.78);
    for(let j=0;j<floors;j++){
      const v=y-(j+1)*ht,wide=r-j;
      box(x-wide,v,wide*2,ht+1,shade);
      box(x-wide,v+3,wide*2,ht-4,'#a63d2a');
      for(let u=-wide+1;u<wide-1;u+=3){
        box(x+u,v+4,2,ht-6,glass?'#39bdae':'#ff962e');
        box(x+u,v+4,1,ht-7,glass?'#a8fff0':'#ffe798')
      }
      box(x-wide-2,v+ht-2,2*wide+5,2,ink);
      roof(x,v,round(wide*1.48),j===floors-1?wide:wide*.6)
    }
    const top=y-floors*ht-r+floors;
    l(x,top+1,x,top-11,ink,2);l(x,top-11,x,top-17,glass?'#4fe9d2':gold);
    box(x-1,top-10,4,1,gold);
    glow(g,x,top-13,glass?13:5,glass?'#50fddc99':'#ffb0387e')
  }
  for(let j=0;j<3;j++)sprite('City'+j,336,174,()=>{
    for(let i=0;i<290;i++){
      const x=rand()*332,y=148+rand()*24-(1-abs(x-168)/169)*rand()*(44+j*17),w=3+rand()*8;
      box(x-w,y,2*w,177-y,'#23213e');
      for(let k=0;k<15;k++)if(rand()<.65)box(x-w+rand()*2*w,y+rand()*13,rand()*1+.5,1,rand()<.5?'#ffae54':'#fe7340');
      roof(round(x),round(y)-2,round(w+1),w*.59)
    }
    if(j>0){
      for(const s of [-1,1]){
        for(let u=37;u<119;u++){
          const y=104+j*3+(u-37)*.28+7*sin((u-37)*.039);
          box(168+s*u,y,1,8,'#241528');box(168+s*u,y+1,1,1,'#ff9e3f');
          if(u%13<3)box(168+s*u,y+5,1,34,'#241625')
        }
        tower(168+s*112,147,10,3);
        tower(168+s*52,138,13,4,j===2)
      }
      tower(168,137,20,j===2?6:4,j===2);
    }else tower(168,143,12,3);
    for(let x=0;x<336;x++){
      const dy=(x-168)/168,y=141+dy*dy*23;
      box(x,y,1,176-y,'#18182e');box(x,y,1,2,'#795064');
      if(x%5>1)box(x,y-3,1,3,'#251c2c');
      if(x%7===0)box(x,y+4,2,3,x%3?gold:edge)
    }
    for(let x of [57,112,224,279])tower(x,162,9,2);
    tower(168,164,17,2);
    for(let i=0;i<128;i++)box(rand()*336,155+rand()*19,1+rand(),1,rand()<.5?gold:'#eb7238');
    for(let x of [68,117,165,238,299])glow(g,x,145,46,'#f68a322f')
  });
  sprite('Ruins',480,103,()=>{
    for(let i=0;i<228;i++){
      const x=rand()*480,y=58+rand()*34,w=rand()*12;
      box(x,y,w,104-y,'#221324');box(x,y,w,1,'#71302c');
      if(rand()<.6)poly('#25152a',[x-3,y+2],[x+w/2,y-w*.87],[x+w+2,y+1]);
      if(rand()<.3)box(x+1,y+3,2,1,edge)
    }
    for(let x of [53,112,142,187,240,276,323,408]){
      const h=round(rand()*35);
      box(x-7,h+15,14,81,ink);box(x-9,h+14,18,2,'#492137');
      for(let i=0;i<8;i++)box(x-7+rand()*14,h+5+rand()*9,2,14,ink);
      l(x-5,h+11,x+6,h,ink,2);l(x,h+4,x+9,h+1,ink);
      for(let i=0;i<5;i++)box(x-6+rand()*11,h+19+rand()*11,1,2,'#f05728')
    }
    box(0,89,480,14,ink);
    const fade=g.createLinearGradient(0,0,480,0);
    for(const [u,color] of [[0,'#0000'],[.1,'#000'],[.9,'#000'],[1,'#0000']])fade.addColorStop(u,color);
    g.globalCompositeOperation='destination-in';box(0,0,480,103,fade)
  });
  // Infantry and cavalry are animated in local joint coordinates. Two ranks
  // have independent strides, weapon arcs and contact poses.
  for(let f=0;f<8;f++){
    const phase=f*PI*.25,cycle=sin(phase),bob=round(cos(phase*2));
    for(const enemy of [false,true])for(const attack of [false,true]){
      sprite((enemy?'Foe':'Guard')+(attack?'Hit':'Run')+f,80,64,()=>{
        if(enemy){g.translate(80,0);g.scale(-1,1)}
        const a=attack?f/7:0,x=33+round(attack?sin(a*PI)*5:cycle),y=41+(attack?0:bob);
        const armor=enemy?'#491226':'#342942',rim=enemy?edge:gold;
        for(const s of [-1,1]){
          const u=attack?9*s:cycle*10*s,dy=attack?0:max(0,cos(phase)*s*6),v=x+u;
          l(x,y+2,x+u*.6+3,50-dy,ink,4);
          l(x+u*.6+3,50-dy,v,58-dy,ink,3);
          l(v,59-dy,v+4,59-dy,ink,2)
        }
        poly(ink,[x-8,y+6],[x-4,y-8],[x+5,y-9],[x+7,y+6]);
        poly(armor,[x-4,y-9],[x+3,y-9],[x+6,y-2],[x,y+2],[x-6,y-5]);
        for(let i=0;i<3;i++)l(x-4,y+i*3,x+4,y+i*3,enemy?'#66202a':'#58404a');
        box(x-3,y-16,9,8,ink);box(x-2,y-18,6,3,ink);box(x+2,y-14,4,1,enemy?'#ff4311':gold);
        l(x-2,y-18,x+4,y-18,rim);l(x+5,y-16,x+7,y-14,rim);
        if(!enemy){
          l(x-1,y-19,x-3,y-24,rust,2);l(x-3,y-24,x-10,y-21,rust,2);
          poly('#8e2731',[x-2,y-9],[x-21,y-6+bob],[x-17,y-3+bob],[x-26,y+1],[x-6,y+1]);
          l(x-19,y-6+bob,x-6,y-9,edge)
        }else{
          poly(ink,[x-2,y-14],[x-10,y-20],[x-12,y-27],[x-5,y-20],[x+1,y-18]);
          poly(ink,[x+1,y-15],[x+8,y-23],[x+6,y-16]);
          for(let k=0;k<4;k++)l(x-4,y-8+3*k,x-13+k,y-13+k,ink,2)
        }
        const angle=attack?(-1.87+2.25*(.5-.5*cos(a*PI))):(-.44+.09*cycle);
        const dx=cos(angle),dy=sin(angle),ex=x+8+3*dx,ey=y-5+dy*5,len=attack?25:34;
        l(x,y-7,ex,ey,ink,3);l(ex-13*dx,ey-13*dy,ex+len*dx,ey+len*dy,ink,2);
        l(ex+8*dx,ey+8*dy,ex+len*dx,ey+len*dy,rim);
        l(ex+(len-5)*dx,ey+(len-5)*dy,ex+len*dx,ey+len*dy,hot,2);
        const sx=x+2;
        poly(ink,[sx-5,y-7],[sx+6,y-9],[sx+8,y+2],[sx+2,y+8],[sx-4,y+4]);
        l(sx+5,y-8,sx+7,y+2,rim);
        l(sx-5,y-7,sx+5,y-8,rim);
        l(sx-1,y-3,sx+2,y+1,armor,2);box(sx+2,y-4,2,2,rim)
      })
    }
    for(const beast of [false,true])sprite((beast?'Wolf':'Rider')+f,112,90,()=>{
      if(beast){g.translate(112,0);g.scale(-1,1)}
      const y=beast?59+bob:51+bob,x=47;
      for(let i=0;i<4;i++){
        const t=phase+i*.91,dir=i<2?-1:1,start=x+dir*13;
        const knee=start+sin(t)*8+dir*4,toe=start+sin(t)*19+dir*9;
        const h=81-max(0,cos(t)*11);
        l(start,y+1,knee,h-11,ink,6);l(knee,h-10,toe,h,ink,3);l(toe,h,toe+4,h,ink,3)
      }
      poly(ink,[21,y-3],[30,y-11],[62,y-12],[77,y-3],[68,y+8],[33,y+9]);
      l(32,y-9,14,y-9+bob,ink,5);l(16,y-8+bob,2,y-4-bob,ink,3);
      if(beast){
        poly(ink,[48,y],[50,y-20],[57,y-14],[57,y-27],[66,y-17],[74,y-27],[76,y-15],[90,y-8],[98,y-8],[94,y-2],[80,y-1],[90,y+3],[94,y+2],[91,y+7],[70,y+7]);
        for(let j=0;j<5;j++){
          const u=28+j*7,v=y-9-j*1.5;
          poly('#230f20',[u,v+3],[u-9,v-14],[u+9,v]);
          l(u-9,v-14,u+9,v,edge)
        }
        l(79,y-11,85,y-9,'#ff3300',2);box(84,y-10,2,1,hot);
        for(let i=0;i<4;i++)box(86+i*2,y-2,1,2,'#ffad77')
      }else{
        poly(ink,[49,y-5],[65,y-24],[65,y-34],[70,y-31],[72,y-36],[76,y-29],[87,y-21],[85,y-14],[80,y-15],[72,y-18],[68,y+3]);
        l(73,y-28,86,y-21,gold);l(68,y-17,84,y-19,'#8b3f34',2);
        box(77,y-24,2,1,hot);
        poly('#702536',[28,y-7],[61,y-6],[56,y+8],[30,y+4]);
        l(29,y+3,56,y+7,gold);l(43,y-20,49,y-1,ink,7);l(52,y-4,48,y+10,ink,4);
        box(46,y-30,8,9,ink);box(48,y-32,5,3,ink);l(47,y-32,53,y-32,gold);
        l(49,y-32,45,y-37,rust,2);l(45,y-37,32,y-35-bob,rust,2);
        poly('#942436',[46,y-23],[23,y-27+bob],[5,y-23-bob],[24,y-22],[14,y-16],[42,y-13]);
        l(46,y-23,23,y-27+bob,edge);l(48,y-20,66,y-9,ink,4);
        l(29,y-5,104,y-33+bob,ink,2);l(69,y-21,108,y-35+bob,gold)
      }
    });
    for(let side=0;side<2;side++)sprite((side?'Torn':'Banner')+f,56,94,()=>{
      if(side){g.translate(56,0);g.scale(-1,1)}
      l(44,6,37,94,ink,2);l(45,5,42,38,side?edge:gold);
      poly(gold,[42,8],[45,0],[47,8]);box(39,8,11,2,ink);
      for(let i=0;i<40;i++){
        const y=10+round(2*sin(i/4-phase)+i*.17),x=43-i;
        const low=round((side?17:23)-i*.25+2*sin(phase+i/5));
        if((i>32&&i%4<2)||(side&&i>26&&i%2))continue;
        box(x,y,1,low,side?'#2a0b21':sin(i*.32-phase)>.15?'#b22b21':'#761831');
        box(x,y,1,1,side?edge:gold);if(i<25)box(x,y+low,1,1,side?rust:gold);
        if(i>6&&i<19){
          const h=round((6-abs(i-12))*(side?.58:1.12));
          box(x,y+10-h,1,1,side?edge:gold);box(x,y+10+h,1,1,side?edge:gold);
          if(side&&i===12)box(x,y+8,1,5,gold)
        }
      }
    });
    // Each swordsman has a wind-up, lunge, contact pose and recovery.
    // The engagement point is x=166. The opponent uses the same local axis.
    for(let moving of [false,true])for(let demon of [false,true])sprite((demon?'Reaver':'Captain')+(moving?'Stride':'')+f,216,174,()=>{
      if(demon){g.translate(216,0);g.scale(-1,1)}
      const k=moving?.32+.1*cycle:[0,.09,.25,.64,.92,1,.83,.46][f];
      const angle=moving?-.89+cycle*.12:[-1.94,-1.83,-1.44,-1.05,-.76,-.51,-.68,-1.14][f];
      const x=76+round(18*k),y=83+round(8*k)-(demon?10:0);
      const rim=demon?'#fa4318':'#ffca6d',line=demon?'#982335':'#99714c';
      const dark='#090a18',plate=demon?'#241021':'#232235';
      // Foreshortened legs and layered, articulated scale armour.
      if(moving){
        for(const sign of [-1,1]){
          const leg=cycle*sign,foot=61+leg*41,heel=155-17*max(0,cos(phase)*sign);
          const knee=81+leg*23,kneeY=135-18*max(0,cos(phase)*sign);
          l(64,107,knee,kneeY,dark,14);l(knee,kneeY,foot,heel,dark,11);
          l(foot,heel+4,foot+14,heel+6,dark,7);
          l(knee+13,kneeY,foot+11,heel,line)
        }
      }else{
        poly(dark,[54,112],[87,108],[120,134],[114,159],[127,168],[101,169],[99,144],[76,133],[36,168],[21,168],[46,136]);
        l(94,120,119,134,line,2);l(117,135,112,158,line)
      }
      poly(dark,[x-17,y-10],[x+18,y-14],[x+23,y+10],[89,112],[108,136],[81,130],[64,142],[28,144],[54,112]);
      for(let j=0;j<5;j++){
        const v=104+j*5,u=53-j*3;
        poly(plate,[u,v],[83,v-2],[89+2*j,v+3],[u-2,v+6]);l(u,v+5,84,v+3,line);
        for(let i=0;i<5;i++)box(u+2+i*6,v+2,2,1,dark)
      }
      if(!demon){
        // Split silk cloak and helmet ribbon stream behind the charge.
        for(let i=0;i<x-2;i++){
          const v=y-9+round(sin(i/9+phase)*3+i*.29);
          const len=round(32-i*.26+7*sin(i*.13+phase));
          if(i>x-19&&i%5===0)continue;
          box(x-i-3,v,1,len,'#711830');box(x-i-3,v,1,len*.4,'#ae2623');
          box(x-i-3,v,1,1,'#ff743c');
          box(x-i-3,v+len-3,1,2,'#e45225');
          if(i>13)box(x-i-3,v+len+4,1,2,'#862638')
        }
        poly(dark,[x-13,y-12],[x-7,y-29],[x+4,y-37],[x+15,y-29],[x+20,y-22],[x+15,y-20],[x+14,y-8],[x,y+1]);
        poly(plate,[x-7,y-26],[x+2,y-34],[x+11,y-27],[x+13,y-23],[x,y-21]);
        l(x+3,y-34,x+15,y-28,gold);l(x-3,y-21,x+20,y-23,rim,2);
        box(x+9,y-18,7,1,hot);l(x+14,y-17,x+12,y-8,line);
        poly(gold,[x+3,y-29],[x-4,y-46],[x+6,y-37],[x+10,y-30]);
        for(let i=0;i<49;i++){
          const v=y-43+sin(phase+i*.19)*2+i*.23;
          box(x-5-i,v,1,6-i*.09,'#aa2024');box(x-5-i,v,1,1,edge)
        }
      }else{
        poly(dark,[x-37,y+7],[x-52,y-12],[x-30,y-8],[x-40,y-28],[x-19,y-19],[x-22,y-36],[x+1,y-46],[x+22,y-33],[x+28,y-19],[x+18,y-7],[x+11,y+9]);
        for(let j=0;j<3;j++){
          const u=x-3+j*10,v=y-25-j*3;
          poly(dark,[u-10,v+1],[u-28+j*8,v-16],[u-38+j*13,v-40],[u-20+j*8,v-23],[u+10,v-7]);
          l(u-38+j*13,v-40,u-20+j*8,v-23,edge);l(u-20+j*8,v-23,u+10,v-7,line)
        }
        poly(plate,[x-12,y-22],[x+16,y-34],[x+23,y-25],[x+9,y-21],[x+3,y-12]);
        l(x+7,y-19,x+20,y-22,'#ff2414',3);l(x+11,y-19,x+20,y-22,hot);
        glow(g,x+14,y-19,16,'#fb230780');
        for(let j=0;j<4;j++)box(x+15+j*3,y-10-j,2,j%2?3:5,rim);
        for(let j=0;j<5;j++){
          const u=x-14-j*6,v=y-5+j*8;
          poly(dark,[u+5,v],[u-36,v-9],[u-10,v+12]);
          l(u+5,v,u-36,v-9,line);l(u-21,v+5,u-34,v+13,edge)
        }
      }
      // Sweeping sword, guard, gauntlet and near shoulder.
      const wx=x+16+14*k,wy=y+5+2*k+(demon?9:0);
      l(x-2,y-8,wx-6,wy,dark,11);l(x+4,y-8,wx,wy+2,line,2);
      const at=(dist,offset)=>[wx+cos(angle)*dist-sin(angle)*offset,wy+sin(angle)*dist+cos(angle)*offset];
      l(...at(-17,0),...at(18,0),dark,4);
      l(...at(7,-12),...at(7,12),rim,2);
      if(demon){
        poly('#310c25',at(6,-5),at(43,-7),at(85,-21),at(66,4),at(49,8),at(11,5));
        l(...at(6,-5),...at(43,-7),edge,2);l(...at(43,-7),...at(85,-21),edge,2);
        l(...at(81,-18),...at(65,3),gold,2);
        for(let j=0;j<4;j++)l(...at(18+9*j,-3),...at(11+9*j,3),edge);
      }else{
        poly('#adaca6',at(8,-3),at(76,-3),at(91,-1),at(76,3),at(8,3));
        l(...at(10,-3),...at(88,-1),'#fffac5',2);l(...at(13,1),...at(78,0),'#535476');
      }
      poly(dark,[x-24,y-1],[x-11,y-15],[x+7,y-10],[x+13,y+2],[x-12,y+13]);
      l(x-24,y-1,x-11,y-15,rim,2);l(x-11,y-15,x+7,y-10,rim,2);
      for(let j=0;j<4;j++)l(x-18+j*2,y+1+j*3,x+6+j,y-5+j*3,line);
      box(wx-3,wy-3,9,8,dark);l(wx-3,wy-3,wx+4,wy-3,rim)
    })
  }
};
