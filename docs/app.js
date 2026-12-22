'use strict';
const $ = id => document.getElementById(id);
const repo = 'https://github.com/justmiku39/first-snow-ep15';
const maps = {dojo:'道场',rooftop:'屋顶',bamboo:'竹林',bridge:'断桥',dock:'码头',tower:'高塔',harbor4:'港口',temple4:'古寺',arena4:'演武场',crown6:'王冠庭院'};
const skills = {blink:'瞬身',chain:'锁链',wave:'气功波',counter:'架势反击',rush:'突进斩',mine:'地雷'};
const contexts = {duel:'单挑',ffa:'四人战',raid:'上山',boss:'守擂',show:'强手加赛'};
const fmt = v => Number(v).toLocaleString('en-US');
const pct = a => (a*100).toFixed(1)+'%';
const pts = a => ((a>0?'+':'')+a.toFixed(1)).replace('-','−');
const wdl = r => fmt(r.w)+' 胜　'+r.d+' 平　'+fmt(r.l)+' 负';
const safe = x => String(x).replace(/[&<>"']/g,z=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[z]));
const meter = x => '<span class="meter '+(x<.5?'losing':x<.7?'medium':'')+'"><b style="width:'+(100*x)+'%"></b></span>';
const subrank = field => 1+data.ranking.ranking.filter(n=>data.ranking.players[n][field]>data.ranking.players[data.entry][field]).length;
const makeMetric = (label,n,unit,note) => '<div class="metric"><span>'+label+'</span><strong>'+n+'<sup>'+unit+'</sup></strong><small>'+note+'</small></div>';
let data,selected='gptfull',all=[],visible=[],page=0,epoch=0;
async function decodeJson(s) {
 const bytes=Uint8Array.from(atob(s),c=>c.charCodeAt(0));
 const stream=new Blob([bytes]).stream().pipeThrough(new DecompressionStream('gzip'));
 return JSON.parse(await new Response(stream).text());
}
function notify(label){$('notice').textContent=label;$('notice').hidden=false;setTimeout(()=>$('notice').hidden=true,4500)}
function choices(obj,top){return '<option value="">'+top+'</option>'+Object.entries(obj).map(([k,v])=>'<option value="'+safe(k)+'">'+safe(v)+'</option>').join('')}
function nameOf(k){return data.title[k]||k}
function sortTable(){
 const key=$('sort').value,b=data.ranking;
 const ns=[...b.ranking];const ids=newcomers();
 if(key==='rate')ns.sort((a,c)=>(data.vs[c]?.rate??-1)-(data.vs[a]?.rate??-1));
 else ns.sort((a,c)=>b.players[c][key]-b.players[a][key]);
 $('table').innerHTML=ns.map((k,i)=>{
    const q=b.players[k],m=k===data.entry,r=data.vs[k];
    const rank=m&&key==='rate'?'—':i+1;
    if(!belongs(k))return '';
    const tag=m?'<b>初雪　✦</b>':'<button title="'+safe(nameOf(k))+'">'+safe(nameOf(k))+'</button>'+(ids.has(k)?'<span class="chipNew">新增</span>':'');
    return '<tr data-id="'+safe(k)+'" class="'+(m?'mine':selected===k?'active':'')+'"><td>'+rank+'</td><td>'+tag+'</td><td>'+pts(q.rating)+'</td><td>'+pts(q.duel_rating)+'</td><td>'+pts(q.ffa_rating)+'</td><td>'+(r?meter(r.rate)+pct(r.rate):'—')+'</td></tr>';
 }).join('');
}
function focusDuel(){
 const z=data.vs[selected];if(!z)return;
 const opts=data.ranking.ranking.filter(k=>data.vs[k]&&belongs(k)).map(k=>'<option value="'+safe(k)+'" '+(k===selected?'selected':'')+'>'+safe(nameOf(k))+'</option>').join('');
 const items=Object.entries(z.maps).map(([m,r])=>'<div class="map-line" title="'+wdl(r)+'"><span>'+(maps[m]||safe(m))+'</span>'+meter(r.rate)+'<b>'+pct(r.rate)+'</b></div>').join('');
 const seats=Object.entries(z.seats).map(([s,r])=>'<span title="'+wdl(r)+'">'+safe(s)+' 号位　<b>'+pct(r.rate)+'</b></span>').join('');
 const four=data.fresh?.mixed?.[selected];
 const extra=four?'<div class="mixedLine"><b>验证赛同场 '+four.n+' 次</b><span>混战得分比对方高 '+four.w+' 次，同分 '+four.d+' 次，低 '+four.l+' 次。</span></div>':'';
 const previous=SNOW.find(x=>x.version===({v4:'v3',v3:'v2',v2:'v1'})[data.version]);
 const v1=previous?.vs[selected];
 let compare='';
 if(v1&&data.version!=='v1'){
    const delta=100*(z.rate-v1.rate);
    compare=({v4:'31 席初次复测 ',v3:'21 席版 ',v2:'初版 '})[data.version]+pct(v1.rate)+'，'+(Math.abs(delta)<.05?'得分率持平。':(delta>0?'提高 ':'降低 ')+Math.abs(delta).toFixed(1)+' 个百分点。');
 }
 $('duel').innerHTML='<div class="description"><span class="sub">初雪对阵</span><select id="rival" aria-label="切换对手">'+opts+'</select></div>'+
   '<h3>'+safe(nameOf(selected))+'</h3><div class="total"><strong>'+pct(z.rate)+'</strong><span>'+wdl(z)+'</span></div>'+
   '<p class="muted">初雪单挑得分率　·　对方常用'+safe(skills[z.skill]||z.skill)+'</p>'+
   '<h4>六张地图</h4>'+items+'<h4>换边结果</h4><div class="seats">'+seats+'</div>'+
   '<p class="muted tail">'+compare+'这组平均用时 '+z.seconds.toFixed(1)+' 秒，打满时间 '+z.clock+' 局。</p>'+extra+
   '<button class="jump" id="goMatches">查看 '+z.n+' 局单挑记录　↓</button>';
 $('rival').onchange=e=>{selected=e.target.value;sortTable();focusDuel()};
 $('goMatches').onclick=()=>showGroup('duel',selected);
}
$('table').onclick=e=>{
 const id=e.target.closest('tr')?.dataset.id;
 if(!id||!data.vs[id])return;
 selected=id;sortTable();focusDuel();
 if(window.innerWidth<=1050)$('duel').scrollIntoView({block:'center'});
};
$('sort').onchange=sortTable;
function displayScores(){
 const d=data,b=d.ranking,p=b.players[d.entry],du=d.group.duel,ff=d.group.ffa,full=d.vs.gptfull;
 $('versions').innerHTML=SNOW.map(x=>'<button data-version="'+safe(x.version)+'" aria-pressed="'+(x===data)+'">'+safe(x.name)+'</button>').join('');
 $('scope').textContent=fmt(d.n)+' 局本地实测　·　'+(b.ranking.length-1)+' 位对手　·　单步 10 ms';
 $('scores').innerHTML=makeMetric('综合排名',p.rank,'/ '+b.ranking.length,'实力值 '+pts(p.rating))+
    makeMetric('单挑得分率',pct(du.rate),'',wdl(du))+
    makeMetric('对 GPT-6.3 两小时版',full.w,'胜 / '+full.n+' 局',full.d+' 平　'+full.l+' 负　·　双方换边')+
    makeMetric('四人战独占第一',ff.w,'/ '+ff.n+' 局','平均第 '+ff.place.toFixed(2)+' 名　·　场均 '+ff.kills.toFixed(2)+' 击杀');
 $('readSource').href=repo+'/blob/main/'+d.source;
 $('download').href=repo+'/raw/refs/heads/main/results/'+d.version+'/matches.jsonl.gz';
 $('dataLink').href=repo+'/raw/refs/heads/main/results/'+d.version+'/ranking.csv';
 const scope=d.version==='v1'?'初版在首次对阵节目选手前封存。':b.ranking.length>21?'保留 30 席榜的 '+fmt(b.raw)+' 局历史记录，加入初雪的 '+fmt(b.extra)+' 局。下方两组百分比均为单挑得分率。':'此版本使用已公开的对手进行训练和调试。';
 $('methodHint').innerHTML=scope+'开发不限时，成绩为独立扩展榜，不计入官方榜单。<a href="#method">计分方法与限制</a>';
 $('tableContext').textContent='点选对手查看换边和分地图成绩。单挑胜计 1 分，平计 0.5 分，负计 0 分。'+(b.ranking.length>21?'筛选后保留全榜名次。':'');
 const ci=p.rank_ci95;
 const interval=ci?(ci[0]===ci[1]?'综合名次的 95% 区间上下界都是第 '+ci[0]+' 名。':'综合名次的 95% 区间为第 '+ci[0]+' 至 '+ci[1]+' 名。'):'';
 const gap=b.gaps.find(g=>g.higher===d.entry||g.lower===d.entry);
 let comparison='';
 if(gap){
   const ahead=gap.higher===d.entry;
   const vs=nameOf(ahead?gap.lower:gap.higher);
   comparison='综合分'+(ahead?'领先':'落后')+' '+vs+' '+gap.diff.toFixed(2)+' 分。';
   if(gap.ci95&&gap.within_error)comparison+='两者的分差区间包含零，换一组地图可能改变名次。';
 }
 $('interval').textContent='单挑第 '+subrank('duel_rating')+'，四人战第 '+subrank('ffa_rating')+'。两个分项各占一半。按地图重抽样 '+fmt(b.boot)+' 次，'+interval+comparison+'这些结果只适用于本次阵容和地图。';
 const describe={boss:['初雪当 Boss','对阵 Opus 5.6、Helium 和 DeepSeek。初雪平均剩余 '+Math.round(d.group.boss?.hp||0)+' 点生命。'],raid:['组队挑战两小时版 GPT','与 Opus 5.6、Helium 合作，初雪接替 DeepSeek 上场。按全队胜负计。'],show:['四人自由混战','和两小时版 GPT、Opus 5.6、DeepSeek 同场。初雪平均第 '+(d.group.show?.place||0).toFixed(2)+' 名。']};
 $('extraCards').innerHTML=Object.entries(describe).filter(([k])=>d.group[k]).map(([k,[label,desc]])=>{
    const r=d.group[k];
    return '<article class="panel"><span class="sub">'+contexts[k]+'　/　'+r.n+' 局</span><h3>'+label+'</h3><strong>'+r.w+' <small>'+(k==='show'?'次独占第一，'+r.d+' 次并列第一':'胜　'+r.d+' 平　'+r.l+' 负')+'</small></strong><p>'+desc+'</p><button class="jump" data-mode="'+k+'">逐局查看　↘</button></article>';
 }).join('');
 $('extras').hidden=!$('extraCards').children.length;
 const intro=d.version==='v1'?'初版使用自己的对局和陪练回放。开发前已知道视频概况和公开榜单。程序封存后才检出节目选手和赛时隐藏的地图。':'开放优化版用真实对手的对局训练和调试。对手、地图及部分种子都已公开，结果不属于盲测。没有按显示名选择策略。';
 const count=d.faults[d.entry]||0;
 const desc=[
   ['初雪如何做决定',intro+' 每秒有 30 个决策步。程序用自己的历史与六帧前的敌方画面重建局面，借动作预测网络估计不同走法，再用原引擎试走。价值网络估计推演结束后还会损失多少生命。训练使用本机 RTX 4060 Laptop GPU，实战仅使用 CPU，权重以 8 位整数装进源码。'],
   ['哪些对局进入榜单','历史数据保留 '+fmt(b.raw)+' 局，本次另加 '+fmt(b.extra)+' 局个人赛。每个对手都在 6 张单挑地图上用 20 个种子打两边，各 240 局。'+(d.ffaNote||'四人战保留两小时版 GPT 原来所在 672 场的对手、地图、种子和座位，由初雪替入再打。')+'计算时仍然保留原有的历史比赛，额外组队或同场加赛不进入个人分。'],
   ['为什么赢了更多局，有时分数仍然低？','四人战的第 1 至 4 名依次得 3、2、1、0 分，并列平分。每击杀再加 1 分，然后按总分两两比较。原项目分别用 Bradley–Terry 模型拟合单挑和四人战，用两者的平均分排序。整组对手的结果都会影响分数。'],
   ['时间、故障和核验','启动和第 0 步各有独立预算。常规单步最高 '+d.maxms.toFixed(3)+' ms。初雪有 '+count+' 局出现故障，所有参赛者合计 '+d.faultgames+' 局有故障，完整榜保留原判。'+(d.clean?'剔除有故障的新增场次，初雪综合第 '+d.clean.rank+'。':'')+(d.auditNote||'')+'部分对手会按机器速度调整搜索量，重打不保证每一帧都相同。'],
   ['源码与数据','选手是一个 '+fmt(d.size)+' 字符的 C++17 文件，上限 262,144 字符。所有统计按初雪视角展示。精选回放只含本地对战的状态和事件，图形由本项目独立绘制。源码 SHA-256（LF）',d.sha]
 ];
 if(d.matchNote)desc.splice(2,0,['值得关注的交手',d.matchNote]);
 if(d.sensitivity)desc.splice(3,0,['计时故障与复测',d.sensitivity]);
 if(d.fresh)desc.splice(4,0,['额外测试如何安排',d.fresh.note]);
 $('about').innerHTML=desc.map(([q,p,h])=>'<details><summary>'+q+'</summary><p>'+safe(p)+'</p>'+(h?'<code>'+safe(h)+'</code>':'')+'</details>').join('');
}
function showGroup(mode='',op=''){
 $('mode').value=mode;$('op').value=op;$('map').value='';$('issue').value='';$('seat').value='';$('outcome').value='';apply();
 $('logbook').scrollIntoView({block:'start'});
}
$('reset').onclick=()=>showGroup();
$('extraCards').onclick=e=>{const k=e.target.dataset.mode;if(k)showGroup(k)};
function apply(){
 const k=$('mode').value,n=$('op').value,m=$('map').value,s=$('seat').value,r=$('outcome').value,issues=$('issue').value;
 visible=all.filter(g=>(!k||k===g[1])&&(!n||g[4].includes(n))&&(!m||m===g[2])&&(!s||s===String(g[5]))&&(!r||r===String(g[6]))&&(!issues||Boolean(g[12]||g[14])===(issues==='fault')));
 page=0;paintLog();
}
function paintLog(){
 const size=10,tot=visible.length,num=Math.max(1,Math.ceil(tot/size));
 page=Math.min(num-1,Math.max(0,page));
 $('records').innerHTML=visible.slice(page*size,page*size+size).map(g=>{
   let [id,k,m,seed,who,seat,val,pl,hp,kill,dmg,t,bad]=g;
   const group=['ffa','show'].includes(k),others=who.filter(i=>i!==data.entry).map(i=>nameOf(i).replace('DeepSeek V4.1 Flash','DeepSeek').replace('GPT-6.3 · ','GPT '));
   const label=group?(val===.5?'并列':'')+'第 '+pl+' 名':val===1?'胜':val===0?'负':'平';
   const link=data.clips.findIndex(c=>c.id===id);
   const identifier=link<0?safe(id):'<button data-clip="'+link+'" title="播放精选局">'+safe(id)+' ▶</button>';
   const fault=(bad||g[14])?'<span class="anyfault" title="'+(bad?'初雪出现故障':'对手出现故障')+'"> *</span>':'';
   return '<tr'+(link>=0?' data-clip="'+link+'"':'')+'><td>'+identifier+fault+'</td><td>'+contexts[k]+'</td><td>'+safe(others.join(' / '))+'</td><td>'+safe(maps[m]||m)+'</td><td>'+seed+'</td><td>'+seat+'</td><td class="'+(val===1?'win':val===0?'loss':'')+'">'+label+'</td><td>'+hp+'</td><td>'+kill+'</td><td>'+(t/30).toFixed(1)+' s</td></tr>';
 }).join('')||'<tr><td colspan="10" style="padding:24px;text-align:center">这一组没有对局，请更换筛选条件。</td></tr>';
 $('num').textContent='共 '+fmt(tot)+' 局　·　胜出 '+fmt(visible.filter(g=>g[6]===1).length)+' 局';
 $('page').textContent=(page+1)+' / '+num;$('prev').disabled=page===0;$('next').disabled=page===num-1;
}
$('prev').onclick=()=>{page--;paintLog()};$('next').onclick=()=>{page++;paintLog()};
for(const k of ['mode','op','map','seat','outcome','issue'])$(k).onchange=apply;
async function loadVersion(id){
 const lock=++epoch;
 data=SNOW.find(v=>v.version===id)||SNOW[0];all=[];
 if(!data.vs[selected])selected='gptfull';
 $('mode').innerHTML=choices(Object.fromEntries(Object.entries(contexts).filter(([k])=>data.group[k])),'全部模式');
 $('op').innerHTML=choices(Object.fromEntries(data.ranking.ranking.filter(k=>k!==data.entry).map(k=>[k,nameOf(k)])),'全部对手');
 $('map').innerHTML=choices(maps,'全部地图');$('outcome').value='';$('seat').value='';$('issue').value='';
 $('logHelp').textContent='记录 '+fmt(data.n)+' 局。余血、座位和击杀均指初雪。标 ▶ 的局号可播放，* 代表该局初雪或对手出现过故障。';
 renderGroups();displayScores();sortTable();focusDuel();apply();renderClips();
 try{let ix=await decodeJson(data.ix);if(lock!==epoch)return;all=ix;apply()}
 catch(e){notify('无法读取记录，请用新版 Chrome、Edge、Firefox 或 Safari 打开。')}
}
$('versions').onclick=e=>{const k=e.target.dataset.version;if(k&&k!==data.version){if(location.protocol!=='file:')history.replaceState(null,'','?v='+encodeURIComponent(k));loadVersion(k)}};
function newcomers(){
 const base=SNOW.find(v=>v.version==='v2')||SNOW.find(v=>v.version==='v1');
 if(!base||!data||data.ranking.ranking.length<=21)return new Set();
 return new Set(Object.keys(data.vs).filter(n=>!base.vs[n]));
}
function belongs(n){
 const ids=newcomers();
 return !ids.size||n===data.entry||$('rosterPick').value==='all'||($('rosterPick').value==='new'?ids.has(n):!ids.has(n));
}
function pickCohort(key){
 $('rosterPick').value=key;
 if(!belongs(selected))selected=data.ranking.ranking.find(k=>k!==data.entry&&belongs(k));
 sortTable();focusDuel();
}
function renderGroups(){
 const ids=newcomers(),any=ids.size>0;
 $('rosterPick').value='all';
 $('rosterPick').hidden=!any;
 $('breakdown').hidden=!any;
 $('communityLink').hidden=!any;
 $('terms').hidden=!any;
 if(any){
   const entries=Object.entries(data.vs);
   $('breakdown').innerHTML=['return','new'].map((key,i)=>{
     const list=entries.filter(([k])=>i?ids.has(k):!ids.has(k));
     const sum=Object.fromEntries(['n','w','d','l'].map(k=>[k,list.reduce((t,[,v])=>t+v[k],0)]));
     const rate=(sum.w+.5*sum.d)/sum.n;
     const pieces=[['won',sum.w,'胜'],['level',sum.d,'平'],['lost',sum.l,'负']];
     return '<article class="cohort"><div class="cohort-head"><button data-roster="'+key+'"><b>'+(i?'补测新增':'节目选手')+' · '+list.length+' 位</b><span class="cohort-count">'+fmt(sum.n)+' 局 ↘</span></button><strong title="单挑得分率">'+pct(rate)+'</strong></div><div class="legendline" aria-hidden="true">'+pieces.filter(item=>item[1]>0).map(([cls,x])=>'<i class="'+cls+'" style="flex:'+x+'"></i>').join('')+'</div><div class="cohort-bottom">'+pieces.map(([cls,x,z])=>'<span>'+fmt(x)+' '+z+'</span>').join('')+'</div></article>';
   }).join('');
 }
 const ff=data.group.ffa;
 const noKills=data.scoreDetail;
 const after=noKills?'在 '+noKills.outscored+' 局中，初雪虽独占生存第一，仍有其他选手凭击杀得分追平或超过它。':'生存第一并不一定拿到最高分。';
 $('ffaExplain').innerHTML='<h3>四人战如何计分</h3><div class="ffa-numbers"><div><b>'+ff.score.toFixed(2)+'</b>场均得分</div><div><b>'+pct(ff.pair)+'</b>两两比较得分率</div></div><p>名次分依次为 3、2、1、0，每击杀一人再得 1 分。用总分逐对比较，赢得 1 分，平得半分。'+after+'</p><button class="jump" data-ffa>查看 '+ff.n+' 局混战　↓</button>';
 $('ffaExplain').querySelector('[data-ffa]').onclick=()=>showGroup('ffa','');
 $('fresh').hidden=!data.fresh;
 $('freshDownload').href=repo+'/raw/refs/heads/main/results/'+data.version+'/fresh.jsonl.gz';
 if(data.fresh){
   const h=data.fresh;
   $('freshNote').textContent='同一份程序另打 '+fmt(h.n)+' 局，全部使用与计分赛不同的种子。单挑双方换边，四人战重新分组。这些对局不计入排名。';
   $('freshCards').innerHTML=[['duel','单挑得分率'],['ffa','四人战独占第一'],['raid','组队上山'],['boss','独自守擂']].filter(([id])=>h.group[id]).map(([id,caption])=>{
     const r=h.group[id];
     const score=id==='duel'?pct(r.rate):fmt(r.w)+' / '+fmt(r.n);
     const desc=id==='ffa'?'每局 '+r.kills.toFixed(2)+' 次击杀，平均第 '+r.place.toFixed(2)+' 名':wdl(r);
     return '<article class="panel"><span class="sub">'+caption+'</span><b>'+score+'</b><span class="muted">'+desc+'</span></article>';
   }).join('');
 }
}
$('rosterPick').onchange=e=>pickCohort(e.target.value);
$('breakdown').onclick=e=>{const b=e.target.closest('button[data-roster]');if(!b)return;pickCohort(b.dataset.roster);$('standings').scrollIntoView({block:'start'})};
$('records').onclick=e=>{const b=e.target.closest('button[data-clip]');if(b)watch(Number(b.dataset.clip))};
function startPublicVersion(id){
 const prior=SNOW.find(d=>d.version===id);
 if(prior?.vs[requestedOpponent])selected=requestedOpponent;
 loadVersion(id);
}
const requestedOpponent=new URLSearchParams(location.search).get('op');
