'use strict';
// Six real program frames at identical coordinates. Read numbers from the
// simulation executable as part of the same run, never from a stored example.
const {execFileSync}=require('node:child_process');
const {createCanvas,ImageData}=require('@napi-rs/canvas');
const fs=require('node:fs'),path=require('node:path');
process.chdir(path.resolve(__dirname,'..'));
const bin='out/build/Release/';
const options={windowsHide:true,maxBuffer:32*1024*1024};
const rows=execFileSync(bin+'title_geography.exe',['--history'],options).toString().trim().split(/\r?\n/).slice(1)
    .map(row=>row.trim().split(/\s+/)).filter(row=>row[0]==='row4'||(row[0]==='base'&&row[5]==='1')).sort((a,b)=>+a[4]-b[4]);
if(rows.length!==3||!rows.every(r=>r[1]===rows[0][1]&&r[2]===rows[0][2]))throw Error('Missing climate comparison');
const page=createCanvas(1920,1152),g=page.getContext('2d');
const plate=createCanvas(1920,1080),pixels=plate.getContext('2d');
const gold='#efd093',paper='#f1e7d0',faint='#c2b9a3';
const fill=(x,y,w,h,c)=>{g.fillStyle=c;g.fillRect(x,y,w,h)};
const txt=(s,x,y,size,ink=paper,font='STKaiti',align='left')=>{
    g.textBaseline='middle';g.fillStyle=ink;g.font=size+'px '+font;g.textAlign=align;g.fillText(s,x,y)
};
function shot(year,climate){
    const frame=execFileSync(bin+'title_review.exe',['--still','6','realms','1920','1080','53',
        '4',String(climate-1),'align','81','east','410','north','212','year',String(year)],options);
    if(frame.length!==1920*1080*4)throw Error('unexpected frame size');
    const image=new ImageData(new Uint8ClampedArray(frame),1920,1080);
    pixels.putImageData(image,0,0);
    return plate
}
fill(0,0,page.width,page.height,'#08111b');
txt('山河',44,66,76,gold,'STXingkai');
fill(227,37,1,61,'#a98250');
txt('同一片大陆的两百年',265,69,42,paper,'STZhongsong');
txt('第四纪元    ·    种子  '+rows[0][1]+'    ·    海洋占比  '+rows[0][2]+'%',1852,70,29,faint,'STKaiti','right');
fill(49,127,1822,1,'#5f4e39');
for(const [s,x] of [['气候',50],['纪元初',175],['二百年',860],['二百年全球统计',1555]])txt(s,x,168,29,gold);
const labels=['寒冷','温和','炎热'];
for(const row of rows){
    const k=+row[4],y=205+289*k;
    txt(labels[k],45,y+130,38,paper,'STZhongsong');
    for(let slot=0;slot<2;slot++){
        const x=175+685*slot;
        g.drawImage(shot(slot?200:0,k),198,224,1524,598,x,y,668,262);
        g.strokeStyle='#ad906755';g.strokeRect(x+.5,y+.5,667,261)
    }
    const list=[['人口',(+row[9]/10000).toFixed(1)+' 万'],['聚落',row[7]+' 处'],['文明区',row[12]+' 个']];
    list.forEach(([s,n],index)=>{
        txt(s,1558,y+57+index*73,27,faint);
        txt(n,1852,y+57+index*73,34,index?paper:gold,'STKaiti','right')
    });
}
fill(49,1077,1822,1,'#5f4e39');
txt('只改变全球气候。屋舍表示有人定居，淡线表示已经通商，亮线表示长期往来。',49,1113,25,faint);
txt('天命靡常  ·  开局原型',1852,1113,24,gold,'STKaiti','right');
fs.mkdirSync('dist',{recursive:true});
fs.writeFileSync('dist/ClimateComparison.png',page.toBuffer('image/png'));
console.log('ClimateComparison.png',rows.map(row=>[row[4],row[9],row[7],row[12]]))

