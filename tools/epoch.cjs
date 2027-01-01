'use strict';
const {createCanvas}=require('@napi-rs/canvas');
const {sin,cos,hypot,round,max,min,sqrt,pow,PI,floor}=Math;
module.exports=({art,add,text,glow,pathLine,d,arc,gradient,lettering})=>{
  let seed=113051;
  function rand(){seed=(Math.imul(seed,1664525)+1013904223)>>>0;return seed/4294967296}
  const tau=PI*2;
  // The paired moons share their relief. A curved terminator, high rim and
  // overlapping craters keep the satellite readable even as a 60-pixel disc.
  for(const red of [false,true]){
    const c=createCanvas(192,192),g=c.getContext('2d'),img=g.createImageData(192,192);
    const pits=Array.from({length:39},()=>[rand()*1.9-.95,rand()*1.9-.95,.018+.16*rand()**3]);
    for(let y=0;y<192;y++)for(let x=0;x<192;x++){
      const u=(x-95.5)/95,v=(y-95.5)/95,r=hypot(u,v);
      if(r>=1)continue;
      const z=sqrt(1-r*r),sun=max(0,min(1,-u*.77-v*.44+z*(red?.67:.49)));
      let val=.95+.10*sin(22*u+4*cos(8*v))+.067*sin(38*v+7*sin(u*12))+rand()*.22;
      for(const [a,b,size] of pits){
        const dist=hypot(u-a,v-b)/size;
        if(dist<1.14)val*=dist<.9?.78:((u-a+v-b>0)=== (dist<1.03))?1.21:.89;
      }
      const light=val*sun,edge=pow(r,24);
      const rgb=red?[35+191*light+edge*167,5+45*light*light+edge*62,22+8*light+edge*9]:
        [30+165*light+edge*104,42+151*light+edge*115,77+121*light+edge*122];
      if(red&&light>1)rgb[1]+=(light-1)*60;
      img.data.set([...rgb,255],(y*192+x)*4)
    }
    // Restore the random stream for the second palette, including crater positions.
    if(!red)seed=113051;
    g.putImageData(img,0,0);
    add(red?'RedMoon':'Moon',c)
  }
  for(const [name,col,inner] of [['RedGlow','#e019262a','#ff310372'],['Aqua','#089ca435','#37ffddb5'],['Fire','#f0190040','#ff9f16e4']]){
    art(name,256,256,g=>{glow(g,0,0,128,col);glow(g,0,0,71,col);glow(g,0,0,38,inner);if(name==='Fire')glow(g,0,0,12,'#fffc99ff')})
  }
  art('Doom',960,540,g=>{
    g.fillStyle=gradient(g,-420,-230,390,210,[[0,'#150b2145'],[.35,'#2a102b67'],[.68,'#8c213ac8'],[1,'#310524bf']]);
    g.fillRect(-480,-270,960,540);
    glow(g,189,-85,385,'#e129123e');
    for(let i=0;i<480;i++){
      const y=rand()*500-222,x=rand()*960-480;
      g.fillStyle=i%3?'#46081a15':'#fd632c09';
      g.fillRect(x,y,rand()*160,1+rand()*1.6)
    }
  });
  art('Veil',960,540,g=>{
    for(let i=0;i<960;i++){
      const x=i-480,h=47*sin(i/65)+23*cos(i/39)+10*sin(i/122)+144;
      const a=.4+.21*sin(i*.6)+.1*cos(i/4)+.08*rand();
      g.globalAlpha=a;
      const y=-h+sin(i/106)*55,len=65+42*sin(i/68)+24*rand();
      g.fillStyle=gradient(g,0,y-len,0,y+42,[[0,'#34256100'],[.48,'#187fbe7a'],[.7,'#51d9ca92'],[.79,'#62e6cca8'],[.91,'#38cbb538'],[1,'#34cce100']]);
      g.fillRect(x,y-len,1,len+42);
    }
  });
  art('Ash',380,260,g=>{
    g.fillStyle=gradient(g,0,-130,0,130,[[0,'#18062200'],[.35,'#660f21c0'],[.68,'#f3451ae0'],[1,'#240a25ff']]);
    g.fillRect(-190,-130,380,260);
    glow(g,6,61,129,'#ff9401a0')
  });
  art('Apocalypse',780,780,g=>{
    const halo=g.createRadialGradient(0,0,290,0,0,390);
    for(const [a,v] of [[0,'#ffb579'],[.025,'#ff4c14e0'],[.09,'#f3221c90'],[.3,'#e8062137'],[1,'#d9042200']])halo.addColorStop(a,v);
    g.fillStyle=halo;g.fillRect(-390,-390,780,780)
  });
  art('Shield',150,150,g=>{
    glow(g,0,0,75,'#22f6ffab');
    const h=g.createRadialGradient(0,0,1,0,0,53);
    [[0,'#3ad9d344'],[.75,'#2ce4d83f'],[1,'#91fffab0']].forEach(t=>h.addColorStop(...t));
    g.fillStyle=h;g.beginPath();g.arc(0,0,53,0,tau);g.fill();
    arc(g,53,'#befff0',2.2);arc(g,58,'#44eccc96',1.7);
    for(let i=0;i<6;i++){
      g.rotate(tau/6);d(g,0,-55,4,'#f8ffc4');pathLine(g,[[0,-51],[44,25]],'#ebffa479',1.5)
    }
  });
  art('Beacon',100,240,g=>{
    const fill=gradient(g,0,110,0,-120,[[0,'#ffffd68c'],[.15,'#65ffee95'],[.76,'#3be9fd2f'],[1,'#198dd900']]);
    pathLine(g,[[-4,104],[-38,-120],[38,-120],[4,104]],fill,1,true);
    pathLine(g,[[0,102],[0,-120]],fill,5);
    glow(g,0,91,41,'#dcfff8')
  });
  art('Blast',128,128,g=>{
    glow(g,0,0,62,'#ffa026af');glow(g,0,0,28,'#fffacfef');
    for(let j=0;j<19;j++){
      g.rotate(rand()*tau);
      pathLine(g,[[0,9],[-rand()*3,26],[0,26+rand()*37]],j%2?'#ffd687':'#fffad7',1,true)
    }
    arc(g,39,'#ffce7275',1.8)
  });
  art('Shaft',128,64,g=>{
    g.rotate(.32);pathLine(g,[[-56,0],[54,0]],gradient(g,-56,0,54,0,[[0,'#fc671100'],[1,'#ffde60']]),2.5);
    glow(g,49,0,12,'#ff9b05');d(g,50,0,3,'#fff7c2')
  });
  art('ShaftUp',128,64,g=>{
    g.rotate(-.32);pathLine(g,[[-56,0],[54,0]],gradient(g,-56,0,54,0,[[0,'#ffa12100'],[1,'#ffe47d']]),2.5);
    glow(g,49,0,12,'#ff9b05');d(g,50,0,3,'#fff7c2')
  });
  art('Mist',480,270,g=>{
    g.fillStyle=gradient(g,-194,0,118,0,[[0,'#060719ec'],[.62,'#0b0b24ca'],[1,'#0c0c1600']]);g.fillRect(-240,-135,480,270)
  });
  art('Music',224,58,g=>text(g,'35px STZhongsong','音乐音量',12,'#fff1c6',5));
  lettering.push('Music');
  require('./kingdom.cjs')({add,glow,rand});
};
