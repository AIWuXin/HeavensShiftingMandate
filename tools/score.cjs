'use strict';
// Master is the first menu's stereo 44.1 kHz s16le loop, BEFORE the level ride.
// Keep both channels phase-locked. Never apply the ride to the mixed export.
const fs=require('node:fs'),path=require('node:path');
const master=process.argv[2];
if(!master)throw Error('Expected the original 72 second music-only PCM.');
const pcm=fs.readFileSync(master);
const rate=44100;
if(pcm.length!==72*rate*4)throw Error('Expected a stereo 72 second loop');
const output=path.join(__dirname,'..','assets','cycle.pcm');
if(path.resolve(master)===output)throw Error('Keep the master separate from the export');
function ease(a,b,t){
  const x=Math.min(1,Math.max(0,(t-a)/(b-a)));
  return x*x*(3-2*x);
}
for(let i=20*rate;i<39*rate;++i){
  const t=i/rate;
  const gain=10**(-3.5*ease(20,24,t)*(1-ease(36,39,t))/20);
  for(const j of [4*i,4*i+2])pcm.writeInt16LE(Math.round(pcm.readInt16LE(j)*gain),j);
}
fs.writeFileSync(output,pcm);
fs.utimesSync(path.join(__dirname,'..','assets','screen.rc'),new Date(),new Date());

