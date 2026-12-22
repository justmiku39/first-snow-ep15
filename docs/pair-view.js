'use strict';
// Synchronized final five seconds from matches with identical initial states.
// Positions, platforms, abilities, HP and damage come directly from the referee.
(()=>{
  const cases=window.FIRST_SNOW_PAIRS;
  const root=$('compare');
  const notes={
    'b001/1':[
      ['提前落下','An early drop'],
      ['剩 34 帧时，v4 主动从屋顶落下。对手先用瞬身，初雪在第 1,799 帧打出 55 点伤害。',
       'With 34 frames left, v4 drops from the roof. The rival uses Blink first. First Snow lands 55 damage on frame 1,799.']],
    'b001/30':[
      ['两段跳反击','A double jump'],
      ['v3 一直留在地面。v4 在第 1,733 帧起跳，随后二段跳，在对手先开大招后反击，最终打掉 243 点生命。',
       'V3 stays on the ground. V4 jumps on frame 1,733, jumps again, then answers the rival’s super. It deals 243 damage in total.']],
    'b003/1':[
      ['从落败到平局','Saving a draw'],
      ['断桥上，v3 的轻拳被冲刺躲开，还挨了一拳。v4 先用挑飞，双方都没能打出伤害。',
       'On Bridge, a dash slips past v3’s jab and the rival lands a punch. V4 tries a launcher. Neither fighter scores a hit.']],
    'b030/14':[
      ['晚五帧的代价','Five frames too late'],
      ['竹林里，v3 在第 1,770 帧落下，随后大招命中。v4 晚了五帧，对手的空中轻击先打中初雪，胜局变成了败局。',
       'In Bamboo, v3 drops on frame 1,770 and lands a super. V4 waits five frames longer. The rival lands an aerial jab first, turning a win into a loss.']]
  };
  const entry=params.get('case');
  let idx=Math.max(0,cases.findIndex(x=>x.id===entry)), current=cases[idx], frame=current.change;
  if(entry===current.id&&params.has('tick')&&Number.isInteger(Number(params.get('tick')))){
    frame=clamp(Number(params.get('tick')),current.start,1800);
  }
  let rate=.5,running=false,requestId=0,priorTime=0,fraction=0;
  const bg=document.createElement('canvas');bg.width=840;bg.height=380;
  const outcome=z=>z===.5?T('平','Draw'):z===1?T('胜','Win'):T('负','Loss');
  function setupScene(){
    const c=bg.getContext('2d');
    scenery(c,bg.width,bg.height,current.seed+idx*13);
    const high=Math.max(...current.versions.flatMap(x=>x.frames.flatMap(r=>r.map(q=>q[1]))));
    const scale=Math.min(.078,318/(high+1970));
    const X=x=>420+(x-current.field.w/2)*scale;
    const Y=y=>354-y*scale;
    const left=X(current.field.w/2-1500),right=X(current.field.w/2+1500);
    c.fillStyle='#04182a7d';c.fillRect(0,0,left,380);c.fillRect(right,0,840-right,380);
    for(const x of [left,right])line(c,x,0,x,354,'#c7eafc66',2);
    for(const [x0,x1,y] of [...current.field.plats,[0,current.field.w,0]]){
      c.fillStyle='#0c2637';c.fillRect(X(x0),Y(y),scale*(x1-x0),y?8:26);
      c.fillStyle='#9dc6d8';c.fillRect(X(x0),Y(y),scale*(x1-x0),3);
    }
    return {X,Y,scale};
  }
  let camera=setupScene();
  function drawLane(index){
    const d=current.versions[index], offset=frame-current.start, rows=d.frames[offset], self=current.seat;
    const c=$('duoCanvas'+index).getContext('2d'),{X,Y,scale}=camera;
    c.drawImage(bg,0,0);
    for(const j of [1-self,self]){
      const [x,y,face,st,f,hp,en,inv]=rows[j],col=j===self?accents[0]:accents[1];
      const moving=offset>0 && d.frames[offset-1][j][0]!==x;
      figure(c,X(x),Y(y),scale*1800,face,st,f,col,inv,st===0&&!moving?0:frame);
      const who=j===self?'snow':'rival';
      $('duoHP'+index+who).textContent=hp+' HP';
      $('duoAction'+index+who).textContent=actions[st];
      $('duoHPbar'+index+who).style.width=hp/10+'%';
    }
    const hit=d.hits.findLast(e=>e[0]<=frame&&frame-e[0]<11);
    if(hit){
      const [t,,who,victim,,damage]=hit;
      const pos=rows[victim];
      const x=X(pos[0]),y=Y(pos[1]+1250);
      for(let k=0;k<8;k++){
        const angle=k*Math.PI*.25,len=15+(frame-t)*3;
        line(c,x+len*Math.cos(angle),y+len*Math.sin(angle),x+(len+13)*Math.cos(angle),y+(len+13)*Math.sin(angle),'#fff2ae',3);
      }
      c.save();c.shadowBlur=3;c.shadowColor='#031925';
      label(c,'−'+damage,x+34,clamp(y-31-3*(frame-t),30,335),29,770,'#fff2ae');
      c.restore();
    }
    $('duoOutcome'+index).textContent=outcome(d.score);
  }
  function draw(){
    drawLane(0);drawLane(1);
    $('pairTime').value=String(frame);
    $('pairFrame').textContent=T('第 '+fmt(frame)+' 帧','Frame '+fmt(frame))+'　·　'+(frame/30).toFixed(2)+' s';
    $('pairState').textContent=frame<current.change?T('相同局面','Same state'):frame===current.change?T('首次选择不同','First different input'):T('分歧后','After the split');
    $('pairBack').disabled=frame===current.start;
    $('pairNext').disabled=frame===1800;
    $('pairToggle').textContent=running?T('暂停','Pause'):frame===1800?T('重播','Replay'):T('同步播放','Play both');
  }
  function pause(){
    cancelAnimationFrame(requestId);running=false;
    if($('pairToggle'))draw();
  }
  function advance(now){
    if(!running)return;
    fraction+=Math.min(180,now-priorTime)*rate*.03;
    priorTime=now;
    const whole=Math.floor(fraction);
    if(whole){
      fraction-=whole;frame=Math.min(1800,frame+whole);
      if(frame===1800){pause();return}
      draw();
    }
    requestId=requestAnimationFrame(advance);
  }
  function toggle(){
    if(running){pause();return}
    if(frame>=1800)frame=current.start;
    running=true;priorTime=performance.now();fraction=0;draw();
    requestId=requestAnimationFrame(advance);
  }
  function seek(t){
    frame=clamp(t,current.start,1800);
    pause();
  }
  function url(){
    const u=reportLink();
    u.searchParams.set('case',current.id);
    u.searchParams.set('tick',String(frame));
    u.hash='compare';
    return u;
  }
  function changeCase(i){
    pause();idx=i;current=cases[i];frame=current.change;
    camera=setupScene();
    render();
    $('pairCases').querySelector('[aria-pressed=true]').focus({preventScroll:true});
    updateLocation(null,null,'#compare');
  }
  function render(){
    root.hidden=!['v3','v4'].includes(data.version);
    if(root.hidden){pause();return}
    const v=current,ver=v.versions;
    const renderPlayer=(i,mine)=>{
      const tag=mine?'snow':'rival';
      return `<div class="miniPlayer ${tag}"><div><b>${safe(nameOf(mine?data.entry:v.rival))}</b>
        <span id="duoHP${i}${tag}"></span></div><div class="pairBar"><i id="duoHPbar${i}${tag}"></i></div>
        <span id="duoAction${i}${tag}"></span></div>`;
    };
    const options=cases.map((q,i)=>`<button type="button" aria-pressed="${i===idx}" data-side="${i}">${T(...notes[q.id][0])}</button>`).join('');
    const lanes=ver.map((q,i)=>`<article class="duoLane">
      <div class="laneTitle"><strong>v${i+3}　${i?T('改进版','Revised'):T('挑战版','Challenge')}</strong>
      <span>${T('终局','Final')} <b id="duoOutcome${i}" class="${q.score===1?'won':q.score===0?'lost':'equal'}"></b></span></div>
      <div class="pairHUD">${renderPlayer(i,true)}${renderPlayer(i,false)}</div>
      <canvas id="duoCanvas${i}" width="840" height="380" aria-label="${T('版本 '+(i+3)+' 的同步回放','Synchronized replay of v'+(i+3))}"></canvas></article>`).join('');
    root.innerHTML=`<div class="heading"><div><div class="kicker">V3　 /　 V4</div><h2>${T('同一局，两种打法','Same duel, different decisions')}</h2>
      <p>${T('两版各跑了一次相同赛程。同步看最后五秒，青色为初雪。刻度标出两版第一次做出不同选择的帧。',
       'Watch the last five seconds of two runs on the same schedule. First Snow is in mint. The marker shows the first frame where its inputs differ.')}</p></div></div>
      <div class="panel duoCard"><div id="pairCases" role="group" aria-label="${T('切换对照局','Choose a comparison')}">${options}</div>
      <div class="duoLine"><strong>${safe(nameOf(v.rival))}　·　${maps[v.map]}</strong>
      <span>${T('种子 ','Seed ')}${v.seed}　·　${seatName(v.seat)}　·　${v.id}</span></div>
      <div class="lanes">${lanes}</div>
      <div class="pairReadout"><b id="pairState"></b><span id="pairFrame"></span></div>
      <div class="pairTrack"><i style="left:${(v.change-v.start)/150*100}%"></i>
        <input type="range" id="pairTime" min="1650" max="1800" step="1" aria-label="${T('同步进度','Shared replay timeline')}"></div>
      <div class="duoTools"><button id="pairToggle"></button>
        <button id="pairBack">${T('−1 帧','−1 frame')}</button><button id="pairNext">${T('+1 帧','+1 frame')}</button>
        <select id="pairSpeed" aria-label="${T('同步播放速度','Playback speed')}">${[.25,.5,1,2].map(r=>`<option value="${r}" ${r===rate?'selected':''}>${r}×</option>`).join('')}</select>
        <button id="pairSplit">${T('跳到分歧','First difference')}</button><button id="pairCopy">${T('复制此帧链接','Copy frame link')}</button>
      </div>
      <input id="pairURL" aria-label="${T('对照回放链接','Comparison link')}" hidden readonly>
      <p class="pairNote">${T(...notes[v.id][1])}</p></div>`;
    $('pairCases').onclick=e=>{const b=e.target.closest('button');if(b)changeCase(Number(b.dataset.side))};
    $('pairToggle').onclick=toggle;
    $('pairBack').onclick=()=>seek(frame-1);
    $('pairNext').onclick=()=>seek(frame+1);
    $('pairTime').oninput=e=>seek(Number(e.target.value));
    $('pairSplit').onclick=()=>seek(current.change);
    $('pairSpeed').onchange=e=>{rate=Number(e.target.value)};
    $('pairCopy').onclick=async e=>{
      pause();
      const b=e.currentTarget,field=$('pairURL');field.value=url().href;
      try{
        await navigator.clipboard.writeText(field.value);b.textContent=T('已复制','Copied');
        setTimeout(()=>b.textContent=T('复制此帧链接','Copy frame link'),1600);
      }catch{field.hidden=false;field.focus();field.select()}
    };
    draw();
  }
  window.renderComparison=render;
  window.pauseComparison=pause;
  window.comparisonLocation=url;
  document.addEventListener('visibilitychange',()=>{if(document.hidden&&running)pause()});
  render();
})();
