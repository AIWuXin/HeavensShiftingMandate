'use strict';
// Real program frames and the runtime stem envelopes. Exactly one second of
// the moving title precedes activation in the long cuts. The mountain
// sequence starts on the scenario screen with the same soundtrack offset.
const {spawn,execFileSync}=require('node:child_process');
const {pipeline}=require('node:stream/promises');
const fs=require('node:fs'),path=require('node:path');
process.chdir(path.resolve(__dirname,'..'));
const exe='out/build/Release/title_review.exe',w='1920',h='1080',fps=process.argv.includes('--tours')?'30':'60';
const opts={windowsHide:true,maxBuffer:32*1024*1024};
const raw=['-hide_banner','-v','error','-y','-f','rawvideo','-pixel_format','rgba',
           '-video_size',w+'x'+h,'-framerate',fps,'-i','pipe:0'];
function success(child){
  return new Promise((resolve,reject)=>{
    child.once('error',reject);
    child.once('close',code=>code===0?resolve():reject(new Error(child.spawnfile+' returned '+code)));
  })
}
function still(name,t,kind='sky',at=53,...args){
  const input=execFileSync(exe,['--still',String(t),kind,w,h,String(at),...args.map(String)],opts);
  execFileSync('ffmpeg',[...raw,'-frames:v','1','dist/'+name+'.png'],{...opts,input})
}
async function capture(name,at,len,command='--journey',offset=0){
  const a=String(at),duration=String(len),wav='out/checks/'+name+'.wav';
  fs.writeFileSync(wav,execFileSync(exe,['--journey-audio',a,String(len+offset)],opts));
  const frames=spawn(exe,[command,duration,w,h,fps,a],{windowsHide:true,stdio:['ignore','pipe','inherit']});
  const encoder=spawn('ffmpeg',[...raw,'-ss',String(offset),'-i',wav,'-t',duration,
      '-vf','scale=out_color_matrix=bt709','-c:v','libx264','-preset','veryfast','-crf','15',
      '-pix_fmt','yuv420p','-colorspace','bt709','-color_primaries','bt709','-color_trc','bt709',
      '-af','afade=t=in:d=0.12,afade=t=out:st='+(len-1)+':d=1',
      '-c:a','aac','-b:a','224k','-movflags','+faststart','dist/'+name+'.mp4'],
      {windowsHide:true,stdio:['pipe','inherit','inherit']});
  await Promise.all([success(frames),success(encoder),pipeline(frames.stdout,encoder.stdin)]);
  console.log('Checked render — '+name)
}
async function run(){
  fs.mkdirSync('dist',{recursive:true});fs.mkdirSync('out/checks',{recursive:true});
  if(process.argv.includes('--fixtures')){
    ['Many','Strong','One','Unknown'].forEach((kind,i)=>{
      still('Fixture'+kind,6,'rivers',53,'fixture',i);
    });
    return;
  }
  if(process.argv.includes('--tours')){
    await capture('RiverKingdom',53,25,'--atlas-tour',10);
    await capture('WildRiver',53,25,'--wild-tour',10);
    return;
  }
  if(process.argv.includes('--fieldbook') || (!process.argv.includes('--selection') && !process.argv.includes('--shanhe'))){
    // Inspect the coast, return to the river civilisation, choose farming
    // and compare two prospective new sites using the same loadout.
    const group=['culture',2,'culture',0];
    const country=[...group,'plan',2,'near',1,'layer',0];
    const search=[...country,'remember',1,'search',11103];
    const comparison=[...search,'result',1,'book',1];
    still('CultureRecord',6,'directory',53,...group,'book',1);
    still('Maritime',6,'directory',53,'culture',2);
    still('Traditions',6,'directory',53,...group,'book',1,'prepare',1,'hover',46);
    still('SiteRecord',6,'relief',53,...country,'book',1);
    still('Search',6,'relief',53,...search);
    still('SiteComparison',6,'relief',53,...comparison);
    still('Provisions',6,'relief',53,...comparison,'prepare',1,'hover',45);
    still('Estimate',6,'relief',53,...comparison,'plan',1,'rating',1);
    still('OuterSurvey',6,'province',53,'choose',0,'layer',0,'near',1,'book',1);
    if(!process.argv.includes('--stills'))await capture('Fieldbook',53,49,'--fieldbook',10);
    if(process.argv.includes('--fieldbook'))return;
  }
  if(process.argv.includes('--selection') || !process.argv.includes('--shanhe')){
    still('Civilizations',6,'directory',53,'directory',1);
    still('AllCivilizations',6,'directory',53,'all',1);
    still('FreePlacement',6,'relief',53,'lens',-3);
    const basin=['lens',-3,'feature',1];
    still('Basin',6,'relief',53,...basin);
    still('BasinClose',6,'relief',53,...basin,'place',1,'near',1,'layer',0,'lens',12);
    still('FreeProvince',6,'relief',53,...basin,'place',1,'near',1,'lens',4);
    still('ProvinceList',6,'province',53,'layer',1,'zones',1);
    still('SeatOptions',6,'province',53,'layer',1,'zone',0);
    still('RealmChoice',6,'province',53,'layer',1,'seat',0);
    still('OriginOptions',6,'province',53,'layer',1,'seat',0,'choices',1);
    still('CulturalStart',6,'province',53,'seat',0,'start',1);
    still('Independent',6,'province',53,'choose',1,'layer',1);
    still('OuterProvince',6,'province',53,'choose',0,'layer',0);
    still('OuterLandmarks',6,'province',53,'choose',0,'layer',0,'zones',1);
    const sparse=[0,64964406,1,4,2,1,3,-1,4,-1,5,-1,6,10];
    const dense=[0,92898435,1,-6,2,2,3,1,5,1,6,-5];
    still('NoCivilizations',6,'directory',53,...sparse,'directory',1);
    still('ManyCivilizations',6,'directory',53,...dense,'all',1,'culture',12);
    still('FewestCivilizations',6,'realms',53,...sparse,'year',200);
    still('MostCivilizations',6,'realms',53,...dense,'year',200);
    if(!process.argv.includes('--stills'))await capture('Selection',53,40,'--selection',8);
    if(process.argv.includes('--selection'))return;
  }
  still('GoldenThread',3.14);still('Heavens',6.5);still('Ages',6,'ages');still('Rivers',6,'rivers');
  still('Relief',6,'relief',53,'lens',-3);
  still('Realms',6,'realms');
  still('Wilderness',6,'rivers',53,'choose',0);
  still('Provinces',6,'province',53,'layer',1);
  if(process.argv.includes('--stills'))return;
  await capture('Shanhe',53,39,'--shanhe',8);
  execFileSync('ffmpeg',['-hide_banner','-v','error','-y','-ss','8.9','-i','dist/Shanhe.mp4',
      '-t','13.8','-c:v','libx264','-preset','veryfast','-crf','16','-pix_fmt','yuv420p',
      '-af','afade=t=in:d=0.25,afade=t=out:st=13:d=0.8','-c:a','aac','-b:a','224k',
      '-movflags','+faststart','dist/Evolution.mp4'],opts);
  if(process.argv.includes('--shanhe'))return;
  await capture('FromTheBrocade',53,29);
  // Trim to the two changes of difficulty, the story selection and descent.
  execFileSync('ffmpeg',['-hide_banner','-v','error','-y','-ss','8','-i','dist/FromTheBrocade.mp4',
      '-t','15','-c:v','libx264','-preset','veryfast','-crf','16','-pix_fmt','yuv420p',
      '-af','afade=t=in:d=0.25,afade=t=out:st=14.3:d=0.7','-c:a','aac','-b:a','224k',
      '-movflags','+faststart','dist/Ages.mp4'],opts);
  await capture('NearTheGlobe',2.25,8)
}
run().catch(e=>{console.error(e);process.exitCode=1})

