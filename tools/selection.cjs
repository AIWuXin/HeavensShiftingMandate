'use strict';
// New-game atlas. The directory has no list of peoples or default countries.
// Insignia and syllables are assembled only after the local census is known.
module.exports=({art,text,pathLine,d,arc,gradient,lettering,label})=>{
  const {first,natural}=require('./names.cjs');
  if(first.length!==48 || natural.length!==48)throw Error('Geographic names');
  const cream='#fff1cd',gold='#ffdc95',dim='#deceae',aqua='#b0dfd1',kai='STKaiti';
  const sets={};
  const type=(id,str,w,size=38,gap=2,col=dim,font=kai)=>{
    label(id,str,w,size,gap,col,font);lettering.push(id)
  };
  const row=(key,list,draw)=>sets[key]=list.map((item,index)=>{
    const id=key+index;draw(id,item,index);return id
  });
  const serie=(id,items,...args)=>row(id,items,(name,s)=>type(name,s,...args));
  const terrains=['平原','盆地','河谷','丘陵','山脉','高原','沙漠','林地','海岸','列岛','冻原'];
  const glyph=(id,s)=>{
    art(id,s.length===1?72:134,80,g=>{
      g.textAlign='center';g.font='bold 54px '+kai;
      g.lineJoin='round';g.strokeStyle='#0b1720df';g.lineWidth=6;
      g.shadowColor='#040c15';g.shadowBlur=8;g.shadowOffsetY=3;
      g.strokeText(s,0,17);g.shadowBlur=0;g.shadowOffsetY=0;
      g.fillStyle='#fff2ce';g.fillText(s,0,17)
    });lettering.push(id)
  };
  row('AtlasFirst',[...first],glyph);row('AtlasLast',[...natural],glyph);row('AtlasKind',terrains,glyph);
  serie('NaturalLast',[...natural],50,40,0,cream);
  serie('NaturalKind',terrains,107,40,3,cream);
  serie('SurfaceAt',['草地','林地','旱地','寒地','岩地','冰雪','海滩'],122,40,3,gold);
  serie('MarketAt',['近邻集市','商路可及','路途遥远','远离聚落'],229,40,3,aqua);
  serie('ArrivalAdvice',['拓荒通商','用地紧张','补给不易','自给自足','临海谋生','伐木开田'],203,37,1,gold);
  type('FoundingSettlers','纪元初已有',207,37,0,dim);
  type('FirstArrival','第四纪元第',207,37,0,dim);
  type('ShareSmall','< 1',90,37,1,cream,'Georgia');
  type('MajorCultures','主要文明区',255,39,2,cream);
  type('EveryCulture','全部',118,39,2,cream);
  type('FullDirectory','全部文明区',265,39,2,cream);
  type('WorldShare','全球人口占比',291,33,1,dim);
  type('MajorHint','聚落达十二处的文明区',458,33,1,dim);
  type('SortHint','主要文明区列于前',454,33,1,dim);
  type('CultureTitle','文明区',224,55,4,gold);

  type('ChooseOrigin','落脚处',178,39,3,gold);
  type('NoCivilizations','尚无文明区  ·  可自由选址',565,34,1,gold);
  type('SeatLocation','首邑所在',202,36,2,dim);
  type('PageSlash','/',42,37,0,dim,'Georgia');
  type('SeatFocus','定位落点',232,39,3,cream);
  type('HomeHint','Home',117,33,0,gold,'Georgia');
  type('MoveHelp','点陆地选址  ·  可拖动金标',540,34,1,cream);
  type('NoRegion','文明区外',228,48,3,gold);
  type('ProvinceWord','州',66,54,0,cream);
  type('SeatUnit','邑',61,38,0,dim);
  type('SeatMain','首邑',130,54,5,cream);
  type('LocalMarket','集市所在',203,37,1,gold);
  type('StateList','诸邦',120,39,2,cream);
  type('ZoneList','诸州',120,39,2,cream);
  type('NeighbourList','附近势力',212,39,2,cream);
  type('LandList','邻近地域',212,39,2,cream);
  type('StateHint','选择势力或直接点选陆地',528,33,1,dim);
  type('AreaHint','选择一州  ·  查看当地诸邦',518,33,1,dim);
  type('EmptySeats','近旁未见聚落',348,39,2,cream);
  type('NoClaim','可直接在地图上选择落点',546,34,1,dim);
  type('LocalChoice','自行选点',220,39,3,aqua);
  type('TargetLabel','当前落点',211,38,2,gold);
  type('DomainName','文明区',199,48,2,cream);
  type('NoShelter','此地远离各邦，可在九州继续选点。',779,37,1,dim);
  type('LocalShelter','此处在文明区外，仍有集市可达。',779,37,1,dim);
  type('SeatHelp','点选城邑或左侧名单可选择势力',705,33,1,dim);
  type('ZoneHelp','左侧可选势力，点陆地可自行选址',695,33,1,dim);
  type('LandHint','选择地域，移至当地察看',546,33,1,dim);
  type('OuterHelp','可循地势寻一处落脚地',490,34,1,dim);
  type('Between','–',45,37,1,dim,'Georgia');
  serie('PolityType',['国','邑','寨'],65,54,0,cream);
  type('HideGeo','隐去地名',193,35,1,cream);
  type('ShowGeo','显示地名',193,35,1,cream);
  type('LandOnly','请在陆地上选点',354,37,2,gold);
  type('SiteTitle','此地海拔',212,38,4,dim);
  type('Meter','米',58,37,1,dim);
  type('FertileZone','宜耕低地',211,37,3,dim);
  type('NextMarket','可达',115,37,2,dim);
  type('IsolatedLand','附近未通商路',302,37,2,dim);
  type('ChartHelp','点地名放大  ·  点陆地选址',550,35,1,cream);
  for(const s of ['G'])type('Hotkey'+s,s,53,32,0,cream,'Georgia');
  // Raised silk, edge thread and subtle alternating stitches.
  art('DirectoryInk',391,220,(g,w,h)=>{
    g.fillStyle=gradient(g,-w/2,0,w/2,0,[[0,'#050c18'],[.48,'#091523fc'],[.76,'#08131ef7'],[.82,'#08131ed6'],[1,'#05142300']]);
    g.fillRect(-w/2,-h/2,w,h);
    for(let i=-110;i<110;i+=2){
      pathLine(g,[[-w/2,i],[110,i]],i%4?'#d9b37a04':'#02061120',.6)
    }
  });
  art('DirectoryFoot',16,411,(g,w,h)=>{
    g.fillStyle=gradient(g,0,-h/2,0,h/2,[[0,'#06101c00'],[.18,'#08131b84'],[.37,'#091321f4'],[.76,'#070f1bfa'],[1,'#050b14']]);
    g.fillRect(-w/2,-h/2,w,h)
  });
  art('DirectoryEdge',24,588,g=>{
    const ink=gradient(g,0,-294,0,294,[[0,'#eec78600'],[.21,'#c3985b8e'],[.5,'#eac278d4'],[.79,'#c3985b8e'],[1,'#eec78600']]);
    pathLine(g,[[0,-294],[0,-15],[-6,0],[0,15],[0,294]],ink,1.4);
    pathLine(g,[[0,-15],[6,0],[0,15]],ink,1.4);d(g,0,0,3)
  });
  art('CultureSelected',742,116,(g,w,h)=>{
    const q=gradient(g,-w/2,0,w/2,0,[[0,'#d69c3c00'],[.13,'#d69c3c48'],[.58,'#bd7d2b30'],[1,'#d9a74a00']]);
    g.fillStyle=q;g.fillRect(-w/2,-h/2,w,h);
    const edge=gradient(g,-w/2,0,w/2,0,[[0,'#bf964500'],[.21,'#f1c379d0'],[.84,'#d8a96975'],[1,'#a98e4600']]);
    for(const s of [-1,1])pathLine(g,[[-w/2,54*s],[w/2,54*s]],edge,1.5);
    d(g,-347,0,7,cream)
  });
  art('MapNameShade',340,100,(g,w,h)=>{
    g.scale(1,h/w);
    const q=g.createRadialGradient(0,0,15,0,0,w*.5);
    q.addColorStop(0,'#06151aac');q.addColorStop(.48,'#06151a93');q.addColorStop(1,'#06151a00');
    g.fillStyle=q;g.fillRect(-w/2,-w/2,w,w)
  });
  art('AltitudeKey',818,83,(g,w)=>{
    const heights=[0,200,400,750,1250,2000,3000];
    const inks=['#388565','#7ca058','#c2ae66','#bc7a46','#974c34','#78545a','#ccd7d6'];
    text(g,'33px STKaiti','海拔',9,cream,1,-352);
    for(let i=0;i<7;i++){
      let x=-275+89*i;
      g.fillStyle=inks[i];g.fillRect(x,-24,89,14);
      pathLine(g,[[x,-24],[x,-6]],'#f0deab',1.8);
      text(g,'27px Georgia',String(heights[i]),24,cream,0,x)
    }
    text(g,'30px STKaiti','米',10,cream,0,382)
  });lettering.push('AltitudeKey');
  const colors=['#953829','#1f6b65','#435480','#844d26','#622e53','#526a38','#286380','#9e6330'];
  row('Insignia',Array.from({length:16},(_,i)=>i),(id,i)=>{
    art(id,106,121,g=>{
      const edge=i%3===0?[[35,34],[0,53],[-35,34]]:i%3===1?[[35,51],[0,37],[-35,51]]:[[35,36],[16,36],[0,51],[-16,36],[-35,36]];
      const outline=[[-35,-48],[35,-48],...edge,[-35,-48]];
      const base=colors[(i*3+Math.floor(i/8))%colors.length];
      const ink=gradient(g,-36,-48,32,36,[[0,base],[.41,base],[1,'#101420']]);
      pathLine(g,outline,ink,1,true);pathLine(g,outline,'#d9a85f',2.5);
      pathLine(g,outline.map(([x,y])=>[.84*x,.84*y]),'#f8d7888a',1.4);
      pathLine(g,[[-43,-50],[43,-50]],gold,3);for(const side of [-1,1])d(g,43*side,-50,4);
      g.translate(0,-4);
      const line=(p,w=3)=>pathLine(g,p,cream,w);
      const diamond=(x,y,r)=>d(g,x,y,r,cream);
      if(i>=8){arc(g,24,'#ffdb93ae',1.7);g.scale(.79,.79)}
      switch(i%8){
      case 0:
        arc(g,9,cream,3);for(let k=0;k<8;k++){g.rotate(Math.PI/4);line([[0,13],[0,22]],2.8)}break;
      case 1:
        line([[-22,13],[-11,-5],[-5,3],[4,-19],[20,13],[-22,13]]);diamond(4,0,4);break;
      case 2:
        line([[0,22],[0,-22]]);for(const s of [-1,1])for(const y of [-11,1,13])line([[0,y],[13*s,y-9],[16*s,y-15]]);break;
      case 3:
        for(const s of [-1,1])line([[0,16],[s*6,3],[s*18,-1],[s*21,-15],[s*8,-11],[0,4]]);
        diamond(0,-14,4);break;
      case 4:
        for(const y of [-11,1,13])line([[-21,y],[-9,y-6],[9,y+3],[21,y-3]]);break;
      case 5:
        arc(g,16,cream,3.2,.5,Math.PI*1.84);line([[15,-7],[0,-3],[-4,6],[4,6]]);diamond(18,12,4);break;
      case 6:
        line([[-19,17],[19,17]]);line([[-12,14],[-12,-5],[12,-5],[12,14]]);
        line([[-21,-6],[0,-19],[21,-6]]);diamond(0,5,4);break;
      case 7:
        line([[0,-23],[12,1],[0,19],[-12,1],[0,-23]]);diamond(0,0,5);
        for(const s of [-1,1])line([[s*23,10],[s*18,0],[s*23,-10]]);break;
      }
    });lettering.push(id)
  });
  // Compact stone seals for local rulers. Use the same device on the map.
  row('StateSeal',Array.from({length:16},(_,k)=>k),(id,i)=>{
    art(id,104,104,g=>{
      const stroke='#f2d399',light='#fff1c9';
      const base=colors[(i*3+(i>>3))%8];
      const radial=(n,r,phase)=>Array.from({length:n+1},(_,k)=>{
        const a=phase+k*2*Math.PI/n;return [r*Math.cos(a),r*Math.sin(a)]
      });
      const border=radial(8,42,Math.PI/8);
      g.lineJoin='round';g.lineCap='round';
      pathLine(g,border,gradient(g,-12,-41,14,38,[[0,base],[.49,base],[1,'#091528']]),1,true);
      pathLine(g,border,stroke,3);
      pathLine(g,radial(8,36,Math.PI/8),'#f6dd947c',1.75);
      for(let j=0;j<4;j++){d(g,0,38,3.5,light);g.rotate(Math.PI/2)}
      const line=(p,w=3.4)=>pathLine(g,p,light,w);
      const twin=fn=>{fn();g.scale(-1,1);fn();g.scale(-1,1)};
      switch(i){
      case 0: // folded wings
        twin(()=>{line([[0,13],[6,-6],[24,-16],[19,0],[8,7]]);line([[10,0],[20,-5]],2.5)});
        line([[0,-17],[0,22]]);d(g,0,-16,4,light);break;
      case 1: // a sailing junk
        line([[-23,10],[21,10],[12,19],[-11,19],[-23,10]]);
        line([[-5,10],[-5,-22],[16,1],[-5,1]]);
        line([[-11,-10],[-20,2],[-11,2]]);break;
      case 2: // flame
        line([[0,22],[-15,12],[-20,-6],[-9,2],[-5,-10],[-9,-23],[8,-11],[10,2],[19,-7],[17,11],[0,22]]);
        d(g,0,9,6,light);break;
      case 3: // bronze ding
        twin(()=>{line([[0,-9],[19,-9],[13,9],[0,9]]);line([[11,-9],[11,-19],[18,-19],[18,-9]]);line([[10,10],[13,22]])});
        d(g,0,0,5,light);break;
      case 4: // falling star
        line([[0,-25],[6,-5],[24,0],[6,5],[0,25],[-6,5],[-24,0],[-6,-5],[0,-25]]);
        for(let k=0;k<4;k++){d(g,14,14,3,light);g.rotate(Math.PI/2)}break;
      case 5: // mountains
        line([[-23,15],[-7,-19],[8,15],[16,-6],[24,15],[-23,15]]);line([[-14,-3],[-7,1],[0,-3]]);d(g,14,-14,5,light);break;
      case 6: // grain
        line([[0,-23],[0,24]]);twin(()=>{for(const y of [-16,-4,8])line([[0,y+10],[12,y+3],[15,y-4]])});break;
      case 7: // fish
        line([[-15,0],[-5,-12],[10,-10],[23,0],[10,10],[-5,12],[-15,0],[-23,10],[-23,-10],[-15,0]]);
        d(g,11,0,3.6,light);line([[1,-10],[4,0],[1,10]]);break;
      case 8: // a bow
        line([[-20,15],[-16,-2],[-7,-11],[0,-8],[7,-11],[16,-2],[20,15],[-20,15]]);
        line([[0,23],[0,-22],[-6,-15],[0,-22],[6,-15]]);break;
      case 9: // lotus
        for(let k=0;k<6;k++){line([[0,7],[-7,15],[0,25],[7,15],[0,7]],2.9);g.rotate(Math.PI/3)}
        d(g,0,0,4,light);break;
      case 10: // horned ram
        twin(()=>{line([[0,20],[9,9],[9,-7],[0,-10]]);line([[9,-7],[15,-14],[23,-10],[23,0],[17,4],[16,-3]])});
        d(g,0,1,4,light);break;
      case 11: // a floodgate
        twin(()=>{line([[0,-20],[23,-6],[15,-6],[15,8]]);line([[0,-7],[6,-7],[6,6]])});
        for(const y of [8,18])line([[-22,y],[-9,y-3],[9,y+3],[22,y-3]]);break;
      case 12: // conifer
        line([[0,-24],[-17,-4],[-9,-4],[-22,11],[22,11],[9,-4],[17,-4],[0,-24]]);line([[0,1],[0,22]]);break;
      case 13: // wheel
        arc(g,20,light,3);for(let k=0;k<8;k++){g.rotate(Math.PI/4);line([[0,5],[0,21]],2.6)}d(g,0,0,6,light);break;
      case 14: // crescent
        arc(g,21,light,3.5,-.1,Math.PI*1.54);line([[2,-21],[-8,-9],[-6,2],[6,9],[21,-2]]);d(g,9,-10,7,light);break;
      case 15: // watch tower
        line([[-16,17],[16,17],[12,-4],[-12,-4],[-16,17]]);
        line([[-12,-4],[-21,-7],[0,-21],[21,-7],[12,-4]]);line([[-4,16],[-4,5],[4,5],[4,16]]);break;
      }
    });lettering.push(id)
  });
  return sets
}
