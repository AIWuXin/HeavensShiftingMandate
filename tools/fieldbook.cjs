'use strict';
// Sprites for the two scales of the atlas. Bake the glyphs at the same
// resolution as the other UI lettering so the runtime can filter them once.
module.exports=({art,text,pathLine,d,arc,gradient,lettering,label})=>{
  const sets={BookWords:[]};
  const gold='#ffda92',dim='#d6c8ae',paper='#fff1ce',jade='#a6dfce',ember='#ffac79',sky='#a8d8ef';
  const single=(id,s,size=36,ink=dim,gap=1,font='STKaiti')=>{
    const width=Math.ceil([...s].length*(size+gap)+14);
    label(id,s,width,size,gap,ink,font);lettering.push(id);sets.BookWords.push(id)
  };
  const many=(id,list,...args)=>{
    sets[id]=list.map((s,k)=>{const name=id+k;single(name,s,...args);return name})
  };
  many('CultureStory',[
    '低地宜耕，田畴围绕人烟铺开','河道串起沿岸的聚落与渡口',
    '聚落近矿，采冶随山脉展开','陆路通商，沿途聚落相接',
    '港埠沿海相望，舟船往来','聚落往来，渐成一方水土',
    '近旁有聚落，尚未形成稳定的文明联系','尚无可达集市，可往九州察看地势',
    '沿水而居，聚落散在河谷之间','海路连通此地与远方'
  ],38,paper);
  many('LocalGood',['附近有河溪','林木丰足','易垦平地多','近有矿脉','有集市可达','耕季较长','地处边远','沿海可望'],36,jade);
  many('BenefitReason',['河边可取水','周边有林木','适合开垦','近处可寻矿','沿路可通商','可耕时日多','远离聚落','临近海岸'],32,dim);
  many('SceneryKey',Array.from({length:10},(_,i)=>'F'+(i+1)),30,gold,0,'Georgia');
  for(const [k,v] of Object.entries({
    CultureLayer:'文明', AtlasIndex:'文明区', AreaIndex:'诸邦与诸州', GeoIndex:'山川地势', Unsettled:'文明区外',
    Inspect:'循迹', EndTrace:'收起', ReturnMap:'返回地图', AllSeats:'全邦', SeeTown:'查看诸邑',
    NewVillage:'新建聚落', Departed:'来处', FoundSite:'选定此地', Scenery:'赏景', RuledBy:'处关联聚落',
    WatchOnly:'仅供察看', CentralTown:'中心', LinkedTown:'关联', SingleTown:'处独立聚落', Roadside:'察看附近空地',
    ReferenceOnly:'依往来推定', OpenSurvey:'勘察', Assess:'开局评估', ConfirmArea:'新聚落选址', CheckTown:'这里已有聚落',
    AdjustMark:'返回选址', PlaceName:'意向区域', LegacyAt:'携带传承', LocalPack:'携行物资', Unaligned:'独立拓荒',
    LocationOf:'所在地', DateOf:'始居', NoOther:'聚落归属未明', StayHere:'仍在此处', Locating:'金标', TownMarket:'集市腹地',
    GradeAt:'当地估分',NoJoin:'不归附已有势力',NoKing:'未见明确归属', LightOf:'往来',TownAt:'聚落',OpenSeat:'邻近诸邦'
  }))single(k,v,37,['NewVillage','ConfirmArea','CheckTown','AtlasIndex','RuledBy','GeoIndex','AreaIndex','Assess'].includes(k)?gold:paper,2);
  for(const [k,v] of Object.entries({
    CheckNearby:'查看周边空地，或自行落标', ConfirmLater:'此处确定拓荒区域，营址留待乡土选择', NativeCraft:'沿用来处的技艺，按当地水土估分',
    Enroute:'跨出原文明区，仍保留来处的技艺',CrossHome:'来处与此地不同，所携技艺不变', LowerCraft:'此地条件不合，传承暂未降低难度',
    OnlyRating:'技艺随行', StartElsewhere:'请在城邑以外另选空地', FreeHover:'点旗察看，点地落标',
    LandSlide:'点地名察看地势', TownHint:'点聚落推近，返回察看全邦',NearHint:'只在空地新建聚落', EstimateTies:'据往来推定关联，未划定国界',
    SeeState:'点旗查看，以商路估算联系', OnlyTrade:'金线为集市腹地',TraceHint:'查看往来依据', Noroad:'查看地势',
    EmptyAtlas:'点选陆地，继续在区外拓荒', OldCraft:'传承和物资目前只影响开局估分', ChooseLand:'点选空地设立新聚落', InDistrict:'近旁可达集市',ScoreTip:'查看评估'
  }))single(k,v,32,jade);
  const types=['沃野农耕','河渠农耕','山地采冶','陆路商旅','港湾海贸'];
  many('Sustenance',types,43,paper,2);
  many('ModeLine',types,29,jade,1);
  many('Stages',['乡聚初联','城邑兴起','百工分业','商工繁盛'],42,gold,2);
  const crafts=['精耕细作','兴修水利','采矿冶铸','商队往来','操舟行船','林野采猎'];
  many('Heritage',crafts,40,paper,2);
  many('RecordCraft',crafts,31,jade,1);
  many('Cargo',['越冬口粮','农具良种','掘井器具','采掘工具','弓矢皮甲','筑堤木料'],40,paper,2);
  many('Knowhow',['易垦地多、耕季长时利于增产','沿河引水，减轻河滩水患','附近有矿脉，便于就地冶铸','集市可达，商队能够补给','海岸与大河利于行舟','林木越多，采猎越有利'],33,jade);
  many('CargoUse',['远离集市或生长期短时有用','适合易垦地多、耕季长的落点','在缺水的旱地更为有用','矿种越多，采掘越便利','防范野兽，守住争地要道','河滩易涝时能减轻水患'],33,jade);
  many('Customs',[
    '良田连片，近城便于售粮，也更容易与人争地。','诸邑沿水而居，河岸要兼看灌溉之利与洪水之险。',
    '山间有矿，寻一处既能采冶又能运粮的谷口。','商队往来频繁，沿驿路向外开拓可得邻邦补给。',
    '诸港以舟船相通，滨海定居还需另觅淡水。','此地在文明区外，近旁仍有集市可供往来。',
    '这里远离集市，越冬口粮和淡水都要自己筹措。'
  ],34,dim,0);
  many('RiskText',['天旱缺水，先备掘井器具。','生长期短，需留足越冬口粮。','河滩低洼，涨水时易受淹。','林野多兽，宜备弓矢防身。','人多地少，扩张余地有限。','山势高峻，耕作运输都费力。','离集市较远，粮运不易。','水土尚宜，周围有开垦的余地。'],34,paper);
  many('SourceNames',['大河','干流','溪涧','雨养','缺水','冰雪'],38,sky);
  many('OreNames',['铁','铜','锡','煤'],35,paper,0);
  many('RiskGrades',['低','中','高'],37,paper,1);
  many('Warmth',['严寒','寒凉','温和','炎热','酷热'],35,paper);
  many('Rainfall',['干旱','少雨','雨量适中','多雨'],33,sky);
  many('WaterReach',['岸边','近处','稍远'],34,dim);
  many('MainRisk',['缺水','耕季短','易涝','兽患','争地','陡坡','路远','较平稳'],34,paper);
  many('ListStage',['乡聚初联','城邑兴起','百工分业','商工繁盛'],29,gold,1);
  many('RecordTitle',['文明志','水土志','返回地图'],38,gold,2);
  many('Requirement',['水源','矿藏','土地','邻里','风险'],36,gold);
  many('RiskReq',['不限','洪患低','兽患低','争地少','三险皆低'],37,paper);
  many('RelaxHint',['水源','矿藏','土地','邻里','风险'].map(s=>'放宽「'+s+'」条件可找到落点'),31,jade,0);
  single('LocalHeight','海拔',35,dim);
  many('WaterReq',['不限','河溪可用','临近干流','有水少涝','濒临海岸'],37,paper);
  many('MineReq',['不限','任一矿脉','铁矿','铜矿','锡矿','煤矿'],37,paper);
  many('FarmReq',['不限','易垦 ≥ 65%','林木 ≥ 50%','耕季 ≥ 9 个月'],37,paper);
  many('TradeReq',['不限','集市可达','集市边地','文明区外','本文明区'],37,paper);
  single('SameRegion','本区荒野',37,paper);
  single('OutsideGroup','区外',35,jade);
  single('GroupSuffix','文明区',29,jade,1);
  many('Contribution',['传承','物资'],34,dim);
  many('ScoreRow',['天地基准','水土与邻里','技艺传承','携行物资','预估难度'],37,dim);
  many('GaugeLabels',['聚落规模','长期往来','定居积累'],35,dim);
  many('Ranking',['甲','乙','丙'],35,gold);
  const field=(id,s)=>single(id,s,35,dim);
  for(const [id,s] of Object.entries({
    CivKind:'文明类型',CivLevel:'文明水平',CivOutside:'区外聚落',StateWild:'散居荒野',FreeTitle:'自由开拓',
    CustomTitle:'技艺传承',PackTitle:'携行物资',PeriodTitle:'生长期',
    Moisture:'水源',Copse:'林木',Orefield:'矿藏',Till:'易垦',Moons:'个月',RiskTitle:'首要风险',
    SourceLabel:'淡水',ForestPct:'林木占比',Cropland:'易垦平地',Temperature:'气候',Flood:'洪患',
    Animals:'兽患',Crowd:'争地',Influence:'周边势力',RouteAccess:'集市',
    Impact:'难度',AgeMean:'平均定居',Links:'长期商路',YearUnit:'年',
    Mined:'近矿聚落',WetTowns:'沿河聚落',Trail:'陆路',SailingRoutes:'海路',Fluvial:'河运',MarkPlace:'首邑',
    Booking:'记下此地',SwitchSite:'交换两地',ForgetSite:'清除',LocateShort:'定位',SearchAction:'搜寻附近',ResetChoices:'重置'
  }))field(id,s);
  single('FolioC','C',33,gold,0,'Georgia');
  single('FolioR','R',33,gold,0,'Georgia');
  single('FolioF','F',33,gold,0,'Georgia');
  single('FindGround','按条件寻址',39,paper,2);
  single('FindClose','返回地图',39,paper,2);
  single('LookAround','从金标附近找出至多三处落点',32,dim);
  single('ScanPrompt','可同时指定多项条件',34,jade);
  single('ScanNote','点击候选地移动金标',33,dim);
  single('ScanEmpty','未找到合适的落点',36,gold);
  single('TryAgain','可放宽条件或移到别处再搜',32,dim);
  single('CompareHelp','先记下一处，再点别处对照',31,jade);
  single('OtherSpot','移动金标即可对照',32,jade);
  single('SavedHere','已记下这里，移动金标可对照',31,jade);
  single('CurrentSpot','当前落点',34,gold);
  single('SavedSpot','已记地点',34,jade);
  single('CompareLegend','当地与传承',35,dim);
  single('SeatOnly','近旁仅有零散聚落',35,paper);
  single('EmptyLand','尚无常设集市',35,paper);
  single('OwnMeans','可凭乡里旧法在此开拓',33,jade);
  single('HeritageHeading','择一门技艺传承',39,gold);
  single('CargoHeading','择一份携行物资',39,gold);
  single('AfterChoice','选后难度',34,gold);
  single('ScoreHeading','开局难度',39,gold);
  single('LandReport','勘察水土',42,paper,3);
  single('MatchReports','对照两地',42,paper,3);
  single('TotalTowns','聚落',33,dim);
  single('TotalProvs','州',33,dim);
  single('LegacyBenefit','传承',33,jade);
  single('FoodSeason','耕季',35,dim);
  single('OutsideTitle','尚无文明区',41,paper);
  single('HomeCraft','乡里旧法',42,gold);
  single('NaturalScale','青圈标出周边矿点与最近取水处',30,dim,0);
  single('ReferenceKey','记',33,'#102126');
  single('OutsideCraft','采猎与耕种可凭旧法传授',32,dim);
  single('MapName','地名',35,dim);
  single('NoneKnown','未见矿脉',31,dim);
  single('Fewer','收起详情',39,paper);
  single('EarlyTowns','处聚落',35,dim);
  single('NewTowns','年始有聚落',35,dim);
  single('Today','如今',35,dim);
  single('CropHint','易垦',29,jade);
  single('CloseChoices','收起选项',39,paper);
  const list=(id,n,paint)=>{
    sets[id]=Array.from({length:n},(_,i)=>{const name=id+i;paint(name,i);return name})
  };
  // Copperplate miniature at the head of each cultural description.
  // Mounts, riverbank, horizon and the foreground occupation are separate
  // planes. All coordinates are local to the roundel.
  list('Etching',6,(id,i)=>{
    art(id,252,252,(g,w,h)=>{
      const ink='#0b1c24',lit='#ffe09a',old='#ac7844',j='#74ad9f';
      const ln=(pts,c=lit,b=2)=>pathLine(g,pts,c,b);
      const shape=(pts,c,edge,b=1.6)=>{pathLine(g,pts,c,1,true);if(edge)ln([...pts,pts[0]],edge,b)};
      const disc=(x,y,r,c)=>{g.beginPath();g.arc(x,y,r,0,2*Math.PI);g.fillStyle=c;g.fill()};
      const ring=(x,y,r,c,b)=>{g.save();g.translate(x,y);arc(g,r,c,b);g.restore()};
      g.lineJoin='round';g.lineCap='round';
      const sky=['#544532','#384f4f','#624538','#624939','#2d5158','#384a47'][i];
      disc(0,0,113,'#091622');
      g.save();g.beginPath();g.arc(0,0,105,0,2*Math.PI);g.clip();
      g.fillStyle=gradient(g,0,-100,0,96,[[0,'#182531'],[.56,sky],[1,'#0d2226']]);
      g.fillRect(-112,-112,224,224);
      for(let k=0;k<41;k++){const y=-99+k*4;ln([[-110,y],[110,y]],'#e6b96915',1)}
      const sx=i===4?-47:41;
      disc(sx,-53,24,'#ffc369');
      for(let t=0;t<18;t++){const u=t*Math.PI/9;ln([[sx+27*Math.sin(u),-53+27*Math.cos(u)],[sx+31*Math.sin(u),-53+31*Math.cos(u)]],lit,1)}
      for(const [x,y] of [[-70,-65],[-16,-53],[47,-72],[65,-43]]){
        ln([[x-24,y],[x,y],[x+5,y-4],[x+21,y-4]],'#e7c990ab',1.9);
        ln([[x+2,y+5],[x+30,y+5]],'#edcf9078',1.5)
      }
      for(let k=0;k<2;k++)for(const x of [-102,-57,18,72,122]){
        const x0=x-26*k,y=-48+23*k+7*Math.cos(.06*x+3*k+i);
        shape([[x0-76,8+24*k],[x0-15,y+11],[x0-7,y+9],[x0,y],[x0+15,y+18],[x0+21,y+19],[x0+64,24+22*k]],k?'#152d30':'#355453');
        ln([[x0-49,y+35],[x0-15,y+11],[x0-7,y+9],[x0,y],[x0+12,y+14]],k?'#89ab90':'#acc198',1.7);
        for(let a=0;a<5;a++)ln([[x0+3*a,y+8+4*a],[x0-11+3*a,y+29+4*a]],'#dbc5855e',1)
      }
      shape([[-110,21],[-59,8],[0,17],[85,5],[110,13],[110,113],[-110,113]],ink);
      for(let k=0;k<15;k++){
        const y=14+6*k,x=-66+104*Math.sin(k*7.);
        ln([[x,y],[x+16+k%6*4,y]],k%3?'#76ad9b99':old,1.7)
      }
      const pine=(x,y,height)=>{
        ln([[x,y],[x,y-height]],old,1.9);
        for(let n=0;n<3;n++){
          const s=height*(.13+n*.027),t=y-height+n*.23*height;
          shape([[x-s,t+height*.36],[x,t],[x+s,t+height*.36],[x,t+height*.29]],ink);
          ln([[x-s,t+height*.35],[x,t],[x+s*.78,t+height*.28]],j,1.6)
        }
      };
      const hut=(x,y,s)=>{
        g.save();g.translate(x,y);g.scale(s,s);
        shape([[-23,0],[-23,-25],[21,-25],[21,0]],ink,old,2);
        shape([[-35,-23],[-20,-29],[0,-46],[20,-29],[35,-23],[25,-20],[-26,-20]],'#604331',lit,2);
        for(let n=-2;n<=2;n++)ln([[n*4,-36],[n*11,-24]],old,1.5);
        ln([[-24,0],[24,0]],lit,2);g.fillStyle=lit;g.fillRect(8,-14,6,8);
        g.restore()
      };
      if(i===0){
        hut(38,14,.92);hut(-5,16,.57);pine(72,9,52);
        for(let n=0;n<7;n++){
          const y=22+n*10;
          ln([[-108,y+8],[-38+n*5,y],[65-n*4,y+1],[110,y-7]],n%2?j:old,3);
          ln([[-95,y+12],[-42+n*5,y+4],[65-n*4,y+5]],lit,1)
        }
        for(let n=-1;n<=1;n++){
          const x=-33+19*n,y=-34+22*Math.abs(n);ln([[-34,92],[x,24],[x-2,y]],lit,2);
          for(let k=0;k<5;k++)for(const s of [-1,1])shape([[x-1,y+11*k],[x+s*6,y-8+11*k],[x+s*8,y-18+11*k],[x,y-9+11*k]],k%2?lit:'#d79f55')
        }
      }else if(i===1){
        hut(48,16,.83);pine(78,16,50);
        ln([[-106,-6],[-90,-3],[-55,-5],[-16,6]],lit,3);ln([[28,33],[63,30],[92,33]],old,5);
        for(const x of [34,56,77])ln([[x,33],[x-3,59]],old,4);
        g.save();g.translate(-16,8);
        ring(0,0,49,ink,10);ring(0,0,49,lit,3.4);ring(0,0,42,old,2.6);
        for(let k=0;k<14;k++){
          g.rotate(Math.PI/7);ln([[0,3],[0,50]],ink,6);ln([[0,3],[0,50]],lit,2.6);
          shape([[-1,44],[16,48],[16,53],[-1,49]],'#df9956',lit,1.7)
        }
        disc(0,0,8,ink);ring(0,0,9,lit,3);g.restore();
        for(const x of [-49,16])ln([[-16,8],[x,65]],old,4);
        for(let n=0;n<5;n++)ln([[-92+6*n,62+7*n],[-26,56+7*n],[29,64+7*n],[82,55+7*n]],n%2?lit:j,2);
      }else if(i===2){
        for(const x of [-30,33]){
          const y=x<0?-57:-20;
          shape([[x-25,57],[x-16,y],[x+13,y],[x+26,57]],'#694334',lit,2.8);
          for(let t=0;t<5;t++)ln([[x-16,y+t*10],[x+12,y+t*10+3]],old,2);
          ln([[x-20,y],[x+21,y]],lit,5);
          shape([[x-9,54],[x-9,32],[x,21],[x+9,32],[x+9,54]],'#ff9e4d',ink,2);
          ln([[x,y-5],[x+6,y-17],[x-5,y-26],[x,y-40]],'#ffa563',4);
          ln([[x-8,52],[x+25,61],[x-2,74]],lit,3)
        }
        for(let k=0;k<9;k++)d(g,-75+k*17,62+15*Math.sin(k),8+k%3*3,k%2?old:j)
      }else if(i===3){
        hut(64,2,.53);pine(-86,14,62);
        for(let n=0;n<6;n++)ln([[-108,63+n*6],[-33,44+n*5],[98,34+n*4]],n%2?old:'#7a7561',1.8);
        shape([[-63,21],[-60,-17],[-46,-31],[-20,-33],[2,-22],[12,16]],'#9d6236',lit,3);
        for(let n=0;n<4;n++)ln([[-52+17*n,-21],[-48+17*n,14]],'#f5c479',2);
        ln([[-73,19],[17,19],[64,27]],lit,5);
        for(const x of [-50,-3]){
          disc(x,38,18,ink);ring(x,38,18,lit,3);
          for(let k=0;k<10;k++)ln([[x,38],[x+16*Math.cos(k*.628),38+16*Math.sin(k*.628)]],old,1.9);
        }
        shape([[19,10],[46,10],[60,-16],[76,-12],[82,-4],[65,-2],[62,20],[24,28]],'#935d3d',lit,2);
        for(const x of [29,56])for(const s of [-1,1])ln([[x,21],[x+s*9,45]],lit,2.8)
      }else if(i===4){
        hut(-70,12,.41);
        for(let k=0;k<2;k++){
          const x=k?-34:8,y=k?24:11,s=k?.61:1.;
          g.save();g.translate(x,y);g.scale(s,s);
          ln([[0,15],[0,-83]],lit,4);
          shape([[0,-77],[21,-84],[13,-76],[22,-72],[0,-70]],'#ca6b3d');
          shape([[5,-65],[46,-46],[54,-8],[6,1]],'#be7840',lit,2);
          for(let m=0;m<5;m++)ln([[6,-61+m*13],[45+m*2,-46+m*9]],'#ffe3a1',2);
          shape([[-7,-57],[-43,-9],[-7,1]],'#82a69a',lit,2);
          shape([[-56,4],[-29,11],[14,9],[62,0],[39,24],[-33,26]],'#502c22',lit,3);
          ln([[-32,18],[37,16]],old,2);
          g.restore()
        }
        for(let k=0;k<7;k++){
          const x=-84+24*k;ln([[x,45],[x+12,41],[x+24,45]],j,3);
          ln([[x-12,58],[x,53],[x+12,58]],lit,2)
        }
      }else{
        for(let n=-3;n<=3;n++)pine(n*28,30+9*Math.cos(n),73+21*Math.sin(n*13));
        for(let k=0;k<5;k++)ln([[-90,36+7*k],[0,40+7*k],[67,24+7*k]],j,1.6);
        hut(-18,49,.75)
      }
      g.restore();ring(0,0,106,'#ffe3a2',2.2);ring(0,0,111,'#ad7945',1.7);ring(0,0,116,'#b4834e90',1.2);
      for(let k=0;k<40;k++){g.rotate(Math.PI/20);d(g,0,115,k%10?1.65:7,k%10?old:lit)}
    });lettering.push(id)
  });
  // Four deposits have distinct profiles as well as different colours.
  list('Vein',4,(id,i)=>{
    art(id,60,60,g=>{
      const shades=[['#543633','#b77352','#ffcf9e'],['#1e4a45','#43988b','#b8ecd4'],['#414b63','#8393b3','#e2eeff'],['#151823','#353846','#9099ab']][i];
      const b=[[[-21,12],[-17,-11],[0,-21],[20,-6],[18,14],[-3,20]], [[-22,9],[-16,-6],[-11,-6],[-8,-20],[5,-23],[9,-3],[18,-13],[22,11],[7,19]], [[-23,10],[-19,-5],[-11,-7],[0,-24],[15,-15],[22,10],[5,19],[-11,16]], [[-23,12],[-21,-3],[-9,-15],[6,-16],[22,1],[18,13],[0,18]]][i];
      pathLine(g,b,shades[0],1,true);pathLine(g,[...b,b[0]],'#0d1523',8);
      pathLine(g,[...b,b[0]],i===3?'#ffddae':'#f7d08a',2.3);
      if(i===1){
        for(const x of [-13,0,14]){
          const y=x===0?-18:-3;
          pathLine(g,[[x-5,8],[x-5,y+2],[x,y-4],[x+4,y],[x+3,10]],shades[1],1,true);
          pathLine(g,[[x-4,8],[x-3,y+3],[x+2,y]],shades[2],2.9)
        }
      }else{
        pathLine(g,[...b.slice(0,3),[2,-1],[-6,8]],shades[2],1,true);
        pathLine(g,[[2,-2],b[3],[12,12],[-6,13]],shades[1],1,true);
        pathLine(g,[[-8,12],[2,0],b[3]],shades[0],1.8)
      }
    })
  });
  list('BookIcon',7,(id,i)=>{
    art(id,64,64,g=>{
      g.lineCap='round';g.lineJoin='round';
      const line=(p,c=gold,b=3)=>pathLine(g,p,c,b);
      if(i===0){
        g.beginPath();g.moveTo(0,-24);g.bezierCurveTo(-2,-17,-18,1,-15,12);g.bezierCurveTo(-9,32,18,22,16,7);g.bezierCurveTo(15,-1,3,-20,0,-24);
        g.fillStyle='#275465';g.fill();g.strokeStyle=sky;g.lineWidth=3.3;g.stroke();
        line([[-9,5],[-8,11],[-3,15]],sky,2.5);
      }else if(i===1){
        line([[0,24],[0,-21]],gold,3.5);
        for(let y=-14;y<14;y+=10)for(let s of [-1,1])line([[0,y+11],[13*s,y+3],[16*s,y-6],[6*s,y-1],[0,y+9]]);
      }else if(i===2){
        line([[0,24],[0,9]],jade);line([[-21,14],[-9,-1],[-15,-1],[-5,-13],[-9,-13],[0,-24],[9,-13],[5,-13],[15,-1],[9,-1],[21,14],[-21,14]],jade);
      }else if(i===3){
        arc(g,11,gold,3);for(let n=0;n<8;n++){g.rotate(Math.PI/4);line([[0,17],[0,23]])}
      }else if(i===4){
        line([[-22,18],[-5,-15],[6,9],[14,-5],[24,18],[-22,18]]);line([[-11,-3],[-5,1],[0,-4]]);
      }else if(i===5){
        line([[-22,0],[0,-22],[22,0],[0,22],[-22,0]],ember);line([[0,-10],[0,3]],ember,4);d(g,0,11,3.5,ember);
      }else{
        line([[-22,2],[0,-17],[22,2],[16,2],[16,18],[-16,18],[-16,2],[-22,2]],jade);
        line([[-4,18],[-4,6],[4,6],[4,18]],jade)
      }
    });lettering.push(id)
  });
  art('OpalMark',80,80,g=>{
    arc(g,30,jade,3);arc(g,25,'#082739',3);
    for(let k=0;k<4;k++){g.rotate(Math.PI/2);d(g,0,31,5,'#ffdd8d')}
  });
  art('ScoutTag',72,72,g=>{
    const row=[[-31,0],[0,-31],[31,0],[0,31],[-31,0]];
    pathLine(g,row,'#0d2231',1,true);pathLine(g,row,'#191319',7);pathLine(g,row,gold,2.7)
  });
  art('MemoMark',72,72,g=>{
    const row=[[-31,0],[0,-31],[31,0],[0,31],[-31,0]];
    pathLine(g,row,jade,1,true);pathLine(g,row,'#0c1a28',6)
  });
  art('FolioWash',32,340,(g,w,h)=>{
    g.fillStyle=gradient(g,0,-h/2,0,h/2,[[0,'#152532'],[.36,'#0a1926'],[1,'#060f1b']]);
    g.fillRect(-w/2,-h/2,w,h)
  });
  for(const [id,col] of Object.entries({MintBar:'#83c2b1',ScarletBar:'#de8861',SoftBar:'#efe0b540'}))
    art(id,10,10,g=>{g.fillStyle=col;g.fillRect(-5,-5,10,10)});
  return sets
}
