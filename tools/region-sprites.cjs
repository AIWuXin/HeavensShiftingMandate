'use strict';
// Original, whole-pixel silhouettes. The eaves echo the palaces on the silk.
module.exports=({art})=>{
  let pen;
  function make(id,w,h,fn){
    art(id,w,h,g=>{pen=g;pen.translate(-w/2,-h/2);fn()})
  }
  const box=(x,y,w,h,col)=>{pen.fillStyle=col;pen.fillRect(Math.round(x),Math.round(y),w,h)};
  const flags=['#c3472a','#278965','#3681b5','#a4546f'];
  const dark='#20212b',cream='#fff1b3';
  function mast(x,y,h,tint){
    box(x,y-h,1,h,dark);box(x+1,y-h,1,h,'#d69d56');
    box(x+1,y-h-1,1,1,cream);box(x+2,y-h,11,6,dark);
    box(x+2,y-h,10,5,tint);box(x+12,y-h+1,3,1,tint);box(x+12,y-h+4,3,1,tint);
    box(x+3,y-h,8,1,'#f9dc91');box(x+5,y-h+2,2,2,'#fbc675')
  }
  function hall(x,y,r){
    box(x-r+1,y-1,r*2-1,7,'#38212a');
    box(x-r+2,y+1,r*2-3,4,'#9c5731');
    box(x-r+2,y+1,r-2,4,'#ce8851');
    box(x-r+1,y+4,r*2-1,1,'#e9b469');
    for(let i=-r+3;i<r-1;i+=3){
      box(x+i,y+1,2,3,'#472429');box(x+i,y+2,1,1,cream)
    }
    for(let i=-r;i<=r;i++){
      const t=Math.abs(i/r),tip=Math.round(-5+4*t-2.7*t**8),edge=-Math.round(3*t**7);
      box(x+i,y+tip,1,edge-tip+2,dark);
      box(x+i,y+tip+1,1,Math.max(1,edge-tip-1),i<0?'#bb4826':'#7f3121');
      box(x+i,y+edge,1,1,i<1?'#ffbe5b':'#be6735');
      if(!(i%3))box(x+i,y+tip+1,1,1,i<0?'#fa9941':'#d8712d')
    }
    box(x-r,y-4,1,1,cream);box(x+r,y-4,1,1,cream);
    box(x-3,y-5,7,1,'#fdb750')
  }
  for(let i=0;i<4;i++)make('Citadel'+i,72,60,()=>{
    for(let k=0;k<17;k++){
      const w=Math.round(34*Math.sqrt(1-((k-8)/9)**2));
      box(37-w,40+k,w*2,1,'#091122a3');
      box(35-w,38+k,w*2,1,k%2?'#61513d':'#948056')
    }
    for(let x=8;x<66;x+=10){
      box(x-2,29+x%3,4,11,'#12312a');
      box(x-1,25+x%3,2,11,'#5e813f')
    }
    mast(36,19,16,flags[i]);
    hall(36,23,11);hall(36,30,15);
    hall(16,34,10);hall(56,34,10);hall(36,37,18);
    box(8,41,56,10,dark);box(10,42,53,7,'#94694e');
    box(10,42,25,6,'#b08a61');
    for(let x=9;x<64;x+=4){
      box(x,39,2,3,'#4d3d38');box(x,39,2,1,'#f9d487');box(x+2,43,1,3,'#56443c')
    }
    box(9,41,54,1,'#e7ba73');box(11,48,51,1,'#c89c6c');
    hall(11,41,8);hall(61,41,8);hall(36,42,10);
    box(31,45,11,7,'#744637');box(32,46,9,6,dark);
    box(33,46,6,6,'#9e4831');box(34,46,3,6,'#ffac43');box(34,47,2,4,'#ffe299');
    for(let k=0;k<4;k++)box(31-k,52+k,10+k*2,1,k%2?'#80503d':'#e2bb7c')
  });
  for(let color=0;color<4;color++)make('MarketFlag'+color,22,20,()=>{
    mast(3,18,15,flags[color])
  });
  for(let s=0;s<2;s++)make('Trader'+s,34,32,()=>{
    if(s){pen.translate(34,0);pen.scale(-1,1)}
    box(1,27,28,1,'#8dddd699');box(4,29,19,1,'#ecf9ccbe');box(11,30,10,1,'#81dfe0b7');
    box(5,23,26,2,dark);box(8,25,19,3,dark);box(9,25,17,2,'#9f572c');
    box(5,23,26,1,'#f0b769');box(28,22,4,1,'#f5d87d');
    box(17,2,1,21,dark);box(18,2,1,21,'#b57942');
    box(11,2,7,2,'#ba3e23');box(10,2,4,1,cream);
    for(let j=0;j<5;j++){
      const x=7+Math.abs(j-3);
      box(x,6+3*j,17-x,3,'#77442b');box(x+1,6+3*j,16-x,2,'#fff0bd');
      box(x,8+3*j,17-x,1,'#dda062');
      if(j){box(19,7+j*3,3+j,3,'#ce8652');box(19,7+j*3,2+j,2,cream)}
    }
  });
  for(let k=0;k<4;k++)make('Heath'+k,32,18,()=>{
    for(let n=0;n<7;n++){
      let x=2+((n*17+k*11)%25),y=3+((n*5+k*2)%12);
      box(x,y,2+n%3,1,'#293f32ac');box(x+1,y-1,2,1,'#e8d47791');
      if(n%3===0){
        box(x+2,y-2,1,2,'#24452a99');box(x+3,y-3,1,2,'#ddd68193')
      }
    }
  });
  for(const flip of [false,true])make(flip?'ReturnCart':'Cart',31,19,()=>{
    if(flip){pen.translate(31,0);pen.scale(-1,1)}
    box(1,14,29,2,'#26232088');
    for(const x of [6,15,22,26])box(x,10,2,5,dark);
    box(2,5,16,8,dark);box(3,6,14,5,'#bc6636');
    box(5,3,11,7,'#eabf77');box(6,2,9,2,cream);
    box(13,5,3,5,'#824429');box(4,13,4,3,dark);box(14,13,4,3,dark);
    box(19,8,9,4,'#613a28');box(20,8,7,1,'#e3a051');box(25,4,2,6,'#9e5b31');
    box(25,5,5,3,dark);box(26,5,4,2,'#dc9555')
  });
  make('Ancient',46,36,()=>{
    box(1,29,42,3,'#18212793');box(5,27,31,2,'#868063');
    for(let x=5;x<41;x+=9){
      const y=6+(x*3)%8;
      box(x,y,6,29-y,'#25313a');box(x+1,y,3,29-y,'#aba177');box(x+1,y,1,26-y,'#e9ca90');
      box(x-1,y,8,2,'#d7bb82');box(x,y+2,6,2,'#6c6558');
      box(x+2,23,3,4,'#4b693f');box(x+3,26,5,3,'#294738')
    }
    box(3,6,21,5,'#353843');box(4,6,19,2,'#ead097');box(5,8,16,2,'#9d916f');
    box(3,10,5,5,'#57633c');box(16,8,2,6,'#3a533d');
    box(28,27,7,3,'#82755e');box(30,26,7,2,'#ddc58b')
  });
  make('Quay',24,22,()=>{
    box(1,16,22,1,'#b2e6d9c3');box(4,18,13,1,'#d6f4d8');
    box(5,8,15,8,'#35242b');box(6,9,13,4,'#af7342');
    for(let k=0;k<5;k++)box(6+3*k,9,1,5,'#e8b867');
    box(16,2,2,11,dark);box(16,1,1,10,'#f4b65b');
    box(14,2,5,5,dark);box(15,3,3,3,'#ffc15d');box(16,3,1,2,cream)
  });
  make('Farmland',55,32,()=>{
    for(let k=0;k<5;k++){
      const a=4+(k%3)*15,b=5+Math.floor(k/3)*12;
      for(let j=0;j<10;j++){
        const x=a+Math.round(j*.38),y=b+j;
        box(x,y,13,1,j%2?'#765b24b9':'#d49430ac');
        for(let i=0;i<3;i++)box(x+2+i*4,y,1,1,k%2?'#fae996bd':'#abb943d9')
      }
    }
  })
}
