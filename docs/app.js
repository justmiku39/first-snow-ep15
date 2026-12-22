'use strict';
const $ = id => document.getElementById(id);
const repo = 'https://github.com/justmiku39/first-snow-ep15';
const fmt = v => Number(v).toLocaleString('en-US');
const pct = a => (a*100).toFixed(1)+'%';
const pts = a => ((a>0?'+':'')+a.toFixed(1)).replace('-','−');
const wdl = r => T(`${fmt(r.w)} 胜　${fmt(r.d)} 平　${fmt(r.l)} 负`,`${fmt(r.w)} W · ${fmt(r.d)} D · ${fmt(r.l)} L`);
const safe = x => String(x).replace(/[&<>"']/g,z=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[z]));
const meter = x => `<span class="meter ${x<.5?'losing':x<.7?'medium':''}"><b style="width:${100*x}%"></b></span>`;
const subrank = field => 1+data.ranking.ranking.filter(n=>data.ranking.players[n][field]>data.ranking.players[data.entry][field]).length;
const makeMetric = (label,n,unit,note) => `<div class="metric"><span>${label}</span><strong>${n}<sup>${unit}</sup></strong><small>${note}</small></div>`;
let data,selected='gptfull',all=[],visible=[],page=0,epoch=0;
async function decodeJson(s) {
  const bytes=Uint8Array.from(atob(s),c=>c.charCodeAt(0));
  const stream=new Blob([bytes]).stream().pipeThrough(new DecompressionStream('gzip'));
  return JSON.parse(await new Response(stream).text());
}
function notify(label){
  $('notice').textContent=label;
  $('notice').hidden=false;
  setTimeout(()=>$('notice').hidden=true,4500);
}
function choices(obj,top){
  return `<option value="">${top}</option>`+Object.entries(obj).map(([k,v])=>
    `<option value="${safe(k)}">${safe(v)}</option>`).join('');
}
function nameOf(k){
  const label=data.title[k]||k;
  return T(label, k===data.entry?'First Snow':rosterEN[k]||label);
}
function newcomers(){
  const base=SNOW.find(v=>v.version==='v2')||SNOW.find(v=>v.version==='v1');
  if(!base || !data || data.ranking.ranking.length<=21) return new Set();
  return new Set(Object.keys(data.vs).filter(n=>!Object.hasOwn(base.vs,n)));
}
function belongs(n,ids=newcomers()){
  const filter=$('rosterPick').value;
  return !ids.size || n===data.entry || filter==='all' || (filter==='new'?ids.has(n):!ids.has(n));
}
function sortTable(){
  const key=$('sort').value,b=data.ranking;
  const ns=[...b.ranking],ids=newcomers();
  if(key==='rate')ns.sort((a,c)=>(data.vs[c]?.rate??-1)-(data.vs[a]?.rate??-1));
  else if(key!=='rating')ns.sort((a,c)=>b.players[c][key]-b.players[a][key]);
  $('table').innerHTML=ns.map((k,i)=>{
    const q=b.players[k],mine=k===data.entry,r=data.vs[k];
    if(!belongs(k,ids))return '';
    const rank=mine&&key==='rate'?'—':i+1;
    const label=safe(nameOf(k));
    const tag=mine?`<b>${label}　✦</b>`:
      `<button title="${label}">${label}</button>`+(ids.has(k)?`<span class="chipNew">${T('新增','New')}</span>`:'');
    return `<tr data-id="${safe(k)}" class="${mine?'mine':selected===k?'active':''}"><td>${rank}</td><td>${tag}</td><td>${pts(q.rating)}</td><td>${pts(q.duel_rating)}</td><td>${pts(q.ffa_rating)}</td><td>${r?meter(r.rate)+pct(r.rate):'—'}</td></tr>`;
  }).join('');
}
function focusDuel(){
  const z=data.vs[selected];if(!z)return;
  const opts=data.ranking.ranking.filter(k=>data.vs[k]&&belongs(k)).map(k=>
    `<option value="${safe(k)}" ${k===selected?'selected':''}>${safe(nameOf(k))}</option>`).join('');
  const items=Object.entries(z.maps).map(([m,r])=>
    `<div class="map-line" title="${wdl(r)}"><span>${maps[m]||safe(m)}</span>${meter(r.rate)}<b>${pct(r.rate)}</b></div>`).join('');
  const seats=Object.entries(z.seats).map(([s,r])=>
    `<span title="${wdl(r)}">${seatName(s)}　<b>${pct(r.rate)}</b></span>`).join('');
  const four=data.fresh?.mixed?.[selected];
  const extra=four?`<div class="mixedLine"><b>${T('验证赛同场 '+four.n+' 次',four.n+' shared validation FFAs')}</b><span>${
    T(`混战得分比对方高 ${four.w} 次，同分 ${four.d} 次，低 ${four.l} 次。`,
      `First Snow scored higher ${four.w} times, tied ${four.d} times and scored lower ${four.l} times.`)}</span></div>`:'';
  const previous=SNOW.find(x=>x.version===({v4:'v3',v3:'v2',v2:'v1'})[data.version]);
  const prior=previous?.vs[selected];
  let compare='';
  if(prior){
    const delta=100*(z.rate-prior.rate), amount=Math.abs(delta).toFixed(1);
    compare=T(versionLabel(previous)+' 得分率为 '+pct(prior.rate)+'，'+
        (Math.abs(delta)<.05?'本版持平。':'本版'+(delta>0?'提高 ':'降低 ')+amount+' 个百分点。'),
      versionLabel(previous)+' scored '+pct(prior.rate)+'. '+
        (Math.abs(delta)<.05?'No change. ':`This run is ${amount} percentage points ${delta>0?'higher':'lower'}. `));
  }
  const skill=safe(skills[z.skill]||z.skill);
  const elapsed=T(`这组平均用时 ${z.seconds.toFixed(1)} 秒，打满时间 ${z.clock} 局。`,
    `Average length ${z.seconds.toFixed(1)} s. ${z.clock} of ${z.n} went to time.`);
  $('duel').innerHTML=`<div class="description"><span class="sub">${T('初雪对阵','OPPONENT')}</span>
    <select id="rival" aria-label="${T('切换对手','Choose opponent')}">${opts}</select></div>
    <h3>${safe(nameOf(selected))}</h3><div class="total"><strong>${pct(z.rate)}</strong><span>${wdl(z)}</span></div>
    <p class="muted">${T('初雪单挑得分率　·　对方常用'+skill,'Duel score · Rival’s main skill is '+skill)}</p>
    <h4>${T('六张地图','By map')}</h4>${items}<h4>${T('换边结果','By starting seat')}</h4><div class="seats">${seats}</div>
    <p class="muted tail">${compare}${elapsed}</p>${extra}
    <button class="jump" id="goMatches">${T('查看 '+z.n+' 局单挑记录','View all '+z.n+' duels')}　↓</button>`;
  $('rival').onchange=e=>{selectRival(e.target.value);$('rival').focus({preventScroll:true})};
  $('goMatches').onclick=()=>showGroup('duel',selected);
}
function selectRival(id){
  if(!Object.hasOwn(data.vs,id))return;
  selected=id;sortTable();focusDuel();updateLocation();
}
$('table').onclick=e=>{
  const id=e.target.closest('tr')?.dataset.id;
  if(!id||!Object.hasOwn(data.vs,id))return;
  selectRival(id);
  if(window.innerWidth<=1050)$('duel').scrollIntoView({block:'center'});
};
$('sort').onchange=sortTable;
function pickCohort(key){
  $('rosterPick').value=key;
  if(!belongs(selected))selected=data.ranking.ranking.find(k=>k!==data.entry&&belongs(k));
  sortTable();focusDuel();updateLocation();
}
$('rosterPick').onchange=e=>pickCohort(e.target.value);
$('breakdown').onclick=e=>{
  const b=e.target.closest('button[data-roster]');
  if(!b)return;
  pickCohort(b.dataset.roster);$('standings').scrollIntoView({block:'start'});
};

function dataLink(file){
  return repo+'/raw/refs/heads/main/results/'+data.version+'/'+file;
}
function displayScores(){
  const d=data,b=d.ranking,p=b.players[d.entry],du=d.group.duel,ff=d.group.ffa,full=d.vs.gptfull;
  const expanded=b.ranking.length>21;
  $('versions').innerHTML=SNOW.map(x=>
    `<button data-version="${safe(x.version)}" aria-pressed="${x===data}">${safe(versionLabel(x))}</button>`).join('');
  $('scope').textContent=T(`${fmt(d.n)} 局本地实测　·　${b.ranking.length-1} 位对手　·　单步 10 ms`,
    `${fmt(d.n)} matches · ${b.ranking.length-1} opponents · 10 ms per step`);
  $('scores').innerHTML=makeMetric(T('综合排名','Overall rank'),p.rank,'/ '+b.ranking.length,T('实力值 ','Rating ')+pts(p.rating))+
    makeMetric(T('单挑得分率','Duel score'),pct(du.rate),'',wdl(du))+
    makeMetric(T('对 GPT-6.3 两小时版','Wins vs. GPT-6.3 · 2h'),full.w,T('胜 / '+full.n+' 局','/ '+full.n),
      T(`${full.d} 平　${full.l} 负　·　双方换边`,`${full.d} D · ${full.l} L · Both seats`))+
    makeMetric(T('四人战独占第一','Sole first in FFAs'),ff.w,'/ '+ff.n+T(' 局',''),
      T(`平均第 ${ff.place.toFixed(2)} 名　·　场均 ${ff.kills.toFixed(2)} 击杀`,
        `Mean place ${ff.place.toFixed(2)} · ${ff.kills.toFixed(2)} kills/game`));
  $('readSource').href=repo+'/blob/main/'+d.source;
  $('download').href=dataLink('matches.jsonl.gz');
  $('dataLink').href=dataLink(T('ranking.csv','ranking.en.csv'));
  const scope=d.version==='v1'?
    T('初版在首次对阵节目选手前封存。','This build was frozen before facing any of the original bots. '):
    expanded?T(`保留 30 席榜的 ${fmt(b.raw)} 局历史记录，加入初雪的 ${fmt(b.extra)} 局。下方两组百分比均为单挑得分率。`,
    `We added ${fmt(b.extra)} matches to the original ${fmt(b.raw)} games in the 30-player study. Both groups below show duel scores. `):
    T('此版本使用已公开的对手进行训练和调试。','This build trained and practiced against published bots. ');
  $('methodHint').innerHTML=scope+T('开发不限时，成绩为独立扩展榜，不计入官方榜单。',
    'Development was untimed. These independent results do not affect the official standings. ')+
    `<a href="#method">${T('计分方法与限制','Scoring and limits')}</a>`;
  $('tableContext').textContent=T('点选对手查看换边和分地图成绩。单挑胜计 1 分，平计 0.5 分，负计 0 分。',
    'Select a rival to compare maps and seats. A duel win earns 1 point, a draw ½ and a loss 0.')+
    (expanded?T('筛选后保留全榜名次。',' Filters preserve full-field ranks.'):'');
  const ci=p.rank_ci95;
  const interval=ci?(ci[0]===ci[1]?
    T(`综合名次的 95% 区间上下界都是第 ${ci[0]} 名。`,`Both ends of the 95% rank interval were #${ci[0]}. `):
    T(`综合名次的 95% 区间为第 ${ci[0]} 至 ${ci[1]} 名。`,`The 95% rank interval was #${ci[0]} to #${ci[1]}. `)):'';
  const gap=b.gaps.find(g=>g.higher===d.entry||g.lower===d.entry);
  let comparison='';
  if(gap){
    const ahead=gap.higher===d.entry, vs=nameOf(ahead?gap.lower:gap.higher),delta=gap.diff.toFixed(2);
    comparison=T(`综合分${ahead?'领先':'落后'} ${vs} ${delta} 分。`,`First Snow is ${delta} points ${ahead?'ahead of':'behind'} ${vs}. `);
    if(gap.ci95&&gap.within_error)comparison+=T('分差区间包含零，换一组地图可能改变名次。',
      'The interval for this gap includes zero. A different map mix could reverse the order. ');
  }
  const duel=subrank('duel_rating'),free=subrank('ffa_rating');
  $('interval').textContent=T(`单挑第 ${duel}，四人战第 ${free}。两个分项各占一半。按地图重抽样 ${fmt(b.boot)} 次，`,
      `Duel rank #${duel}, free-for-all rank #${free}. Each counts for half. We resampled maps ${fmt(b.boot)} times. `)+
    interval+comparison+T('这些结果只适用于本次阵容和地图。','Results apply to this field and these maps.');
  const bossHP=Math.round(d.group.boss?.hp||0), place=(d.group.show?.place||0).toFixed(2);
  const describe={
    boss:[T('初雪当 Boss','First Snow as boss'),T(`对阵 Opus 5.6、Helium 和 DeepSeek。初雪平均剩余 ${bossHP} 点生命。`,
      `Against Opus 5.6, Helium and DeepSeek, First Snow finished with ${bossHP} HP on average.`)],
    raid:[T('组队挑战两小时版 GPT','Team vs. GPT-6.3 · 2h'),T('与 Opus 5.6、Helium 合作，初雪接替 DeepSeek 上场。按全队胜负计。',
      'First Snow joined Opus 5.6 and Helium in place of DeepSeek. Results reflect the full team.')],
    show:[T('四人自由混战','Four-way exhibition'),T(`和两小时版 GPT、Opus 5.6、DeepSeek 同场。初雪平均第 ${place} 名。`,
      `First Snow averaged place ${place} against GPT-6.3 (2h), Opus 5.6 and DeepSeek.`)]
  };
  $('extraCards').innerHTML=Object.entries(describe).filter(([k])=>d.group[k]).map(([k,[label,desc]])=>{
    const r=d.group[k];
    const note=k==='show'?T(`次独占第一，${r.d} 次并列第一`,` sole first · ${r.d} tied first`):
      T(`胜　${r.d} 平　${r.l} 负`,` W · ${r.d} D · ${r.l} L`);
    return `<article class="panel"><span class="sub">${contexts[k]}　/　${r.n}${T(' 局',' games')}</span><h3>${label}</h3>
      <strong>${r.w}<small>${note}</small></strong><p>${desc}</p>
      <button class="jump" data-mode="${k}">${T('逐局查看','View matches')}　↘</button></article>`;
  }).join('');
  $('extras').hidden=!$('extraCards').children.length;
  renderNotes();
}

function matchupNote(d){
  if(d.version==='v1')return 'In 188 of 240 duels against GPT-6.3 (2h), both bots had equal HP and triggered Blink supers together with 11 frames left. Seat 0 hit first in all 188.';
  if(d.version==='v2')return 'Wins against the 1-hour GPT bot rose from 17 to 152 in 240 games. Against the 2-hour bot, First Snow won 120 times in seat 0 and 58 times in seat 1. Resolution order matters when two lock-on attacks start together.';
  const rival=[...newcomers()].sort((a,b)=>d.vs[a].rate-d.vs[b].rate)[0];
  const seats=d.vs.gptfull.seats;
  return `Of the ten additions, ${nameOf(rival)} was the toughest duel opponent (${wdl(d.vs[rival])}). Against GPT-6.3 (2h), First Snow won ${seats[0].w} games in seat 0 and ${seats[1].w} in seat 1, out of 120 each. The community license covers the associated data and derivatives.`;
}
function extraNote(d){
  const h=d.fresh,m=h.meta;
  const checks=m?`The validation matches had ${m.faults} player fault reports. `:'';
  const retry=m?.repeat?`We reran ${m.repeat} affected games serially. ${m.retryFaults} fault reports remained, and ${m.changed} outcomes changed. The displayed figures keep the initial rulings. `:'';
  return `The same code played ${fmt(h.n)} additional games with seeds separate from the ranked run. Duels used seeds ${m?.seed||914001} through ${(m?.seed||914001)+2} on every map and in both seats. Each rival appeared in 36 reshuffled free-for-alls. The 3-on-1 tests rotated all four seats across 25 seeds. First Snow joined Opus 5.6 and Helium to face GPT-6.3 (2h), then defended alone against Opus 5.6, Helium and DeepSeek. ${checks}${retry}None affect the standings.`;
}
function renderNotes(){
  const d=data,b=d.ranking,expanded=b.ranking.length>21,first=d.version==='v1';
  const count=d.faults[d.entry]||0;
  const intro=first?
    T('初版使用自对局和陪练回放。开发前已知道视频概况和公开榜单。程序封存后才检出节目选手和赛时隐藏的地图。',
      'The original bot used self-play and practice matches. We knew the published standings and the premise of the video. We froze the bot before obtaining the original entries and hidden maps.'):
    T('开放优化版用真实对手的对局训练和调试。对手、地图及部分种子都已公开，结果不属于盲测。没有按显示名选择策略。',
      'Later versions trained and practiced against public entries. Opponents, maps and some seeds were known. This was an open test. The bot never picks a strategy by player name.');
  const decision=T('每秒有 30 个决策步。程序用自己的历史与六帧前的敌方画面重建局面，借动作预测网络估计不同走法，再用原引擎试走。价值网络估计推演结束后还会损失多少生命。训练使用本机 RTX 4060 Laptop GPU，实战仅使用 CPU，权重以 8 位整数装进源码。',
    'At 30 steps per second, First Snow rebuilds the state from its own history and a six-frame-old view of its opponents. One network predicts actions. After the engine simulates plausible moves, a second network estimates future HP loss. We trained on a local RTX 4060 Laptop GPU. Both networks run on the CPU with 8-bit weights embedded in the source.');
  const schedule=T(d.ffaNote||'四人战保留两小时版 GPT 原来所在 672 场的对手、地图、种子和座位，由初雪替入再打。',
    `For 672 new four-player games, First Snow took the seat of ${expanded?'Astra Low (nova)':'the two-hour GPT bot'}, keeping the other players, map, seed and seats. `+
      (expanded?'The ten additions face First Snow in ranked duels and in separate unranked free-for-alls. ':''));
  const audit=T(`启动和第 0 步各有独立预算。常规单步最高 ${d.maxms.toFixed(3)} ms。初雪有 ${count} 局出现故障，所有参赛者合计 ${d.faultgames} 局有故障，完整榜保留原判。`+
      (d.clean?'剔除有故障的新增场次，初雪综合第 '+d.clean.rank+'。':'')+(d.auditNote||'')+'部分对手会按机器速度调整搜索量，重打不保证每一帧都相同。',
    `Startup and step zero have separate budgets. First Snow’s slowest regular step took ${d.maxms.toFixed(3)} ms. It had faults in ${count} games. Across all participants, ${d.faultgames} games had faults. The main table keeps the original decisions. `+
      (d.clean?`Excluding affected new games puts First Snow at rank ${d.clean.rank}. `:'')+
      `The original engine verified all ${fmt(d.steps)} simulation steps. `+
      (first?'We replayed seven affected games at lower concurrency with no faults or changes in outcome. ':'')+
      'Some bots adjust their search depth to the time available, so a new match may play out differently.');
  const notes=[
    [T('初雪如何做决定','How does First Snow choose a move?'),intro+' '+decision],
    [T('哪些对局进入榜单','Which matches count?'),
     T(`历史数据保留 ${fmt(b.raw)} 局，本次另加 ${fmt(b.extra)} 局个人赛。每个对手都在 6 张单挑地图上用 20 个种子打两边，各 240 局。`+schedule+'所有历史比赛保留原判，额外组队或同场加赛不进入个人分。',
       `The calculation keeps ${fmt(b.raw)} historical games and adds ${fmt(b.extra)} new ranked games. Each rival played 240 duels across six maps, 20 seeds and both seats. `+schedule+'Team games and exhibitions stay outside the individual ratings.')],
    [T('值得关注的交手','Matchups to watch'),T(d.matchNote,matchupNote(d))],
    [T('为什么赢了更多局，有时分数仍然低？','Why can more wins yield a lower rating?'),
     T('四人战的第 1 至 4 名依次得 3、2、1、0 分，并列平分。每击杀再加 1 分，然后按总分两两比较。原项目分别用 Bradley–Terry 模型拟合单挑和四人战，用两者的平均分排序。整组对手的结果都会影响分数。',
       'In a free-for-all (FFA), the four places earn 3, 2, 1 and 0 points. Tied players share the points for their places. Each kill adds one point. The scorer compares totals pairwise and fits separate Bradley–Terry ratings for duels and FFAs. The overall rating is their average. The strength of the field also affects each rating.')],
    [T('时间、故障和核验','Time limits, faults and replay checks'),audit],
    [T('源码与数据','Code and data'),
     T(`选手是一个 ${fmt(d.size)} 字符的 C++17 文件，上限 262,144 字符。所有统计按初雪视角展示。精选回放只含本地对战的状态和事件，图形由本项目独立绘制。源码 SHA-256（LF）`,
       `This single C++17 file contains ${fmt(d.size)} characters, below the 262,144-character cap. Results use First Snow’s perspective. The custom viewer draws recorded states and events. The source checksum below uses SHA-256 with LF line endings.`),d.sha]
  ];
  if(d.sensitivity){
    const r=d.retests;
    const timing=r?`We reran ${r.repeat_count} affected ranked games at lower concurrency, keeping the map, seeds and seats. The reruns recorded ${r.faults} further faults and ${r.changed} changes in outcome. Substituting these results puts First Snow at rank ${r.rank} with ${pts(r.rating)} points. All main figures use the referee’s original rulings.`:
      'We reran the game affected by Helium’s timeout. A loss became a win. Replacing this one result left First Snow in first place at +555.1. The main table retains the original loss.';
    const own=d.version==='v4'?T('初雪与 WorkBuddy 在第 1,352 步同时超时。重打时初雪没有再超时，两局终局余血均为 974 比 298。',' In b121/36 both First Snow and WorkBuddy timed out at step 1,352. The rerun had no faults and ended at the same 974–298 HP.'):'';
    notes.splice(-1,0,[T('计时故障与复测','What changed in the timing retests?'),T(d.sensitivity,timing)+own]);
  }
  if(d.fresh)notes.splice(-1,0,[T('额外测试如何安排','How were the extra games scheduled?'),T(d.fresh.note,extraNote(d))]);
  $('about').innerHTML=notes.map(([q,p,h])=>`<details><summary>${safe(q)}</summary><p>${safe(p)}</p>${h?'<code>'+safe(h)+'</code>':''}</details>`).join('');
}

const filters=['mode','op','map','seat','outcome','issue'];
function showGroup(mode='',op=''){
  for(const id of filters) $(id).value='';
  $('mode').value=mode;$('op').value=op;apply();
  $('logbook').scrollIntoView({block:'start'});
}
$('reset').onclick=()=>showGroup();
$('extraCards').onclick=e=>{const k=e.target.dataset.mode;if(k)showGroup(k)};
function apply(resetPage=true){
  const [kind,rival,map,seat,outcome,issues]=filters.map(k=>$(k).value);
  visible=all.filter(g=>(!kind||kind===g[1])&&(!rival||g[4].includes(rival))&&(!map||map===g[2])&&
    (!seat||seat===String(g[5]))&&(!outcome||outcome===String(g[6]))&&(!issues||Boolean(g[12]||g[14])===(issues==='fault')));
  if(resetPage)page=0;
  paintLog();
}
function paintLog(){
  const size=10,tot=visible.length,num=Math.max(1,Math.ceil(tot/size));
  page=Math.min(num-1,Math.max(0,page));
  $('records').innerHTML=visible.slice(page*size,page*size+size).map(g=>{
    const [id,k,m,seed,who,seat,val,pl,hp,kill,dmg,t,bad]=g;
    const group=['ffa','show'].includes(k);
    const others=who.filter(i=>i!==data.entry).map(i=>nameOf(i).replace('DeepSeek V4.1 Flash','DeepSeek').replace('GPT-6.3 · ','GPT '));
    const label=group?(val===.5?T('并列','Tied '):'')+rankLabel(pl):val===1?T('胜','Win'):val===0?T('负','Loss'):T('平','Draw');
    const link=data.clips.findIndex(c=>c.id===id);
    const identifier=link<0?safe(id):`<button data-clip="${link}" title="${T('播放精选局','Play this match')}">${safe(id)} ▶</button>`;
    const fault=(bad||g[14])?`<span class="anyfault" title="${bad?T('初雪出现故障','First Snow fault'):T('对手出现故障','Opponent fault')}"> *</span>`:'';
    return `<tr><td>${identifier}${fault}</td><td>${contexts[k]}</td><td>${safe(others.join(' / '))}</td><td>${safe(maps[m]||m)}</td><td>${seed}</td><td>${seat}</td>
      <td class="${val===1?'win':val===0?'loss':''}">${label}</td><td>${hp}</td><td>${kill}</td><td>${(t/30).toFixed(1)} s</td></tr>`;
  }).join('')||`<tr><td colspan="10" style="padding:24px;text-align:center">${T('这一组没有对局，请更换筛选条件。','No matches fit these filters. Try a different selection.')}</td></tr>`;
  const wins=fmt(visible.filter(g=>g[6]===1).length);
  $('num').textContent=T(`共 ${fmt(tot)} 局　·　胜出 ${wins} 局`,`Matches ${fmt(tot)} · Wins ${wins}`);
  $('page').textContent=(page+1)+' / '+num;$('prev').disabled=page===0;$('next').disabled=page===num-1;
}
$('records').onclick=e=>{const b=e.target.closest('button[data-clip]');if(b)watch(Number(b.dataset.clip))};
$('prev').onclick=()=>{page--;paintLog()};$('next').onclick=()=>{page++;paintLog()};
for(const k of filters) $(k).onchange=()=>apply();

function renderGroups(){
  const ids=newcomers(),any=ids.size>0;
  for(const id of ['rosterPick','breakdown','communityLink','terms'])$(id).hidden=!any;
  if(any){
    const entries=Object.entries(data.vs);
    $('breakdown').innerHTML=['return','new'].map((key,i)=>{
      const list=entries.filter(([k])=>i?ids.has(k):!ids.has(k));
      const sum=Object.fromEntries(['n','w','d','l'].map(k=>[k,list.reduce((t,[,v])=>t+v[k],0)]));
      const rate=(sum.w+.5*sum.d)/sum.n;
      const pieces=[['won',sum.w,T('胜','W')],['level',sum.d,T('平','D')],['lost',sum.l,T('负','L')]];
      const header=T((i?'补测新增':'节目选手')+' · '+list.length+' 位',i?'10 community bots':'20 original bots');
      return `<article class="cohort"><div class="cohort-head"><button data-roster="${key}"><b>${header}</b><span class="cohort-count">${fmt(sum.n)} ${T('局','duels')} ↘</span></button>
        <strong title="${T('单挑得分率','Duel score')}">${pct(rate)}</strong></div><div class="legendline" aria-hidden="true">${
          pieces.filter(item=>item[1]>0).map(([cls,x])=>`<i class="${cls}" style="flex:${x}"></i>`).join('')}</div>
        <div class="cohort-bottom">${pieces.map(([cls,x,z])=>`<span>${fmt(x)} ${z}</span>`).join('')}</div></article>`;
    }).join('');
  }
  const ff=data.group.ffa,n=data.scoreDetail.outscored;
  const rule=T(`名次分依次为 3、2、1、0，每击杀一人再得 1 分。用总分逐对比较，赢得 1 分，平得半分。在 ${n} 局中，初雪虽独占生存第一，仍有其他选手凭击杀得分追平或超过它。`,
    `Places earn 3, 2, 1 and 0 points. Each kill adds one. Compare totals head to head, counting a tie as half a win. In ${n} games First Snow placed first alone, yet a rival tied or beat its score on kills.`);
  $('ffaExplain').innerHTML=`<h3>${T('四人战如何计分','How FFAs are scored')}</h3><div class="ffa-numbers">
    <div><b>${ff.score.toFixed(2)}</b>${T('场均得分','Points per game')}</div><div><b>${pct(ff.pair)}</b>${T('两两比较得分率','Pairwise score')}</div></div>
    <p>${rule}</p><button class="jump" data-ffa>${T('查看 '+ff.n+' 局混战','View all '+ff.n+' FFAs')}　↓</button>`;
  $('ffaExplain').querySelector('[data-ffa]').onclick=()=>showGroup('ffa','');
  const h=data.fresh;
  $('fresh').hidden=!h;
  if(h){
    $('freshDownload').href=dataLink('fresh.jsonl.gz');
    $('freshNote').textContent=T(`同一份程序另打 ${fmt(h.n)} 局，全部使用与计分赛不同的种子。单挑双方换边，四人战重新分组。这些对局不计入排名。`,
      `The same bot played ${fmt(h.n)} extra games with different seeds, swapping sides in duels and reshuffling four-player groups. These games do not affect the standings.`);
    const fields=[['duel',T('单挑得分率','Duel score')],['ffa',T('四人战独占第一','Sole first in FFAs')],['raid',T('组队上山','Team raid wins')],['boss',T('独自守擂','Solo defense wins')]];
    $('freshCards').innerHTML=fields.filter(([id])=>h.group[id]).map(([id,caption])=>{
      const r=h.group[id];
      const score=id==='duel'?pct(r.rate):fmt(r.w)+' / '+fmt(r.n);
      const desc=id==='ffa'?T(`每局 ${r.kills.toFixed(2)} 次击杀，平均第 ${r.place.toFixed(2)} 名`,
        `${r.kills.toFixed(2)} kills/game · Mean place ${r.place.toFixed(2)}`):wdl(r);
      return `<article class="panel"><span class="sub">${caption}</span><b>${score}</b><span class="muted">${desc}</span></article>`;
    }).join('');
  }
}
function renderRun(keepView=false){
  const previous=Object.fromEntries(filters.map(key=>[key,keepView?$(key).value:'']));
  if(!keepView)$('rosterPick').value='all';
  $('mode').innerHTML=choices(Object.fromEntries(Object.entries(contexts).filter(([k])=>data.group[k])),T('全部模式','All formats'));
  $('op').innerHTML=choices(Object.fromEntries(data.ranking.ranking.filter(k=>k!==data.entry).map(k=>[k,nameOf(k)])),T('全部对手','All opponents'));
  $('map').innerHTML=choices(maps,T('全部地图','All maps'));
  for(const k of filters)$(k).value=previous[k];
  $('logHelp').textContent=T(`记录 ${fmt(data.n)} 局。余血、座位和击杀均指初雪。标 ▶ 的局号可播放，* 代表该局初雪或对手出现过故障。`,
    `${fmt(data.n)} matches from First Snow’s perspective. Select ▶ to replay a featured match. An asterisk marks a referee fault by any player.`);
  renderGroups();displayScores();renderMapCheck();renderControl();window.renderComparison?.();sortTable();focusDuel();apply(!keepView);renderClips();
}
async function loadVersion(id){
  const lock=++epoch;
  data=SNOW.find(v=>v.version===id)||SNOW[0];all=[];
  if(!Object.hasOwn(data.vs,selected))selected='gptfull';
  renderRun();
  try{
    const ix=await decodeJson(data.ix);
    if(lock!==epoch)return;
    all=ix;apply();
  }catch(e){
    notify(T('无法读取记录，请用新版 Chrome、Edge、Firefox 或 Safari 打开。','Unable to open the log. Use a recent version of Chrome, Edge, Firefox or Safari.'));
  }
}
$('versions').onclick=e=>{
  const k=e.target.dataset.version;
  if(k&&k!==data.version){loadVersion(k);updateLocation(null,null,'')}
};
function startPublicVersion(id){
  const prior=SNOW.find(d=>d.version===id)||SNOW[0], op=params.get('op');
  if(op && Object.hasOwn(prior.vs,op))selected=op;
  translateShell();
  for(const key of languageButtons)$(key).onclick=switchLanguage;
  loadVersion(id);
}

function renderMapCheck(){
  const target=$('mapCheck'), values=data.mapCheck;
  target.hidden=!values?.length;
  if(target.hidden){target.replaceChildren();return}
  const n=values.length,top=values.filter(z=>z.rank===1).length;
  const worst=values.reduce((a,b)=>a.gap<b.gap?a:b);
  const condition=T(`去掉${maps[worst.map]}时，初雪排第 ${worst.rank}，与最强对手相差 ${Math.abs(worst.gap).toFixed(1)} 分。`,
    `Without ${maps[worst.map]}, First Snow ranked #${worst.rank}. Its margin against the strongest rival was ${pts(worst.gap)}.`);
  const max=Math.max(1,...values.map(z=>Math.abs(z.gap)));
  const rows=values.map(z=>{
    const negative=z.gap<0, width=(Math.abs(z.gap)/max*50).toFixed(2);
    const title=T(`初雪 ${pts(z.rating)} 分，与 ${nameOf(z.opponent)} 的分差为 ${pts(z.gap)}`,
      `First Snow ${pts(z.rating)} · Margin vs. ${nameOf(z.opponent)} ${pts(z.gap)}`);
    return `<div class="studyRow ${negative?'behind':''}" title="${safe(title)}">
        <span>${maps[z.map]} <small>${z.mode==='ffa'?T('混战','FFA'):T('单挑','Duel')}</small></span>
        <span aria-hidden="true" class="scale"><i style="width:${width}%"></i></span>
        <b>${pts(z.gap)}</b><span>${rankLabel(z.rank)}</span></div>`;
  }).join('');
  target.innerHTML=`<div class="studyIntro"><div class="kicker">${T('地图与排名','MAP SENSITIVITY')}</div>
     <h3>${T('换一组地图，还能排第一吗？','Would a different map mix change the winner?')}</h3>
     <strong>${top}<small> / ${n}</small></strong><b>${T('次排第一',' first-place finishes')}</b>
     <p>${T('每次从历史和新增对局中去掉同一张地图，重新计算全榜。图中显示初雪比最高分对手多或少多少分。','Each test removes one map from both new and historical games, then refits the entire field. The bars show First Snow’s rating minus the top rival’s. ')}${condition}</p>
     <a class="textlink" href="${dataLink('map-check.csv')}">${T('下载复算表','Download map checks')} ↗</a></div>
     <div class="studyPlot"><div class="studyRow studyLegend"><span>${T('去掉地图','Map left out')}</span><span>${T('落后　 /　 领先','Behind　 /　 Ahead')}</span><span>${T('分差','Gap')}</span><span>${T('名次','Rank')}</span></div>${rows}</div>`;
}

function renderControl(){
  const box=$('controlPanel'),stats=data.control;
  box.hidden=!stats;
  if(!stats){box.replaceChildren();return}
  const rows=[
    [T('单挑','Duels'),stats.duel_all],
    [T('四人战两两比较','Four-player comparisons'),stats.ffa_all]
  ];
  const cells=rows.map(([title,r])=>`<tr><td>${title}</td><td>${fmt(r.n)}</td><td>${(100*r.base).toFixed(2)}%</td><td>${(100*r.test).toFixed(2)}%</td>
      <td class="${r.delta<0?'loss':'win'}">${r.delta>0?'+':''}${r.delta.toFixed(2)} ${T('个百分点','pp')}</td></tr>`).join('');
  box.innerHTML=`<h3>${T('同一组新种子，两版重赛','A second test on matched seeds')}</h3>
    <p>${T('另用 v3 重打了上面 1,440 场单挑和混战，逐局匹配 v4 的阵容、地图、种子和座位。两版都已封存。这组对照与 v3 页面原有的验证赛使用不同种子。变化按未取整的得分率计算。',
     'We also ran v3 on the 1,440 duels and free-for-alls above. Both frozen builds faced the same rivals, maps, seeds and seats. This control is separate from the original v3 validation set. Changes use unrounded scores.')}</p>
    <div class="scroll"><table class="controlTable"><thead><tr><th>${T('得分率','Score')}</th><th>${T('场数','Matches')}</th><th>v3</th><th>v4</th><th>${T('变化','Change')}</th></tr></thead><tbody>${cells}</tbody></table></div>
    <a class="textlink" href="${dataLink('paired-fresh.csv')}">${T('含无故障配对的对照表','Results with and without faults')} ↗</a>`;
}
