'use strict';
// Capture exactly what the executable draws, including the moving textile.
const {spawn,execFileSync}=require('node:child_process');
const {pipeline}=require('node:stream/promises');
const fs=require('node:fs');
const path=require('node:path');
process.chdir(path.resolve(__dirname,'..'));
const exe='out/build/Release/title_review.exe';
const width='1920',height='1080',seconds='84',fps='60';
const input=['-hide_banner','-loglevel','error','-y','-f','rawvideo','-pixel_format','rgba',
             '-video_size',width+'x'+height,'-framerate',fps,'-i','pipe:0'];
const opts={windowsHide:true,maxBuffer:16*1024*1024};
function success(child){
  return new Promise((resolve,reject)=>{
    child.once('error',reject);
    child.once('close',code=>code===0?resolve():reject(new Error(child.spawnfile+' returned '+code)));
  });
}
async function render(){
  fs.mkdirSync('dist',{recursive:true});
  for(const [time,name] of [['7.38','Eclipse'],['10','Menu'],['22.5','Valley'],
      ['38.5','Empire'],['54','Evernight'],['68','Refuge'],['75.3','Fringe']]){
    const still=execFileSync(exe,['--still',time,'menu',width,height],opts);
    execFileSync('ffmpeg',[...input,'-frames:v','1','dist/'+name+'.png'],{...opts,input:still});
  }
  fs.writeFileSync('out/intro.wav',execFileSync(exe,['--audio'],opts));
  fs.writeFileSync('dist/Tide.wav',execFileSync(exe,['--cycle'],opts));
  execFileSync('ffmpeg',['-v','error','-y','-i','dist/Tide.wav','-c:a','libmp3lame','-q:a','2','dist/Tide.mp3'],opts);
  const frames=spawn(exe,['--movie',seconds,width,height,fps],{windowsHide:true,stdio:['ignore','pipe','inherit']});
  const encoder=spawn('ffmpeg',[...input,'-i','out/intro.wav','-stream_loop','1','-i','dist/Tide.wav',
      '-filter_complex','[1:a]aresample=44100,pan=stereo|c0=c0|c1=c0[film];[film][2:a]concat=n=2:v=0:a=1,afade=t=out:st=83:d=1[mix]',
      '-map','0:v','-map','[mix]','-t',seconds,
      '-vf','scale=out_color_matrix=bt709','-c:v','libx264','-preset','veryfast','-crf','16',
      '-pix_fmt','yuv420p','-colorspace','bt709','-color_primaries','bt709','-color_trc','bt709',
      '-c:a','aac','-b:a','224k','-movflags','+faststart','dist/Opening.mp4'],
      {windowsHide:true,stdio:['pipe','inherit','inherit']});
  await Promise.all([success(frames),success(encoder),pipeline(frames.stdout,encoder.stdin)]);
  execFileSync('ffmpeg',['-v','error','-y','-ss','54','-i','dist/Opening.mp4','-t','18',
    '-af','afade=t=in:d=0.3,afade=t=out:st=17:d=1','-c:v','libx264','-crf','16','-preset','veryfast',
    '-c:a','aac','-b:a','224k','-movflags','+faststart','dist/WarToRefuge.mp4'],opts);
  execFileSync('ffmpeg',['-v','error','-y','-ss','3.8','-i','dist/Opening.mp4','-t','16',
    '-af','afade=t=out:st=15:d=1','-c:v','libx264','-crf','16','-preset','veryfast',
    '-c:a','aac','-b:a','224k','-movflags','+faststart','dist/Firelight.mp4'],opts);
  execFileSync('ffmpeg',['-v','error','-y','-ss','42','-i','dist/Opening.mp4','-t','26',
    '-af','afade=t=in:d=0.5,afade=t=out:st=25:d=1','-c:v','libx264','-crf','16','-preset','veryfast',
    '-c:a','aac','-b:a','224k','-movflags','+faststart','dist/LastStand.mp4'],opts);
}
render().catch(err=>{console.error(err);process.exitCode=1;});
