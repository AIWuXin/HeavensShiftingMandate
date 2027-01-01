'use strict';
// Reprocess only the quiet opening of the existing score. The battle stem
// cannot leak into orbit even if the player leaves the settings open for hours.
const fs=require('node:fs'),path=require('node:path');
const assets=path.resolve(__dirname,'../assets');
const pcm=fs.readFileSync(path.join(assets,'cycle.pcm'));
const src=new Int16Array(pcm.buffer,pcm.byteOffset,pcm.byteLength/2);
const rate=44100,n=16*rate;
const wrap=i=>(i+n)%n;
const out=new Int16Array(n*2);
for(let ch=0;ch<2;ch++){
  const dry=new Float32Array(n),wet=new Float32Array(n);
  for(let i=0;i<n;i++){
    const k=Math.min(1,i/(4*rate)),a=k*Math.PI*.5;
    dry[i]=src[2*i+ch]*Math.sin(a)+src[2*(i+n)+ch]*Math.cos(a)
  }
  // Diffuse the tail through unequal stereo delays. Prime the filters from
  // the preceding period so the ends are two adjacent samples of the loop.
  for(const ms of [81,113,151,192,271,353]){
    const delay=Math.round((ms+ch*7.3)*rate/1000);
    const tail=new Float32Array(delay);
    let j=0,filter=0;
    for(let i=-n;i<n;i++){
      const e=tail[j];filter+=.14*(e-filter);
      tail[j]=dry[wrap(i)]+filter*.74;
      if(i>=0)wet[i]+=filter*.175;
      if(++j===delay)j=0
    }
  }
  let lo=0;
  for(let i=-1500;i<n;i++){
    const k=wrap(i);
    lo+=.21*(dry[k]*.62+wet[k]-lo);
    if(i>=0)out[2*i+ch]=Math.round(Math.max(-32767,Math.min(32767,lo)))
  }
}
fs.writeFileSync(path.join(assets,'orbit.pcm'),Buffer.from(out.buffer))

