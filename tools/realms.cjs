'use strict';
// Cartographic names and map symbols for the pre-game survey.
module.exports=({art,text,pathLine,d,gradient,lettering,label})=>{
  const gold='#ffdf9b',paper='#ffeec9',faint='#e8d7b4',kai='STKaiti',song='STZhongsong';
  const groups={};
  const type=(id,s,w,size,gap=2,col=faint,font=kai)=>{
    label(id,s,w,size,gap,col,font);lettering.push(id)
  };
  const series=(name,list,...args)=>{
    groups[name]=list.map((s,i)=>{const id=name+i;type(id,s,...args);return id})
  };
  const {first,last}=require('./names.cjs');
  if(first.length!==48 || last.length!==48 || new Set(first+last).size!==96)throw Error('Place name vocabulary');
  for(const [id,characters] of [['NameFirst',first],['NameLast',last]]){
    series(id,[...characters],66,54,0,paper);
    series(id+'Small',[...characters],50,40,0,paper);
  }
  series('PlaceKinds',['流域','诸谷','列港','平原','荒野'],130,54,5,paper);
  series('OriginNames',['边地','近郊','远境','旷野','海隅','林间'],130,54,5,paper);
  series('PlaceNature',[
    '河网聚居  ·  逐水而耕','依山易守  ·  陆路迂回','舟船互市  ·  沿岸拓土',
    '平野易垦  ·  少有屏障','商路未通  ·  野兽出没'
  ],562,40,2,gold);
  type('ToRivers','返回山河',190,32,4);
  type('IntoProvince','入九州',266,46,8,paper,song);
  type('FindPlace','定位此处',266,44,6,paper,song);
  type('PreviewLand','起源地域预览',360,35,4,gold);
  type('HistoryStart','回望两百年',255,40,3,paper);
  type('HistoryStop','回到开局',220,40,3,paper);
  type('HistoryKey','H',55,33,0,paper,'Georgia');
  type('HistoryEpoch','第四纪元',203,39,3,paper);
  type('HistoryDawn','第四纪元初',279,39,3,paper);
  type('HistoryLinks','淡线通商  ·  亮线往来密切',535,34,2,paper);
  type('HistoryYear','年',61,38,1,paper);
  type('HistoryPeople','全球人口',222,40,2,gold);
  type('HistoryHomes','聚落',116,40,2,gold);
  type('HistoryHelp','Esc  结束回望',379,34,2,paper);
  type('ScrubHelp','拖动时间轴   ·   空格暂停',510,34,1,paper);
  type('ScrubResume','拖动时间轴   ·   空格继续',510,34,1,gold);
  art('TimelineInk',8,8,g=>{g.fillStyle='#f6d298';g.fillRect(-4,-4,8,8)});
  art('MapKey',60,54,g=>{
    g.fillStyle='#100f11';g.fillRect(-28,-25,56,50);
    g.strokeStyle='#d5b779';g.lineWidth=2;g.strokeRect(-27,-24,54,48)
  });
  type('ThisSite','此地',118,36,3,gold);
  type('SinceDawn','始居于纪元初',320,36,3,faint);
  type('OriginDate','始居于',154,36,3,faint);
  type('PopulationUnit','人',60,35,2,faint);
  type('StatesUnit','邦',60,35,2,faint);
  type('CultureUnit','文明区',154,36,3,faint);
  type('LoneVillage','区外聚落',212,36,3,faint);
  type('HamletAge','聚落初立  ·  根基尚浅',562,40,2,gold);
  type('Solitude','聚居一隅  ·  往来稀少',562,40,2,gold);
  type('EarlyTrade','有商旅来往，但这座聚落与邻邦的联系尚浅。',1536,42,1,faint);
  type('ZoneFarms','低地',116,38,4);type('ZoneOre','矿点',116,38,4);
  type('ZonePercent','%',50,30,0,paper,'Georgia');
  type('Towns','聚落',116,38,4);type('Havens','港埠',116,38,4);
  type('WorldBase','天地',116,36,3);type('RegionBase','山河',116,36,3);
  type('ZoneEffect','地域',116,36,3);type('NearEffect','起源',116,36,3);
  type('PlusMark','+',52,38,0,'#ffb287','Georgia');
  type('MinusMark','−',52,38,0,'#abddb5','Georgia');
  type('GameLand','陆路',116,36,3);type('GameSea','水路',116,36,3);
  type('KeyHelp','← →  选区      1  2  3  图层      Home  定位',880,37,1);
  type('MapGuide','按住拖动  ·  滚轮缩放',460,34,3);
  type('StableScore','不变',116,36,2,faint);
  for(const [name,word] of [['SeatKey','王城'],['VillageKey','聚落'],['MineKey','矿带']])type(name,word,116,36,3);
  type('RuinKey','上古遗迹',208,36,2);
  art('SurveyFocus',164,104,g=>{
    for(const i of [-1,1]){
      const points=[[44*i,-26],[78*i,0],[44*i,26]];
      pathLine(g,points,'#3b231cbe',6);pathLine(g,points,'#ffdd88',2.5);
      d(g,78*i,0,4,'#fff8bd')
    }
    pathLine(g,[[-24,26],[0,44],[24,26]],'#492b1db0',6);
    pathLine(g,[[-24,26],[0,44],[24,26]],'#ffdc8b',2.5);d(g,0,44,5,'#fff0ac')
  });
  art('SurveyHalo',110,110,g=>{
    const pts=[[-48,0],[0,-48],[48,0],[0,48],[-48,0]];
    pathLine(g,pts,'#342217bd',6);pathLine(g,pts,'#ffdf92',2.7);
  });
  art('SurveyPin',60,60,g=>{
    d(g,0,0,24,'#35251b');d(g,0,0,20,'#ffda82');d(g,0,0,16,'#151c23');d(g,0,0,7,'#ffe393')
  });
  art('MineToken',40,38,g=>{
    const shape=[[-15,7],[-10,-7],[0,-15],[9,-9],[15,6],[4,13],[-9,12],[-15,7]];
    pathLine(g,shape,'#36281e',1,true);pathLine(g,shape,'#211e20',3);
    pathLine(g,[[-12,6],[-8,-5],[-1,-12],[1,-2],[-4,7]],'#feecb6',1,true);
    pathLine(g,[[1,-11],[8,-7],[12,4],[4,9],[4,-1]],'#d89347',1,true);
    pathLine(g,[[-11,7],[-4,6],[1,1],[2,10],[-8,10]],'#b97e37',1,true)
  });
  for(let i=0;i<10;i++)type('LocalDigit'+i,''+i,32,38,0,paper,'Georgia');
  art('MapWash',8,8,g=>{g.fillStyle='#041825';g.fillRect(-4,-4,8,8)});
  art('MapFog',864,442,(g,w,h)=>{
    g.scale(1,h/w);
    const q=g.createRadialGradient(0,-20,228,0,0,w*.63);
    for(const [t,v] of [[0,'#04132400'],[.55,'#07192936'],[.8,'#06142471'],[1,'#040d1bd0']])q.addColorStop(t,v);
    g.fillStyle=q;g.fillRect(-w/2,-w/2,w,w)
  });
  art('MapBase',16,335,(g,w,h)=>{
    g.fillStyle=gradient(g,0,-h/2,0,h/2,[[0,'#050c1600'],[.28,'#06101a5e'],[.54,'#070e19df'],[.8,'#070e19f6'],[1,'#070c17']]);
    g.fillRect(-w/2,-h/2,w,h)
  });
  function sash(id,w,h,hot,swatch=false){
    art(id,w,h,g=>{
      const edge=w/2;
      const a=hot?'#362412':'#071423';
      g.fillStyle=gradient(g,-edge,0,edge,0,[[0,a+'00'],[.12,a+'e3'],[.52,a+'fb'],[.88,a+'e8'],[1,a+'00']]);
      g.fillRect(-edge,-h/2,w,h);
      const ink=gradient(g,-edge,0,edge,0,[[0,'#e9bd7600'],[.22,hot?'#ebc278':'#d6b57c70'],[.5,hot?'#fff1ab':'#e2bd8286'],[.78,hot?'#ebc278':'#d6b57c70'],[1,'#e9bd7600']]);
      for(const j of [-1,1])pathLine(g,[[-edge,j*(h/2-1)],[edge,j*(h/2-1)]],ink,2);
      if(swatch)for(const i of [-1,1])pathLine(g,[[i*128,-19],[i*128,19]],'#eacd825c',2)
    })
  }
  sash('LayerBar',956,114,false,true);
  sash('RegionLabel',407,97,false);sash('RegionChosen',407,97,true);
  for(let i=0;i<3;i++){
    const id='SurveyIcon'+i;
    art(id,231,88,g=>{
      const ink=paper,stroke=(points)=>pathLine(g,points,ink,2.6);
      text(g,'44px STKaiti',['地势','诸邦','商路'][i],15,ink,5,33);
      if(i===0){
        stroke([[-86,16],[-68,-16],[-55,8],[-47,-7],[-34,16],[-86,16]]);
        stroke([[-74,-5],[-68,0],[-63,-5]])
      }
      if(i===1){
        stroke([[-76,21],[-76,-18]]);stroke([[-82,21],[-70,21]]);
        stroke([[-76,-15],[-66,-20],[-50,-15],[-40,-18],[-40,2],[-50,6],[-66,1],[-76,5]])
      }
      if(i===2){
        stroke([[-83,8],[-35,8],[-46,18],[-72,18],[-83,8]]);
        stroke([[-59,8],[-59,-21],[-41,2],[-59,2]]);stroke([[-66,-12],[-78,2],[-66,2],[-66,-12]])
      }
    });lettering.push(id)
  }
  for(let j=0;j<4;j++)art('Hearth'+j,256,256,g=>{
    const color=['#ffbc57','#69deb3','#74c5fe','#e89c82'][j];
    const k=g.createRadialGradient(0,0,0,0,0,127);
    for(const [t,b] of [[0,'cb'],[.31,'84'],[.65,'39'],[1,'00']])k.addColorStop(t,color+b);
    g.fillStyle=k;g.fillRect(-128,-128,256,256)
  });
  require('./region-sprites.cjs')({art});
  return groups
}
