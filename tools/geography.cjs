'use strict';
// Offline pixel terrain for the title screen. Longitude runs west to east, north at top.
const {createCanvas, Path2D} = require('@napi-rs/canvas');
module.exports=function paintMap(){
  const PI=Math.PI,TAU=PI*2,rad=PI/180;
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

  const TW=1440,TH=TW/2,K=TW/360,N=TW*TH;
  const idx=(a,b)=>min(TH-1,max(0,round((90-b)*K)))*TW+mod(round((a+180)*K),TW);
  const mask=surface(TW,TH),paths=surface(TW,TH),ridge=surface(TW,TH);
  for(const g of [mask,paths,ridge]){g.setTransform(K,0,0,-K,TW*.5,TH*.5);g.fillStyle='#fff';g.strokeStyle='#fff';g.lineCap='round';g.lineJoin='round'}
  function land(coords){
    mask.beginPath();coords.forEach(([x,y],i)=>i?mask.lineTo(x,y):mask.moveTo(x,y));mask.closePath();mask.fill()
  }
  function island(x,y,rx,ry,angle=0){mask.beginPath();mask.ellipse(x,y,rx,ry,angle,0,TAU);mask.fill()}
  land([[-105,55],[-103,69],[-86,72],[-74,67],[-54,72],[-46,65],[-31,70],[-16,64],[-9,69],[3,62],[9,69],[28,70],[43,61],[40,54],[55,54],[70,64],[81,55],[77,39],[65,41],[60,32],[53,30],[56,21],[48,11],[52,6],[49,-4],[46,-12],[45,-28],[39,-36],[30,-31],[26,-17],[20,-20],[12,-14],[7,-12],[5,-8],[1,-6],[.6,-2],[7,-1.6],[10,-1],[14,1],[20,2],[19,7],[26,12],[24,18],[17,21],[12,19],[7,21],[1,18],[-1,15],[-6,18],[-12,20],[-16,24],[-25,24],[-30,20],[-32,12],[-24,9],[-22,5],[-17,4],[-12,1],[-9.5,1],[-7,-1.7],[-8,-3.8],[-15,-7.4],[-18,-15],[-20,-21],[-31,-19],[-39,-24],[-48,-19],[-53,-26],[-63,-17],[-63,-6],[-56,3],[-68,5],[-77,18],[-67,22],[-57,19],[-51,29],[-60,34],[-72,32],[-78,45],[-90,40],[-97,48]]);
  land([[-48,-35],[-32,-29],[-20,-34],[-8,-32],[0,-40],[5,-53],[17,-56],[14,-68],[-15,-77],[-33,-62],[-54,-64],[-70,-52],[-61,-39]]);
  land([[66,-15],[73,-8],[80,-14],[91,-3],[91,7],[84,22],[86,27],[101,27],[110,40],[118,50],[135,55],[140,48],[148,51],[160,35],[152,26],[158,17],[149,20],[145,12],[131,8],[125,1],[137,-6],[139,-17],[131,-24],[121,-20],[116,-30],[104,-29],[92,-45],[72,-41],[76,-31],[63,-28]]);
  land([[-176,48],[-168,59],[-139,62],[-135,50],[-124,47],[-127,37],[-113,31],[-108,9],[-116,10],[-120,-1],[-111,-3],[-104,-13],[-91,-15],[-93,-32],[-103,-41],[-121,-37],[-126,-24],[-143,-29],[-148,-16],[-153,-6],[-138,10],[-140,18],[-147,22],[-152,34],[-167,29]]);
  land([[-193,-21],[-180,-28],[-167,-22],[-157,-35],[-147,-35],[-150,-48],[-164,-65],[-199,-70],[-205,-40]]);
  land([[167,-21],[180,-28],[193,-22],[203,-35],[213,-35],[210,-48],[196,-65],[161,-70],[155,-40]]);
  for(const a of [[-156,5,8,3,-.55],[-168,0,6,11,.45],[-86,-6,5,3],[-77,-23,4,10,-.8],[-95,24,6,4],[-86,10,3,7],[46,-55,15,7,.14],[80,-65,6,4],[120,-50,18,9,-.6],[149,-4,4,6,1],[164,6,8,4,-.7],[176,51,8,11],[100,55,9,6],[75,8,4,7,.3],[53,-23,3,10,-.23],[59,-4,2.6,9,-.32],[58,6,3,3,.8],[61,17,3,7,.1],[73,22,4,8,.84],[-2,-21,4,6,.8],[-5,-1,2,2],[3,9,1.4,2.3],[-11,14,1.6,.9],[12,4,2.3,1.8],[17,-28,5,3,.8],[-76,-53,4,6],[21,77,12,3],[-65,79,11,3]])island(...a);
  for(let i=0;i<86;i++){let a=rand()*360-180;island(a,-85-rand()*5,rand()*21,rand()*12)}
  island(3.6,8,1,3,.42);island(8.2,6.3,.7,1.4,-.62);
  island(-12,12,2.8,.85,-.3);island(-17,9,1.4,.72,-.4);
  mask.globalCompositeOperation='destination-out';
  island(-5,-1,3,3.5);
  for(const a of [[-41,40,10,3,.28],[-34,42,5,2,.75],[24,38,3,4.5,.7],[30,43,6,1.5,.7],[121,22,8,3,-.6],[-128,26,6,3,1],[-29,-47,7,6]])island(...a);
  const ranges=[
    [[-81,47],[-62,54],[-42,55],[-28,51],[-17,54],[-12,51],[-3,54],[9,51],[21,55],[33,49],[49,49],[63,42]],
    [[-39,51],[-32,48],[-27,39],[-20,36],[-18,30]],
    [[16,52],[16,46],[12,43],[19,35],[18,32]],
    [[44,43],[39,30],[43,22],[35,10],[36,1],[29,-7],[23,-9],[16,-8]],
    [[-57,16],[-45,11],[-35,0],[-29,-4],[-22,-8]],
    [[-11,-43],[-21,-39],[-34,-34],[-55,-42],[-51,-52]],
    [[69,-24],[83,-19],[97,-23],[108,-13],[108,0],[101,13],[104,23],[119,32],[129,43],[142,40],[156,30]],
    [[-162,43],[-149,49],[-139,38],[-133,18],[-124,13],[-119,24],[-112,22]],
    [[-145,-9],[-127,-10],[-112,-20],[-104,-31]],
    [[123,-6],[133,-15]],[[168,-45],[178,-50],[190,-46]],[[-97,61],[-84,54],[-76,54]]
  ];
  const peaks=[];
  for(const [number,chain] of ranges.entries()){
    ridge.lineWidth=1;ridge.beginPath();ridge.moveTo(...chain[0]);
    for(let j=1;j<chain.length;j++){
      const [a,b]=chain[j-1],[x,y]=chain[j];ridge.lineTo(x,y);
      let count=Math.ceil(Math.hypot(a-x,b-y)/2.7);
      for(let i=0;i<count;i++){
        const t=i/count,lon=lerp(a,x,t),lat=lerp(b,y,t),h=number===0?1.25:number===4?.7:.94;
        peaks.push([lon+rand()*1.9-1,lat+rand()*3-1.5,h*(.69+rand()*.57),number]);
        peaks.push([lon+rand()*5-2.5,lat-2-rand()*2.9,h*(.3+rand()*.36),number]);
      }
    }
    ridge.stroke()
  }
  function stream(w,s){paths.lineWidth=w;paths.stroke(new Path2D(s))}
  stream(.82,'M-8 52 C-16 46 3 47 -5 42 S-2 37 1 34 S-10 30 -4 27 Q1 25 -3 21 L-4 15');
  stream(.54,'M-2.7 23 Q-1 20 2 20 L5 15 M-3 22 Q-8 22 -8 15 M-3 19 L-.6 15');
  stream(.49,'M-28 42 Q-23 47 -18 41 T-8 38 L-2 36 M13 46 Q6 43 9 40 T3 35 L1 34 M-17 34 Q-10 34 -6 30 M16 32 Q8 33 7 29 T-1 25');
  stream(.62,'M35 46 Q32 42 24 38 Q28 33 28 28 Q30 24 25 22 L20 17 M39 16 Q32 11 29 5 T21 -3 L14 -1 M-48 12 Q-44 22 -40 17 T-29 16');
  stream(.62,'M-48 53 Q-54 43 -44 40 T-38 32 L-31 29 L-27 20 M-32 3 Q-22 -3 -19 0 L-6 -5 M-7 -45 Q-15 -55 -27 -48 T-52 -39');
  stream(.65,'M128 42 Q122 35 129 30 T118 21 Q114 15 121 11 T126 -4 M108 20 Q116 12 118 13 M133 16 Q140 25 146 20 L154 24 M100 -21 Q87 -25 86 -17 T92 -2 L89 5');
  stream(.7,'M-146 47 Q-129 53 -131 43 T-128 26 Q-129 19 -122 17 T-107 20 M-127 24 Q-132 31 -139 24 L-145 22 M-126 -11 Q-133 -18 -124 -19 T-118 -23 L-120 -39 M-119 -21 Q-112 -28 -106 -26 L-99 -14');
  // Build continuous coast, valley and ridge distances on the same sphere.
  function distance(seed){
    const d=new Float32Array(N);
    for(let i=0;i<N;i++)d[i]=seed[i]?0:1e5;
    for(let sign of [1,-1]){
      let row=TW*sign;
      for(let j=0;j<TH;j++){
        let y=sign>0?j:TH-1-j;
        for(let k=0;k<TW;k++){
          let i=y*TW+(sign>0?k:TW-1-k);
          if(d[i]===0)continue;
          let z=k?min(d[i],d[i-sign]+1):d[i];
          if(j)z=min(z,d[i-row]+1,d[i-row-sign]+1.41||1e5,d[i-row+sign]+1.41||1e5);
          d[i]=z;
        }
      }
    }
    return d
  }
  const base=new Uint32Array(N),crops=new Uint32Array(N),trees=new Uint8Array(N),wet=new Uint8Array(N);
  const fields=new Float32Array(N),clouds=new Uint8Array(N);
  const grass=[0x154756,0x165955,0x1e6751,0x30794c,0x508e4f,0x75a74e,0x94bd54,0xb6ca5b,0xdad571,0xeee493];
  const dry=[0x513951,0x714656,0x8f5252,0xa25c49,0xbb6d43,0xcb824a,0xe09557,0xe7ad65,0xf1c27c,0xf7d891];
  const sea=[0x122657,0x152e69,0x153d78,0x154b88,0x10588f,0x146b9c,0x117ca3,0x1592ae,0x27b6bb,0x78d6c6,0xb7f0cf];
  function atlas(){
    const world=mask.getImageData(0,0,TW,TH).data,rivers=paths.getImageData(0,0,TW,TH).data,spines=ridge.getImageData(0,0,TW,TH).data;
    const land=new Uint8Array(N),river=new Uint8Array(N),cliffs=new Uint8Array(N),shore=new Uint8Array(N);
    const heights=new Float32Array(N);
    for(let y=0,p=0;y<TH;y++)for(let x=0;x<TW;x++,p++){
      const a=noise(x/43,y/37),b=noise(y/32,80+x/40),c=noise(x/12,y/12),d=noise(43+y/12,17+x/13),e=noise(x/4,y/4),f=noise(y/5,x/4);
      const shiftX=c*4.7+e*2+(rand()-.5)*2,shiftY=d*4.4+f*1.8+(rand()-.5)*2;
      const xx=mod(x+round(shiftX+a*9),TW),yy=min(TH-1,max(0,y+round(shiftY+b*9)));
      land[p]=world[(yy*TW+xx)*4+3]>125;
      const j=p+round(shiftX*.27)+round(shiftY*.25)*TW;
      river[p]=rivers[j*4+3]>90;cliffs[p]=spines[j*4+3]>95;
      heights[p]=a*.88+b*.34+c*.55+d*.28+e*.29+f*.18+(rand()-.5)*.18;
    }
    for(let i=TW;i<N-TW;i++)shore[i]=land[i]!==land[i+1]||land[i]!==land[i-1]||land[i]!==land[i+TW]||land[i]!==land[i-TW];
    const coast=distance(shore),flow=distance(river),chain=distance(cliffs);
    for(let y=0,p=0;y<TH;y++)for(let x=0;x<TW;x++,p++){
      const lat=90-y/K,lon=x/K-180,L=abs(lat),s=coast[p],r=flow[p],m=chain[p],h=heights[p],v=rand();
      const w=noise(x/30+h*.27,y/12+h*.15),rock=sat(1-m/26+h*.13);
      const fc=noise(x/43+lat*.012+h*.6,y/7+2.1*w+.4*h)+.49*noise(x/16,y/4+w)+.3*h;
      clouds[p]=fc<1.04?0:fc<1.22?1:fc<1.43?2:3;
      if(!land[p]){
        const t=7.65-5.05*sat(s/49)+h*1.37+w+v*.17;
        let col=sea[s<.7?10:s<1.8?9:s<3?8:min(8,max(0,floor(t)))];
        if(s<1&&land[p+TW]&&v>.45)col=0xd2f4c6;
        if(w>.15&&v>.978&&s<22)col=tint(col,25);
        if(L>75+h*4)col=blend(col,0xa4d7eb,.31);
        base[p]=col;wet[p]=1;continue
      }
      const frost=sat((L-54+5*h+rock*3)/22);
      const arid=sat(1.4-Math.hypot((lon+47)/22,(lat-8)/28)+h*.32)+sat(1.1-Math.hypot((lon-98)/29,(lat+16)/27)+.24*h)+sat(1.15-Math.hypot((lon+150)/23,(lat-20)/17)+h*.26);
      const grassland=sat(1-r/21),hill=rock*sat(r/9);
      let intensity=5.25+2.35*h+w*.59-hill*3.8+grassland*1.7+(s<7?.9:0)-frost*1.6;
      const band=min(9,max(0,floor(intensity+.1*v)));
      let col=blend(grass[band],dry[band],sat(arid));
      let shadow=(heights[p-TW-1]||0)-(heights[p+TW+1]||0);
      if(hill>.39)col=blend(col,shadow<0?0x6c6b68:0x383858,(hill-.39)*1.16);
      if(s<2.4)col=s<.7?(land[p-TW]?0xc88b53:0xffedab):s<1.32?0xf7d778:0xc9c460;
      if(s<1&&land[p-TW]&&land[p-TW*2])col=arid>.3?0x904a4b:0xb67b50;
      if(frost>.46)col=blend(col,frost>.75?0xfff4dc:0x95afc9,sat((frost-.33)*1.48));
      if(s>=2.4&&r>2.1&&frost<.6&&arid<.6&&intensity<5.5&&v<.29)trees[p]=1;
      if(r<=.1){col=river[p-TW]?0x127ba9:0x26bace;wet[p]=2}
      else if(r<1.41)col=river[p+TW]?0x397253:0xd5d974;
      if(r>.51&&s>1.4&&m>8&&L<58){
        const lane=floor((x+y*.5)/5)*3,lane2=floor((y-x*.46)/4);
        const patch=noiseGrid[((lane2&255)<<8)+(lane&255)];
        let farm=patch<-.55?0x88ac48:patch<-.14?0xb5bd49:patch<.28?0xd2bf53:patch<.66?0xedc760:0xf1db7a;
        crops[p]=tint(farm,round(w*9+v*6));
        const main=lon>-21&&lon<16&&lat>15&&lat<47;
        fields[p]=(main?1.15:.99)-min(r/22,(s+2)/17)-abs(h)*.21+.22*patch-arid*.33;

      }else fields[p]=-1;
      base[p]=col
    }
    for(let y=3;y<TH-1;y++)for(let x=2;x<TW-2;x++){
      const p=y*TW+x;if(!trees[p]||rand()>.38||wet[p]||wet[p-TW])continue;
      let c=rand()<.52?0x0c4948:0x164e46;
      base[p]=blend(base[p],c,.72);base[p+1]=blend(base[p+1],c,.78);
      base[p-TW]=blend(base[p-TW],0x539552,.76);
      if(!wet[p-1])base[p-1]=blend(base[p-1],0x255d45,.6);
    }
  }
  atlas();

  const rocks=[];
  function mountain(size,type){
    const w=2*size+5,h=size+3,g=surface(w,h),c=size+2,mass=g.createImageData(w,h);
    const palettes=[
      [0x302e52,0x4a4261,0x67596b,0xb17864,0xe0a578,0x8595bb,0xc5cce2,0xffe9c1,0xfffce7],
      [0x23384c,0x374e50,0x536858,0x928963,0xc6aa70,0xa5a1a2,0xe9cf9f,0xf6d593,0xffe8af],
      [0x63334b,0x804049,0xa75547,0xd47a4a,0xe89654,0xeab873,0xf5c679,0xffdb96,0xffecbc]
    ];
    const palette=palettes[type],seed=rand()*89,bend=rand()*.44-.19;
    for(let y=0;y<h;y++)for(let x=0;x<w;x++){
      const dy=y/size,slant=dy*(.95+rand()*.12),a=(x-c)/size-bend*dy;
      const value=noise(x/4.2+seed,y/5.5),zig=value*.09+(rand()-.5)*.052;
      if(abs(a)>slant+zig+.03||dy>1-.18*abs(a)+.1*value+.13*rand())continue;
      const cornice=a+dy*.11+zig,bright=cornice<0;
      const spur=sin(17*(a+.62*dy)+value*2.1)+.47*sin(32*(a+.4*dy)+value);
      const icy=(type===0?.36:type===1?.04:-.2)+.19*value+.09*spur;
      let l=bright?spur>-.3?4:3:spur>1.02?2:spur<-.62?0:1;
      if(dy<icy||(bright&&dy<.55&&spur>1&&type===0))l=bright?spur>.86?8:7:spur<0?5:6;
      if(abs(a)>.81*slant&&bright)l=dy<icy?8:4;
      if(dy<.085)l=type===0?8:5;
      if(dy>.76+rand()*.23)l=bright?2:0;
      let p=(y*w+x)*4,col=palette[l];mass.data[p]=col>>16;mass.data[p+1]=(col>>8)&255;mass.data[p+2]=col&255;mass.data[p+3]=255*sat((1.08-dy)*7);
    }
    g.putImageData(mass,0,0);return g.canvas
  }
  for(let i=0;i<24;i++)rocks.push(mountain(19,i%3));

  function bank(a,b){
    for(let radius=0;radius<20;radius++)for(let i=0;i<=radius*6;i++){
      const lon=a+cos(i*2.4)*radius/K,lat=b+sin(i*2.4)*radius/K;
      if(!wet[idx(lon,lat)])return [lon,lat];
    }
    return [a,b]
  }
  const chart=[
    [-16,39,0],[-7,43,0],[-1,35,1],[-7,30,0],[-1,21,1],[8,30,0],[-12,24,-1],
    [6,20,-1],[-24,24,0],[-30,13,0],[-20,3,-1],[-10,-2,0],
    [3,-3,-1],[17,-1,0],[25,12,0],[18,22,0],[27,30,1],[30,40,0],
    [39,19,0],[48,10,-1],[57,4,-1],[45,-12,0],[34,-25,-1],
    [-43,19,0],[-45,35,0],[-53,14,-1],[-34,-38,0],[-52,-45,0],[-24,-41,0],
    [81,-26,0],[88,-12,0],[105,13,0],[117,19,1],[122,11,0],[129,28,0],[143,22,0],[131,-4,-1],[90,22,-1],
    [-133,46,0],[-126,26,1],[-140,26,0],[-129,18,0],[-111,19,0],[-123,-20,0],[-107,-24,0],[-146,-18,-1],[-75,46,-1],[-67,29,0]
  ];

  function sprite(map){
    const g=surface(map[0].length,map.length);
    const colors={x:'#241933',s:'#5e3548',a:'#933745',b:'#db4d36',o:'#fa944a',p:'#ffcf77',w:'#fff0bd',v:'#bb7961',d:'#46314b',y:'#fff7ca',t:'#167282',c:'#5bb7ad'};
    map.forEach((line,y)=>[...line].forEach((a,x)=>{if(colors[a]){g.fillStyle=colors[a];g.fillRect(x,y,1,1)}}));
    return g.canvas
  }
  const signs=[
    sprite(['..x..','.xox.','xobax','.wyv.','.sdx.']),
    sprite(['...x...','..xox..','..obax.','.xppvx.','xoxwyox','pydwpvx','xsxxdsx']),
  ];

  const g=surface(TW,TH), data=g.createImageData(TW,TH);
  for(let p=0;p<N;p++){
    let c=fields[p]>.85?blend(base[p],crops[p],.72):base[p];
    if(clouds[p])c=blend(c,0xfff6df,clouds[p]*(wet[p]===1?.24:.11));
    data.data.set([...rgb(c),255],4*p);
  }
  g.putImageData(data,0,0); g.imageSmoothingEnabled=false;
  // Compensate for the equirectangular projection at higher latitudes.
  function mark(lon,lat,w,h,pic,offset){
    const stretch=1/max(.4,cos(lat*rad));
    g.save();g.translate((180+lon)*K,(90-lat)*K);
    g.scale(stretch,1);g.rotate(.26);
    g.drawImage(pic,-w/2,-h+offset,w,h);g.restore();
  }
  for(const [x,y,h,n] of peaks.sort((a,b)=>b[1]-a[1])){
    if(wet[idx(x,y)]===1)continue;
    const type=n===4?2:abs(y)>39&&h>.68||h>1.1?0:1;
    const size=round(h*(12+rand()*5));
    mark(x,y,2*size,size,rocks[floor(rand()*8)*3+type],0)
  }
  for(const [x,y,level] of chart){
    if(level<0)continue;
    const [u,v]=bank(x,y),i=(180+u)*K,j=(90-v)*K;
    glow(g,i,j,12,'#fff6a16f','#f8963940');
    const img=signs[level];
    mark(u,v,img.width+2,img.height+2,img,1);
    for(let k=0;k<13;k++){
      const a=rand()*TAU,d=2+rand()*9,xx=i+cos(a)*d,yy=j+sin(a)*d*.68;
      if(!wet[floor(yy)*TW+floor(xx)]){
        g.fillStyle=rand()>.3?'#ffee95':'#ff9a2d';
        g.fillRect(round(xx),round(yy),1,1)
      }
    }
  }
  // A second, georeferenced map stores windows, trade routes and the front
  // of the invasion. The sphere samples it with the same longitude as terrain.
  const sites=chart.map(([x,y,k])=>[...bank(x,y),k]);
  const lights=surface(TW,TH), maskData=lights.createImageData(TW,TH);
  const gold=new Float32Array(N),roads=new Float32Array(N);
  function town(cx,cy,r,strength){
    for(let y=-r;y<=r;y++)for(let x=-r;x<=r;x++){
      const i=round(cx+x)+round(cy+y)*TW,d=(x*x+y*y)/(r*r);
      if(d>1||wet[i])continue;
      const z=exp(-5*d),block=(x%3===0||y%4===0)?.4:1;
      gold[i]=max(gold[i],strength*(.41*z+block*(rand()<.12+z*.51?.4+rand()*.7:.02)));
    }
  }
  for(const [a,b,k] of sites){
    const cx=(a+180)*K,cy=(90-b)*K;
    town(cx,cy,[5,10,17][k+1],.85+.18*k);
    for(let j=0;j<8+k*3;j++)town(cx+rand()*52-26,cy+rand()*46-23,1+floor(rand()*3),.78);
    const neighbors=sites.filter(s=>s[0]>a).map(([lon,lat])=>[lon-a,b-lat])
      .sort(([x,y],[u,v])=>x*x+y*y-u*u-v*v);
    for(const [dx,dy] of neighbors.slice(0,3)){
      if(dx*dx+dy*dy>850)continue;
      const m=Math.hypot(dx,dy)*K;
      for(let j=0;j<m;j+=.5){
        const u=j/m,bend=sin(PI*u)*6*sin(6*u+a);
        const x=cx+dx*K*u+bend,y=cy+dy*K*u+bend*.7;
        const i=round(x)+round(y)*TW;
        if(wet[i]===1)continue;
        roads[i]=.27+.24*rand();
        if(rand()<.025)town(x,y,2,.72);
      }
    }
  }
  for(let i=0;i<N;i++){
    const x=i%TW,y=floor(i/TW),p=i*4;
    if(fields[i]>.61 && rand()<.1)gold[i]=max(gold[i],.25+.58*rand());
    maskData.data[p]=round(sat(gold[i])*255);
    maskData.data[p+1]=round(sat(roads[i])*255);
    maskData.data[p+2]=wet[i]===1?0:round(5+246*sat(.5+.34*noise(x/65,y/60)+.18*noise(x/17,y/26)+.07*noise(x/5,y/5)));
    maskData.data[p+3]=255;
  }
  lights.putImageData(maskData,0,0);
  return {terrain:g.canvas,lights:lights.canvas,sites};
};
