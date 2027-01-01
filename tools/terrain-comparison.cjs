'use strict';
// Stack two unscaled crops around the same projected site. The earlier
// build centred its sphere at (960,540); the register now shifts it east.
const {createCanvas,loadImage}=require('@napi-rs/canvas');
const fs=require('node:fs'),path=require('node:path');
process.chdir(path.resolve(__dirname,'..'));
async function run(){
  const before=process.argv[2] || 'out/before-jiuzhou-20261231/dist/Basin.png';
  const [old,current]=await Promise.all([loadImage(before),loadImage('dist/Basin.png')]);
  if([old,current].some(a=>a.width!==1920 || a.height!==1080))throw Error('Two 1080p captures required');
  const w=976,h=420;
  const page=createCanvas(w+64,1102),g=page.getContext('2d');
  g.fillStyle='#091421';g.fillRect(0,0,page.width,page.height);
  g.textBaseline='middle';
  const gold='#f1cf92',paper='#f5e7c7',faint='#c4bbab';
  const text=(s,x,y,size,col,font='STKaiti',align='left')=>{
    g.textAlign=align;g.font=size+'px '+font;g.fillStyle=col;g.fillText(s,x,y)
  };
  text('青川盆地',32,52,51,gold,'STXingkai');
  text('第四纪元  ·  二百年',273,55,24,paper);
  text('同一落点  ·  海拔 147 米',w+31,55,23,gold,'STKaiti','right');
  g.fillStyle='#806748';g.fillRect(32,92,w,1);
  const panel=(picture,x,y,at,caption,detail)=>{
    text(caption,32,at-29,27,paper,'STZhongsong');
    text(detail,w+32,at-30,21,faint,'STKaiti','right');
    g.drawImage(picture,x-574,y-231,w,h,32,at,w,h);
    g.strokeStyle='#b8955f99';g.strokeRect(31.5,at-.5,w+1,h+1);
  };
  panel(old,960,540,151,'原有地形','放大全球底图');
  panel(current,1219,500,632,'分级地形','按当前视野生成近景');
  text('同一坐标  ·  同一倍率  ·  1920 × 1080 实机原尺寸截取',32,1077,20,faint);
  text('天命靡常',w+32,1077,21,gold,'STKaiti','right');
  fs.writeFileSync('dist/TerrainComparison.png',page.toBuffer('image/png'));
}
run().catch(e=>{console.error(e);process.exitCode=1})
