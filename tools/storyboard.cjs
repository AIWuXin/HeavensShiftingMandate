'use strict';
// Three still drawings for evaluating the ferry concept with the new air.
// This reel is separate from tools/preview.cjs and the live title screen.
const {execFileSync}=require('node:child_process');
const path=require('node:path');
const stills=['ford-early','ford','ford-night'];
const inputs=stills.flatMap(name=>['-framerate','24','-i','docs/concepts/'+name+'.png']);
const hold=stills.map((_,i)=>'['+i+':v]scale=1920:1080:flags=lanczos:out_color_matrix=bt709,'+
    'setsar=1,format=yuv444p,loop=loop=-1:size=1:start=0,setpts=N/(24*TB)[v'+i+']');
const blend=['[v0][v1]xfade=transition=fade:duration=2.5:offset=9.75[settled]',
             '[settled][v2]xfade=transition=fade:duration=3:offset=34.25,format=yuv420p[river]'];
execFileSync('ffmpeg',['-v','error','-y',...inputs,'-i','dist/TheCrossing.wav',
  '-filter_complex',[...hold,...blend].join(';'),'-map','[river]','-map','3:a','-t','52',
  '-c:v','libx264','-crf','15','-preset','fast','-colorspace','bt709','-color_primaries','bt709',
  '-color_trc','bt709','-c:a','aac','-b:a','224k','-movflags','+faststart','dist/FordStudy.mp4'],
  {cwd:path.resolve(__dirname,'..'),windowsHide:true,stdio:'inherit'});
