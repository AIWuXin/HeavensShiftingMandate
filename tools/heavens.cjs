'use strict';
// The new-game folio uses the same calligraphy, seal and woven-gold register as the title.
module.exports=({art,text,pathLine,d,arc,gradient,seal,lettering,label})=>{
  const warm='#f1d8a3', pale='#f0e8d3', soft='#d6c6aa', gold='#dcb473';
  const type=(id,s,w,size,gap=2,col=pale,font='STZhongsong')=>{
    label(id,s,w,size,gap,col,font);lettering.push(id)
  };
  const ornament=(id,w,h,f)=>{art(id,w,h,f);lettering.push(id)};
  for(const [name,words] of [['Heavens','天地'],['Ages','岁序'],['Rivers','山河'],['Provinces','九州']]){
    ornament(name,486,165,g=>{
      g.fillStyle=gradient(g,-15,-70,14,65,[[0,'#fffadd'],[.46,'#ffe4a6'],[1,'#d19048']]);
      g.font='139px STXingkai';g.textAlign='center';
      g.fillText(words[0],-82,38);g.fillText(words[1],54,41);seal(g,154,20,34);
      for(const i of [-1,1]){
        pathLine(g,[[i*184,0],[i*238,0]],'#caac76',1.4);
        d(g,i*188,0,4,'#f6cf88')
      }
    })
  }
  type('TheSeed','世界种子',238,43,5,soft);
  for(const [id,s] of [['Ratio','海陆比例'],['Form','大陆形态'],['Geology','地质活动'],
      ['Climate','全球气候'],['Minerals','资源丰度'],['Obliquity','自转轴倾角']])type(id,s,s.length===4?238:292,43,5,soft);
  for(const [id,s] of [['Mainlands','大陆'],['Isles','群岛'],['Fractured','破碎陆地'],['Quiet','平静'],
      ['Normal','适中'],['Active','活跃'],['Cold','寒冷'],['Mild','温和'],['Warm','炎热'],
      ['Rare','稀少'],['Rich','丰饶']])type(id,s,245,44,4,warm);
  for(let i=0;i<=10;i++)type('Sea'+i,(35+i*5)+' ∶ '+(65-i*5),230,43,1,warm);
  for(let i=0;i<=15;i++)type('Tilt'+i,i*3+'°',150,47,0,warm,'Georgia');
  for(let i=0;i<10;i++)type('Digit'+i,''+i,33,42,0,warm,'Georgia');
  type('Roll','重演天地',266,44,6,warm);
  type('Down','循迹而下',266,44,6,'#fff3cf');
  type('ToMenu','返回主菜单',212,32,3,soft);
  type('ToSky','返回天地',190,32,4,soft);
  type('Weaving','山川生成中',265,31,4,warm);
  type('SeedGuide','输入数字，回车确认',480,32,2,soft);
  type('DragHint','拖动旋转',210,33,4,soft);
  type('WheelHint','滚轮缩放',210,33,4,soft);
  type('OreHint','矿带分布',210,33,4,warm);
  type('SitesHint','文明聚落预览',300,33,4,warm);
  type('RegionHint','拖动巡视     滚轮缩放',515,33,3,soft);
  ornament('Rule',700,21,g=>{
    const c=gradient(g,-343,0,343,0,[[0,'#c49c5800'],[.13,'#957441'],[.5,'#dfbc77'],[.87,'#957441'],[1,'#c49c5800']]);
    pathLine(g,[[-347,0],[347,0]],c,1.6);d(g,0,0,4,gold)
  });
  for(const [name,primary] of [['Bare',false],['Inked',true]]){
    ornament(name,348,110,g=>{
      const outline=[[0,-48],[150,-48],[164,-34],[164,34],[150,48],[-150,48],[-164,34],[-164,-34],[-150,-48],[0,-48]];
      const bg=gradient(g,0,-48,0,48,primary?[[0,'#a44630'],[.48,'#803422'],[1,'#5b2217']]:[[0,'#292734'],[1,'#141825']]);
      pathLine(g,outline,bg,1,true);
      pathLine(g,outline,primary?'#e7b36e':'#a7834e',2);
      pathLine(g,outline.map(([x,y])=>[x*.969,y*.894]),primary?'#f6c78a64':'#c89b5860',1.25);
      for(let s of [-1,1])d(g,s*144,0,4,primary?warm:gold)
    })
  }
  ornament('Marker',60,60,g=>{
    const ink='#ffdd8b';
    pathLine(g,[[-18,0],[0,-18],[18,0],[0,18],[-18,0]],ink,1.8);d(g,0,0,7,ink)
  });
  for(const [name,drag] of [['Drag',true],['Wheel',false]]){
    ornament(name,70,62,g=>{
      g.strokeStyle='#e2c595';g.lineWidth=2.5;
      g.beginPath();g.roundRect(-14,-23,28,46,14);g.stroke();
      g.fillStyle='#f0ce91';g.fillRect(-2.5,-15,5,11);
      if(drag)for(const s of [-1,1])pathLine(g,[[22*s,-6],[29*s,0],[22*s,6]],warm,2.5)
    })
  }
  art('Penumbra',640,12,g=>{
    g.fillStyle=gradient(g,-320,0,320,0,[[0,'#050812'],[.42,'#070c19f8'],[.63,'#080d1ad4'],[.82,'#080c1678'],[1,'#080d1800']]);
    g.fillRect(-320,-6,640,12)
  });
  art('OrbitShade',16,280,g=>{
    g.fillStyle=gradient(g,0,-140,0,140,[[0,'#060914f5'],[.42,'#060914dd'],[.64,'#06091487'],[1,'#06091200']]);g.fillRect(-8,-140,16,280)
  });
  art('OrbitFloor',16,280,g=>{
    g.fillStyle=gradient(g,0,-140,0,140,[[0,'#06091200'],[.39,'#06091478'],[.56,'#060914d2'],[1,'#060914f5']]);g.fillRect(-8,-140,16,280)
  });
  art('MapCorner',440,264,g=>{
    g.scale(1,.6);
    const shade=g.createRadialGradient(0,0,68,0,0,220);
    for(const [t,c] of [[0,'#060914e8'],[.39,'#060914b8'],[.77,'#0609143a'],[1,'#06091400']])shade.addColorStop(t,c);
    g.fillStyle=shade;g.fillRect(-220,-220,440,440)
  });
  // A warm common rim holds both circles together as the cloth gives way.
  art('Thread',1024,1024,g=>{
    let a=g.createRadialGradient(0,0,417,0,0,510);
    for(const [t,c] of [[0,'#ffb05000'],[.38,'#ffaa3930'],[.46,'#ffd46a88'],[.49,'#fff9c6'],[.51,'#fff3b9'],[.54,'#ffbc5495'],[.65,'#fa882e30'],[1,'#fa762100']])a.addColorStop(t,c);
    g.fillStyle=a;g.fillRect(-512,-512,1024,1024)
  })
}

