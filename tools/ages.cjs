'use strict';
const fs=require('node:fs'),path=require('node:path');
module.exports=({assets,art,text,pathLine,d,arc,gradient,seal,lettering,label})=>{
  const warm='#f1d8a3',cream='#ffefc1',soft='#d6c6aa',gold='#dcb473';
  const type=(id,s,w,size,gap=2,col=soft,font='STZhongsong')=>{
    label(id,s,w,size,gap,col,font);lettering.push(id)
  };
  const ornament=(id,w,h,f)=>{art(id,w,h,f);lettering.push(id)};
  const scenarios=JSON.parse(fs.readFileSync(path.join(assets,'scenarios.json'),'utf8'));
  const numerals='〇一二三四五六七八九';
  // Keep the player-facing date and the runtime scenario record together.
  function year(n){
    if(n===0)return numerals[0];
    const s=['','十','百','千'];
    let v='',gap=false;
    for(let k=3;k>=0;k--){
      const a=Math.floor(n/10**k)%10;
      if(a===0){if(v)gap=true;continue}
      if(gap)v+=numerals[0];
      v+=(k===1&&a===1&&!v?'':numerals[a])+s[k];gap=false
    }
    return v
  }
  const records=scenarios.map(s=>{
    if(!/^[A-Za-z][A-Za-z0-9]*$/.test(s.id)||!(s.era>0&&s.era<10)||!(s.year>=0&&s.year<10000)||
       !(s.tide>=0&&s.tide<=100)||!(s.baseDifficulty>=0&&s.baseDifficulty<=100))throw Error('Invalid scenario');
    return '    Scenario{ScenarioId::'+s.id+','+[s.era,s.year,s.tide,s.baseDifficulty].join(',')+'}'
  });
  fs.writeFileSync(path.join(assets,'scenarios.hpp'),[
    '// Generated from assets/scenarios.json by tools/bake.cjs',
    '#pragma once','#include <array>','namespace mandate {',
    'enum class ScenarioId { '+scenarios.map(s=>s.id).join(', ')+' };',
    'struct Scenario { ScenarioId id; int era,year,tide,baseDifficulty; };',
    'inline constexpr std::array scenarios{',records.join(',\n'),'};','}',''
  ].join('\n'));
  const story=scenarios[0];
  const date='第'+numerals[story.era]+'纪元  ·  '+year(story.year)+'年';
  type('EpochFour',date,500,36,6,warm,'STKaiti');
  type('ChooseStory','选择剧本',266,44,6,cream);
  type('ToAges','返回岁序',190,32,4,soft);
  type('WorldSetup','星球设定',360,37,9,warm,'STKaiti');
  type('StorySetup','剧本选择',360,37,9,warm,'STKaiti');
  type('TaleTitle',story.name,426,74,5,cream,'STXingkai');
  type('TaleDate',date+'  ·  '+story.season,545,38,3,warm,'STKaiti');
  type('TaleFirst',story.description[0],710,38,1,soft,'STKaiti');
  type('TaleLast',story.description[1],710,38,1,soft,'STKaiti');
  const entries=[['Tide','潮汐进度',story.tide+'%'],['Period','所处时期',story.phase],
    ['Mana','魔力浓度',story.mana],['Settled','聚落分布',story.settlements],['Relics','上古遗迹',story.relics]];
  for(const [id,field,value] of entries){
    type('Story'+id,field,240,38,4,soft);
    type('Value'+id,value,310,38,3,warm)
  }
  type('SettlementLights','聚落灯火',210,33,4,warm);
  ornament('StoryFrame',748,273,(g,w,h)=>{
    const shade=gradient(g,-362,0,362,0,[[0,'#090c15fa'],[.17,'#090c15ee'],[.43,'#090c15cb'],[.72,'#0a0e183d'],[1,'#0a0e1808']]);
    g.fillStyle=shade;g.fillRect(-360,-125,720,250);
    const floor=gradient(g,0,-40,0,125,[[0,'#06081100'],[1,'#06081178']]);
    g.fillStyle=floor;g.fillRect(-360,-40,720,165);
    g.strokeStyle='#e3b96e';g.lineWidth=2.2;g.strokeRect(-360,-125,720,250);
    g.strokeStyle='#cb9d555c';g.lineWidth=1.3;g.strokeRect(-353,-118,706,236);
    for(const i of [-1,1])for(const j of [-1,1]){
      g.save();g.scale(i,j);
      pathLine(g,[[360,73],[345,91],[345,110],[326,110],[307,125]],gold,2);
      d(g,360,125,6,cream);g.restore()
    }
    g.fillStyle='#8f3827';g.fillRect(245,-124,76,95);
    g.strokeStyle='#f8c485';g.lineWidth=1.2;g.strokeRect(250,-124,66,90);
    text(g,'32px STKaiti','已',-85,cream,0,283);text(g,'32px STKaiti','选',-49,cream,0,283)
  });
  const steps=['天地','岁序','山河','九州','乡土','众生'];
  for(let active=0;active<4;active++)ornament('Path'+active,1350,134,g=>{
    const label='第'+numerals[active+1]+'步';
    text(g,'42px STZhongsong',label,9,'#ffe3a0',5,-560);
    pathLine(g,[[-443,-33],[-443,29]],'#af8c5aa1',2);
    for(let k=0;k<steps.length;k++){
      const x=-338+k*186,now=k===active,done=k<active;
      const color=now?'#ffe4a5':done?'#d5b984':'#b6b5bb';
      if(k<steps.length-1)pathLine(g,[[x+15,34],[x+171,34]],done?'#cfaa6e':'#92876f9c',2);
      text(g,(now?'bold 42px ':'39px ')+'STKaiti',steps[k],-6,color,4,x);
      if(now){
        pathLine(g,[[x-14,34],[x,20],[x+14,34],[x,48],[x-14,34]],'#ffdb8d',2);
        d(g,x,34,8,'#ffce71')
      }else d(g,x,34,done?7:5,done?gold:'#8f856f')
    }
  });
  type('Estimate','预估难度',224,38,4,soft);
  type('Evaluating','评估中',200,38,4,soft);
  const levels=[['轻松','#92d7be'],['较易','#bed795'],['普通','#ffda8c'],['困难','#ffa771'],['极难','#ff816e']];
  levels.forEach(([name,color],i)=>type('Grade'+i,name,124,45,5,color));
  for(let i=0;i<=9;i++)type('Score'+i,''+i,32,40,0,cream,'Georgia');
  type('OutOf','/ 100',138,35,1,'#c4b99e','Georgia');
  const factors=['海多陆少','陆地广阔','群岛阻隔','陆地破碎','地质活跃','地质平静','气候寒冷','气候炎热','矿藏稀少','矿藏丰饶',
                 '季差较大','季差较小','宜居地少','沃野广阔','商路稀少','商路密集','矿带偏远','矿带邻近','气候温和','资源适中'];
  factors.forEach((name,i)=>type('Factor'+i,name,220,35,4,soft,'STKaiti'));
}

