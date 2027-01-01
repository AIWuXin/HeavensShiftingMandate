'use strict';
// Authoring tool only. All artwork used by the game is embedded at build time.
const {createCanvas}=require('@napi-rs/canvas');
const fs=require('node:fs'),path=require('node:path');
const {sky,hills,glow}=require('./landscape.cjs');
const {max,round,PI}=Math;
const assets=path.join(__dirname,'..','assets'), items=[];
const add=(name,c)=>items.push({name,c,w:c.width,h:c.height});
function art(name,w,h,f){
  const c=createCanvas(w,h),g=c.getContext('2d');
  g.translate(w*.5,h*.5);f(g,w,h);add(name,c);return c;
}
function pathLine(g,pts,color='#efd399',width=1,fill=false){
  g.beginPath();pts.forEach(([x,y],i)=>i?g.lineTo(x,y):g.moveTo(x,y));
  g.lineWidth=width;g.strokeStyle=g.fillStyle=color;
  if(fill){g.closePath();g.fill()}else g.stroke()
}
function d(g,x,y,r,c='#f6d6a6'){pathLine(g,[[x-r,y],[x,y-r],[x+r,y],[x,y+r]],c,1,true)}
function arc(g,r,color,line=1,a=0,b=2*PI,ry=r,tilt=0){
  g.beginPath();g.ellipse(0,0,r,ry,tilt,a,b);g.strokeStyle=color;g.lineWidth=line;g.stroke()
}
function text(g,style,txt,y,color,gap=0,x=0){
  g.fillStyle=color;g.font=style;g.textAlign='center';g.textBaseline='alphabetic';
  const widths=[...txt].map(t=>g.measureText(t).width);
  let u=x-(widths.reduce((a,b)=>a+b,0)+gap*(widths.length-1))/2;
  [...txt].forEach((t,i)=>{g.fillText(t,u+widths[i]/2,y);u+=widths[i]+gap})
}
function gradient(g,x,y,a,b,stops){
  let v=g.createLinearGradient(x,y,a,b);stops.forEach(c=>v.addColorStop(...c));return v
}
let seed=438;
function rnd(){seed=(Math.imul(seed,1664525)+1013904223)>>>0;return seed/4294967296}
const light='#fff1c6',dim='#b39666';
function seal(g,x,y,sz){
  g.save(); g.translate(x,y);g.scale(sz/52,sz/52);
  g.fillStyle='#bd412a'; g.fillRect(-25,-25,50,50);
  g.strokeStyle='#f08456';g.lineWidth=2;g.strokeRect(-22,-22,44,44);
  for(let i=0;i<240;i++){
    g.fillStyle=rnd()<.55?'#78251d85':'#ffd5994b';g.fillRect((rnd()-.5)*52,(rnd()-.5)*52,rnd()*2,rnd()*2)
  }
  const o='#ffd49c';
  arc(g,15,o,2.4,.15,PI-.15);arc(g,15,o,2.4,PI+.15,2*PI-.15);
  pathLine(g,[[-19,0],[-9,0],[0,-9],[9,0],[19,0]],o,2.5);
  pathLine(g,[[-8,6],[8,6]],o,2.5);pathLine(g,[[0,-9],[0,15]],o,2.5);
  g.restore()
}
function disk(g,r){
  const a=gradient(g,-r*.45,-r*.63,r*.2,r*.83,[[0,'#fff6cd'],[.45,'#ffcd6a'],[1,'#bf7148']]);
  arc(g,r,a,r*.046,.1,PI*2-.08);arc(g,r*1.08,'#f4ba737d',r*.011);
  const pts=[[-1.3,.36],[-.47,.05],[-.14,-.75],[0,-1.45],[.14,-.75],[.47,.05],[1.3,.36],[.34,.22],[0,-.22],[-.34,.22]];
  pathLine(g,pts.map(([x,y])=>[r*x,r*y]),a,1,true);
  for(let k=0;k<3;k++)pathLine(g,[[-r*(.67-.14*k),r*(.46+.17*k)],[r*(.67-.14*k),r*(.46+.17*k)]],a,r*.045);
  d(g,0,.17*r,.1*r)
}
function icon(){
  const icons=[];
  for(let dim of [16,32,48,64,128,256]){
    let s=createCanvas(dim,dim),g=s.getContext('2d');
    g.translate(dim/2,dim/2);g.scale(dim/256,dim/256);
    g.beginPath();g.arc(0,0,123,0,PI*2);g.fillStyle='#0a1125';g.fill();
    glow(g,-45,-34,135,'#e25e2bb0'); disk(g,86);
    icons.push(s.toBuffer('image/png'))
  }
  let off=6+16*icons.length,b=Buffer.alloc(off);
  b.writeUInt16LE(1,2);b.writeUInt16LE(icons.length,4);
  icons.forEach((icon,i)=>{
    const j=6+16*i;b[j]=b[j+1]=[16,32,48,64,128,0][i];
    b.writeUInt16LE(1,j+4);b.writeUInt16LE(32,j+6);b.writeUInt32LE(icon.length,j+8);b.writeUInt32LE(off,j+12);off+=icon.length
  });
  fs.writeFileSync(path.join(assets,'mandate.ico'),Buffer.concat([b,...icons]))
}
icon();
add('Sky',sky());add('Hills',hills());
const rings=require('./rings.cjs')();
add('Back',rings.back);add('Front',rings.front);
art('Sphere',448,448,()=>{});
art('TorchWash',384,384,g=>{
  const c=g.createRadialGradient(0,0,0,0,0,192);
  [[0,'#ff972aff'],[.25,'#ff8926d7'],[.6,'#ff651d66'],[1,'#ff581600']].forEach(s=>c.addColorStop(...s));
  g.fillStyle=c;g.fillRect(-192,-192,384,384)
});
art('Halo',1000,1000,g=>{
  const grad=g.createRadialGradient(0,0,378,0,0,500);
  [[0,'#e8fffa'],[.016,'#93e8ffce'],[.043,'#57c4ff73'],[.12,'#49bcff35'],[.4,'#548bfb0a'],[1,'#3760e600']].forEach(a=>grad.addColorStop(...a));
  g.fillStyle=grad;g.fillRect(-500,-500,1000,1000)
});
art('Eclipse',850,850,g=>{
  const halo=g.createRadialGradient(0,0,281,0,0,421);
  [[0,'#fff6bf'],[.021,'#f6bc64'],[.05,'#e5813d98'],[.15,'#d577332e'],[.5,'#991d090d'],[1,'#92401b00']].forEach(a=>halo.addColorStop(...a));
  g.fillStyle=halo;g.fillRect(-425,-425,850,850);
  g.beginPath();g.arc(0,0,282,0,2*PI);g.fillStyle='#040711';g.fill();
  arc(g,282,'#fff7db',2.3);
  arc(g,304,'#eec78d42',1);arc(g,342,'#dcb77128',1);
  for(let i=0;i<160;i++){
    g.rotate(PI/80);pathLine(g,[[0,-306],[0,i%10===0?-322:-311]],'#ffcd8169',1.3);
  }
});
art('Meridian',448,448,g=>{
  const c='#c3eee9';
  arc(g,143,c,4.4,.03,PI-.03);
  arc(g,143,c,4.4,PI+.03,2*PI-.03);
  arc(g,143,'#91cbce',2.6,0,2*PI,69,1.571);
  arc(g,182,'#fff2d9',4,0,2*PI,41,-.35);
  pathLine(g,[[0,-193],[0,194]],'#fff2d9',3.7);
  d(g,0,-143,12,'#fff8ec');d(g,0,143,12,'#fff8ec');
  for(let i=-2;i<=2;i++)if(i)pathLine(g,[[-9,i*81],[9,i*81]],'#dfebed',2);
  pathLine(g,[[-91,52],[-43,-61],[0,18],[43,-61],[91,52],[69,52],[42,-11],[0,69],[-42,-11],[-69,52]],'#effffd',1,true);
});
art('Brand',730,150,g=>{
  text(g,'63px "Palatino Linotype"','MERIDIAN',-7,'#ebf3f0',15);
  text(g,'bold 25px "Palatino Linotype"','E N G I N E',47,'#9ed3d4',5);
  for(let s of [-1,1])pathLine(g,[[s*127,38],[s*194,38]],'#93bcba',1.2)
});
art('GoldGlow',256,256,g=>{glow(g,0,0,128,'#ffa54c30');glow(g,0,0,62,'#ffbb5338');glow(g,0,0,23,'#fff8bfa5')});
art('IceGlow',256,256,g=>{glow(g,0,0,128,'#5cc1f51e');glow(g,0,0,62,'#9af8ff42');glow(g,0,0,18,'#c2eeff92')});
art('Star',72,72,g=>{
  glow(g,0,0,36,'#ffdfa041');glow(g,0,0,13,'#ffe2a081');
  pathLine(g,[[-27,0],[-3,-2],[0,-35],[3,-2],[27,0],[3,2],[0,35],[-3,2]],'#fff9d9',1,true)
});
art('Black',2,2,g=>{g.fillStyle='#02040a';g.fillRect(-1,-1,2,2)});
art('Spark',5,5,g=>d(g,0,0,2.5));
art('Shade',640,440,g=>{
  g.fillStyle=gradient(g,-320,0,320,0,[[0,'#0407166c'],[.3,'#0407169e'],[.7,'#05071b54'],[1,'#080d2200']]);g.fillRect(-320,-220,640,440)
});
art('Compass',680,680,g=>{
  for(let r of [210,217,251,290])arc(g,r,'#b488538c',1.2);
  for(let i=0;i<96;i++){
    g.rotate(PI/48);pathLine(g,[[0,-220],[0,i%8?-226:-245]],'#e7bd7969');
    if(!(i%12))d(g,0,-251,7,'#dfac5b')
  }
  arc(g,290,'#d19d5c82',1.8,0,2*PI,82,-.3);
  arc(g,290,'#d19d5c82',1.8,0,2*PI,82,.3);
});
art('Title',1020,302,g=>{
  const gold=gradient(g,0,-117,12,111,[[0,'#fff5cb'],[.19,'#fffadc'],[.52,'#ffe8ad'],[.77,'#efbd70'],[1,'#ce904c']]);
  // A four-character brush inscription. Each character has its own baseline.
  const glyphs=[['天',-347,50,258,-.066],['命',-127,72,245,.04],['靡',99,66,232,-.052],['常',316,59,232,.025]];
  for(const [glyph,x,y,size,a] of glyphs){
    g.save();g.translate(x,y);g.rotate(a);g.scale(.97,1.04);g.font=size+'px STXingkai';g.textAlign='center';
    g.fillStyle=gold;g.fillText(glyph,0,0);g.restore()
  }
  g.globalCompositeOperation='source-atop';
  g.fillStyle=gold;g.fillRect(-510,-151,1020,302);
  for(let i=0;i<17500;i++){
    let x=rnd()*970-485,y=rnd()*270-135;
    g.fillStyle=rnd()>.46?'#98531b42':'#fffdd7a8';g.fillRect(x,y,rnd()*3+1,rnd()*2)
  }
  g.globalCompositeOperation='destination-out';
  for(let i=0;i<1480;i++){
    const x=rnd()*910-464,y=rnd()*240-120;
    lineScratch(g,x,y,rnd(),rnd())
  }
  function lineScratch(g,x,y,a,b){pathLine(g,[[x,y],[x+1+7*a,y-1-b*4]],'#000000a3',.45+a*.8)}
  g.globalCompositeOperation='source-over';
  seal(g,458,47,51)
});
art('Latin',840,72,g=>{
  text(g,'bold 32px Garamond','HEAVEN’S SHIFTING MANDATE',10,'#efcc8e',4.3);
  for(let s of [-1,1]){pathLine(g,[[s*342,0],[s*400,0]],'#d2a467',1.8); d(g,331*s,0,5)}
});
art('Adage',990,105,g=>{
  text(g,'49px STKaiti','天行有常',17,'#ffecc2',8,-136); d(g,0,0,6);text(g,'49px STKaiti','天命靡常',17,'#ffecc2',8,136)
});
art('Choice',660,110,g=>{
  g.scale(1,.25);glow(g,0,0,238,'#efaa5026');g.scale(1,4);
  const fading=gradient(g,-325,0,325,0,[[0,'#cea66700'],[.3,'#cf9d5baf'],[.5,'#ffdb91'],[.7,'#c09252af'],[1,'#cea66700']]);
  for(let s of [-1,1]){
    pathLine(g,[[s*139,0],[s*305,0]],fading,1.5);
    pathLine(g,[[s*145,0],[s*165,8],[s*183,0],[s*165,-8],[s*145,0]],'#ffe3a9',1.5);
    d(g,s*165,0,4.8);d(g,s*131,0,2.8)
  }
});
art('Arrow',46,46,g=>{pathLine(g,[[-7,-12],[6,0],[-7,12]],light,2.5)});
art('Less',46,46,g=>{pathLine(g,[[7,-12],[-6,0],[7,12]],light,2.5)});
art('Board',768,724,g=>{
  const fade=gradient(g,-200,-320,300,340,[[0,'#171c31fa'],[.6,'#0b1425fc'],[1,'#201d2afa']]);
  g.fillStyle=fade;g.fillRect(-379,-353,758,706);
  g.strokeStyle='#cdab70';g.lineWidth=1.5;g.strokeRect(-378,-352,756,704);
  g.strokeStyle='#796040';g.strokeRect(-369,-343,738,686);
  for(let i of [-1,1])for(let j of [-1,1]){
    g.save();g.scale(i,j);d(g,369,343,7,'#e7bc72');
    pathLine(g,[[369,274],[352,305],[352,326],[333,326],[288,343]],'#d1ae6e',2);
    g.restore()
  }
  for(let s of [-1,1])pathLine(g,[[s*24,-197],[s*260,-197]],dim);
  d(g,0,-197,7)
});
function label(id,txt,w,size,gap=5,col=light,font='STZhongsong'){
  art(id,w,round(size*1.66),g=>text(g,size+'px '+font,txt,size*.34,col,gap))
}
for(const [id,s] of [['Start','开始游戏'],['Prefs','游戏设置'],['Replay','重播片头'],['Quit','退出游戏'],['Done','返 回'],['Yes','确认退出'],['No','取 消']]){
  label(id,s,330,52,10,'#d8cfc0');label(id+'Hi',s,330,52,10,'#ffdf90');
}
for(const [id,s] of [['Display','显示模式'],['Sound','音效音量'],['Motion','画卷运镜'],['Opening','启动片头'],['Window','窗口'],['Full','全屏'],['On','开启'],['Off','关闭']])label(id,s,224,35,5);
for(let k=0;k<=10;k++)label('Volume'+k,k*10+'%',180,34,1);
label('Options','游戏设置',440,56,13);
label('Leave','退出游戏',440,56,13);
label('Question','确定要退出《天命靡常》吗？',636,36,3);
label('Skip','跳过片头',195,29,4,'#d7c7b3');
label('Version','v0.1.0',140,25,2,'#b1b0bb','Palatino Linotype');
art('Escape',84,48,g=>{g.strokeStyle='#bcc4d3a9';g.lineWidth=1.7;g.strokeRect(-38,-20,76,40);text(g,'bold 24px Garamond','ESC',7,'#e3dbcb',1)});
label('Hint','↑ ↓  选择       回车  确认',540,27,2,'#dcd6ca','STZhongsong');
label('Last','← →  调整        Esc  返回',534,27,2,'#dcd6ca','STZhongsong');

// Fixed-size lettering and fine ornament are filtered once per window size.
const lettering=['Brand', ...items.slice(items.findIndex(item=>item.name==='Compass')).map(it=>it.name)];
require('./epoch.cjs')({art,add,text,glow,pathLine,d,arc,gradient,lettering});
require('./cartography.cjs')({add});
require('./ages.cjs')({assets,art,text,pathLine,d,arc,gradient,seal,lettering,label});
require('./heavens.cjs')({art,text,pathLine,d,arc,gradient,seal,lettering,label});
const regionSets=require('./realms.cjs')({art,add,text,pathLine,d,gradient,lettering,label});
Object.assign(regionSets,require('./selection.cjs')({art,text,pathLine,d,arc,gradient,lettering,label}));
Object.assign(regionSets,require('./fieldbook.cjs')({art,text,pathLine,d,arc,gradient,lettering,label}));
const {terrain,lights,sites}=require('./geography.cjs')();
const sheet=createCanvas(4096,8192),out=sheet.getContext('2d');
let x=0,y=0,h=0;
const fields=['// Generated with tools/bake.cjs','#pragma once','#include <meridian/pixels.hpp>','namespace art {'];
for(const {name,c,w,h:dy} of items.sort((a,b)=>b.h-a.h)){
  if(x+w>sheet.width){x=0;y+=h+2;h=0}
  if(y+dy>sheet.height)throw Error('texture sheet overflow '+name);
  out.drawImage(c,x,y);
  fields.push('inline constexpr meridian::pixels::Rect '+name+'{'+[x,y,w,dy]+'};');
  h=max(h,dy);x+=w+2;
}
for(const [name,list] of Object.entries(regionSets))fields.push('inline constexpr meridian::pixels::Rect '+name+'[]{'+list.join(',')+'};');
fields.push('inline constexpr meridian::pixels::Rect Lettering[]{'+lettering.join(',')+'};');
fields.push('struct Site {double lon,lat; int rank;};','inline constexpr Site Sites[]{'+sites.map(p=>'{'+p.join(',')+'}').join(',')+'};');
const packed=createCanvas(4096,y+h);packed.getContext('2d').drawImage(sheet,0,0);
fs.writeFileSync(path.join(assets,'art.png'),packed.toBuffer('image/png'));
fs.writeFileSync(path.join(assets,'art.hpp'),fields.join('\n')+'\n}\n');
fs.writeFileSync(path.join(assets,'surface.png'),terrain.toBuffer('image/png'));
fs.writeFileSync(path.join(assets,'settlements.png'),lights.toBuffer('image/png'));
console.log(items.length+' sprites. Atlas height '+packed.height)

