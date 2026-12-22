'use strict';
// Replay only. Geometry and timings come from a local trace of the unmodified referee.
const accents=['#96f2ed','#ff9a79','#f9cf74','#c7a8ff','#ff9fd6','#95cfff'];
const stage=$('viewer'),screen=$('arena').getContext('2d'),timebar=$('slider');
let film,trace=null,at=0,showing=false,fraction=0,prevTime=0,request=0,strikes=[],events=[],token=0;
const clamp=(x,lo,hi)=>Math.max(lo,Math.min(hi,x));
function gradient(c,y1,y2,from,to){let g=c.createLinearGradient(0,y1,0,y2);g.addColorStop(0,from);g.addColorStop(1,to);return g}
function shape(c,pts,color){
 c.fillStyle=color;c.beginPath();pts.forEach(([x,y],i)=>i?c.lineTo(x,y):c.moveTo(x,y));c.closePath();c.fill()
}
function line(c,x,y,u,v,color,width=2){
 c.beginPath();c.moveTo(x,y);c.lineTo(u,v);c.strokeStyle=color;c.lineWidth=width;c.stroke();
}
function disk(c,x,y,r,col){c.beginPath();c.arc(x,y,r,0,7);c.fillStyle=col;c.fill()}
function label(c,t,x,y,size,weight,color,align='left',width=1100){
 c.fillStyle=color;c.font=weight+' '+size+'px system-ui,"Microsoft YaHei",sans-serif';c.textAlign=align;c.fillText(t,x,y,width);
}
function scenery(c,w,h,seed){
 c.fillStyle=gradient(c,0,h,'#0c2539','#5089a2');c.fillRect(0,0,w,h);
 disk(c,w*(.36+(seed%5)*.087),h*.34,h*.19,'#fce8ba');
 for(let j=0;j<4;j++){
  const p=[[0,h]];
  for(let x=0;x<=w+10;x+=8){
    const f=x/w;
    const y=h*(.57+j*.118+.105*Math.sin(f*14+seed+2.4*j)+.049*Math.sin(f*26+.6*j)+.021*Math.cos(f*87)+.009*Math.cos(f*252+j));
    p.push([x,y]);
  }
  shape(c,p.concat([[w,h]]),['#40647a','#2b5068','#1b3b50','#102c41'][j]);
 }
 for(let i=0;i<Math.round(w*.17);i++)disk(c,(i*629+seed)%w,(i*983+seed)%h,.55+(i%5)*.21,'#d4f5ff70');
}
function figure(c,x,y,sz,dir,st,f,color,inv,step){
 c.save();c.translate(x,y);c.scale(dir*sz/100,sz/100);c.lineCap='round';c.lineJoin='round';
 if(st===27||st===17){c.translate(41,-4);c.rotate(-Math.PI/2)}
 if(inv)c.globalAlpha=st===27?.25:.53;
 const air=[7,8,9,16].includes(st),guard=st===1||st===19,attack=[2,3,4,5,6,7,8,9,11,12,21,22,25].includes(st);
 const lean=[14,9].includes(st)?24:attack?11:guard?-4:st===15?-12:1;
 const wind=st===0?Math.sin(step*.51)*6:0,hit=attack?Math.sin(Math.min(1,f/9)*Math.PI):0;
 const body=guard?8:st===14?13:st===28?11:0,head=-84+body;
 const stroke=(x1,y1,x2,y2,col,w)=>line(c,x1,y1,x2,y2,col,w);
 if(st===14||st===26){for(let q=0;q<4;q++)stroke(-30-q*10,-25-q*12,2,-25-q*12,color,1.25)}
 stroke(-2,-44,-15+wind,-24,color,12);stroke(-15+wind,-24,-23+wind,air?-9:-3,color,11);
 stroke(-23+wind,air?-9:-3,-15+wind,air?-8:-3,color,7);
 stroke(0,-42,16-wind,air?-43:-28,color,14);stroke(16-wind,air?-43:-28,20-wind,air?-22:-3,color,11);
 stroke(20-wind,air?-22:-3,29-wind,air?-23:-3,color,7);
 const arm=guard?13:attack?20:6;
 shape(c,[[-11+lean,-73+body],[10+lean,-74+body],[16,-39],[22,-29],[-25,-34],[-13,-47]],color);
 stroke(-7+lean,-66+body,-22+lean,-55+body,color,9);
 stroke(-22+lean,-55+body,guard?14+lean:-23+lean,guard?-73+body:-43+body,color,8);
 disk(c,lean,head,12,color);disk(c,lean-8,head-8,7,color);
 stroke(lean+5,head-1,lean+10,head-1,'#102d3c',3);
 stroke(lean+4,-67+body,lean+arm,-54+body,color,10);
 let fistX=lean+arm+(attack?45*hit:8),fistY=(guard?-80:attack?st===6?-78-28*hit:-58:-64)+body;
 stroke(lean+arm,-54+body,fistX,fistY,color,9);disk(c,fistX,fistY,6,'#fff4db');
 stroke(-14,-45,11,-45,'#17374a',4);
 const scarf=st===22?'#fff9d2':'#d85337';
 shape(c,[[lean+10,-72+body],[lean-12,-69+body],[-37,-77+body+wind],[-52,-75+body+wind],[-34,-82+body+wind],[lean,-76+body]],scarf);
 if(guard){c.strokeStyle='#f0ffd6';c.lineWidth=3;c.beginPath();c.arc(11,-56,38,-1,1);c.stroke()}
 if(attack&&hit>.35){c.beginPath();c.arc(lean+8,-54,47,-.9,.36);c.strokeStyle='#fff3ca99';c.lineWidth=3;c.stroke()}
 c.restore()
}
function card(c,g,i){
 const w=c.canvas.width,h=c.canvas.height;
 scenery(c,w,h,g.seed+i*11);
 const y=h*.79;
 c.fillStyle='#071e2c';c.fillRect(0,y,w,h-y);c.fillStyle='#b1d4df';c.fillRect(0,y,w,3);
 let n=g.names.length;
 const pos=n===2?[.275,.706]:[.14,.36,.66,.86];
 const swatches=[...accents];[swatches[0],swatches[g.seat]]=[swatches[g.seat],swatches[0]];
 pos.forEach((a,j)=>{
    const z=g.seat===j;
    figure(c,a*w,y,Math.round(h*(n===2?.46:.36)),a<.5?1:-1,z?6:j%2?1:5,5,swatches[j],false,i)
 });
 label(c,maps[g.mp]+'   /   '+contexts[g.kind],22,34,20,600,'#ecf5f7');
 label(c,(g.steps/30).toFixed(1)+' s',w-21,h-17,19,550,'#deeaf1','right');
 disk(c,w*.5,h*.52,31,'#0b2535eb');c.beginPath();c.arc(w*.5,h*.52,31,0,7);c.strokeStyle='#d9ece2a1';c.lineWidth=1.5;c.stroke();
 const x=w*.5,z=h*.52;shape(c,[[x-6,z-11],[x+10,z],[x-6,z+11]],'#fff6e0');
 label(c,String(i+1).padStart(2,'0'),20,h-17,20,650,'#9bc4d2');
}
function renderClips(){
 $('clips').innerHTML=data.clips.map((g,i)=>{
    const other=g.names.filter(n=>n!==data.entry).map(nameOf).join(' / ');
    return '<button data-key="'+i+'"><canvas class="thumb" aria-hidden="true" width="630" height="264"></canvas><span class="clipInfo"><span class="badge '+(g.result===0?'loss':'')+'">'+(g.result===0?T('负','Loss'):T('胜','Win'))+'</span><b>'+safe(titleFor(g))+'</b><span class="muted" title="'+safe(other)+'">'+safe(other)+'</span></span></button>'
 }).join('');
 $('clips').querySelectorAll('canvas').forEach((cv,i)=>card(cv.getContext('2d'),data.clips[i],i));
}
const art=document.createElement('canvas');art.width=1440;art.height=790;
function drawGame(){
 if(!trace)return;
 const c=screen,w=1440,h=790,p=trace.frames[at],n=film.names.length;
 const scale=Math.min((w-50)/trace.w,(h-160)/trace.h),X=x=>w/2+(x-trace.w/2)*scale,Y=y=>h-26-y*scale;
 const wall=clamp((at-600)/750,0,1)*(trace.w-3000)/2;
 const palette=[...accents];[palette[0],palette[film.seat]]=[palette[film.seat],palette[0]];
 c.drawImage(art,0,0);
 c.fillStyle='#031626b3';c.fillRect(0,124,X(wall),h-124);c.fillRect(X(trace.w-wall),124,w-X(trace.w-wall),h-124);
 for(let x of [X(wall),X(trace.w-wall)])line(c,x,Y(0),x,Y(trace.h),'#bbd6df8a',2);
 for(let [x,z,y] of [...trace.plats,[0,trace.w,0]]){
    c.fillStyle='#0b2033';c.fillRect(X(x),Y(y),scale*(z-x),y?8:26);
    c.fillStyle='#92bcca';c.fillRect(X(x),Y(y),scale*(z-x),3);
 }
 for(let [kind,owner,x,y] of trace.objects[at]||[]){
    if(kind===4)line(c,X(p[owner][0]),Y(p[owner][1]+1150),X(x),Y(y),palette[owner],4);
    if(kind===2)line(c,X(x),Y(y),X(p[owner][2]>0?trace.w:0),Y(y),palette[owner]+'d0',24);
    disk(c,X(x),Y(y),kind===3?7:11,palette[owner]);
 }
 const tags=[];
 const end=at===trace.frames.length-1;
 for(let j=0;j<n;j++){
    let [x,y,dir,st,f,hp,en,inv]=p[j],col=palette[j],x0=X(x),y0=Y(y);
    const cardW=(w-24)/n,l=12+cardW*j,bw=cardW-18;
    const cap=film.boss===j?3000:1000;
    const role=film.boss===j?'BOSS · ':j===film.seat?'◆ ':'';
    label(c,role+nameOf(film.names[j]),l+5,34,23,650,col,'left',bw-10);
    c.fillStyle='#153448';c.fillRect(l+5,48,bw,17);
    c.fillStyle=col;c.fillRect(l+5,48,bw*hp/cap,17);
    for(let i=0;i<3;i++){
        const k=(bw-8)/3;c.fillStyle='#213e50';c.fillRect(l+5+i*(k+4),71,k,6);
        c.fillStyle='#efd195';c.fillRect(l+5+i*(k+4),71,k*clamp((en-i*1000)/1000,0,1),6);
    }
    label(c,skills[film.skill[j]]+' · '+(hp>0?actions[st]:T('倒下','KO')),l+6,106,18,520,'#b2c8d6','left',bw-100);
    label(c,hp+' HP',l+4+bw,106,19,620,'#deedef','right');
    figure(c,x0,y0,scale*1800,dir,st,f,col,inv,st===0&&at>0&&trace.frames[at-1][j][0]===x?0:at);
    if(hp>0){
       const text=j===film.seat?T('初雪','Snow'):T(j+' 号','#'+j);
       tags.push({x:x0,head:y0-scale*1800,text,col});
    }
 }
 // Fan out labels without moving the fighters or altering recorded positions.
 // Reserve vertical space for a damage number during the impact flash.
 const occupied=[];
 for(const tag of tags.sort((a,b)=>a.x-b.x)){
    const {x,head,text,col}=tag;
    const nearby=tags.filter(t=>Math.abs(t.head-head)<42&&Math.abs(t.x-x)<65);
    const crowd=nearby.length>1;
    const shift=crowd?(nearby.indexOf(tag)-(nearby.length-1)*.5)*61:0;
    let tx=clamp(x+shift*.64,32,w-32);
    let ty=clamp(head-(crowd?47:15),148,h-55);
    for(let k=0;k<tags.length;k++){
       const other=occupied.find(r=>Math.abs(r.tx-tx)<60&&Math.abs(r.ty-ty)<26);
       if(!other)break;
       if(other.tx+60<w-32)tx=other.tx+60;
       else ty=ty>=176?ty-28:ty+28;
    }
    occupied.push({tx,ty});
    if(crowd||Math.abs(x-tx)>10)line(c,x,head-6,tx,ty+3,col+'ad',1.4);
    c.fillStyle='rgba(7,28,43,.94)';
    c.fillRect(tx-27,ty-18,54,23);
    label(c,text,tx,ty,16,700,col,'center',49);
 }
 for(let a of events){
    if(a[0]>at)break;
    if(at-a[0]>10||!['HIT','THROW','BLOCK'].includes(a[1]))continue;
    const [t,k,u,v,m,z]=a,pp=trace.frames[t][v],xx=X(pp[0]),yy=Y(pp[1]+1000);
    c.save();c.globalAlpha=1-(at-t)*.084;
    const color=k==='BLOCK'?'#89f4ff':'#ffe89f';
    for(let i=0;i<7;i++){
        const ang=i*.8976,l=scale*350+2.1*(at-t);
        line(c,xx+l*Math.cos(ang),yy+l*Math.sin(ang),xx+(l+12)*Math.cos(ang),yy+(l+12)*Math.sin(ang),color,2);
    }
    const hit='−'+(k==='THROW'?m:z);
    c.shadowBlur=3;c.shadowColor='#031622';
    label(c,hit,xx+16,yy-25-(at-t)*3,25,750,color);
    c.restore();
 }
 $('ending').hidden=!end;
 $('ending').textContent=film.result===1?(film.boss>=0?T('初雪所在队获胜','First Snow’s team wins'):T('初雪获胜','First Snow wins')):T('初雪落败','First Snow loses');
 timebar.value=at;
 $('timer').textContent=(at/30).toFixed(2)+' / '+(film.steps/30).toFixed(2) + T(' 秒　·　'+at+' 帧',' s · Frame '+at);
 let ev=events.findLast(e=>e[0]<=at&&at-e[0]<80&&['HIT','BLOCK','SUPER','KO','THROW','BURST','CATCH'].includes(e[1]));
 let text=T('淡青色角色是初雪。空格播放或暂停，左右键逐帧，Shift + 方向键跳一秒。','First Snow is in mint. Press Space to play or pause, ← or → to step one frame, or Shift and an arrow to jump one second.');
 if(ev){
   let [t,k,u,v,m,z]=ev;let name=nameOf(film.names[u]);
   if(k==='HIT'||k==='BLOCK')text=name+'　'+(moveNames[m]||T('攻击','Attack'))+'　→　'+nameOf(film.names[v])+(k==='BLOCK'?T(' 格挡',' blocks'):'')+'　−'+z+' HP';
   else text=name+'　'+eventNames[k];
   text=T('第 '+t+' 帧　/　','Frame '+t+' / ')+text;
 }
 $('eventInfo').textContent=text;
}
function step(ts){
 if(!showing||!trace)return;
 fraction+=Math.min(220,ts-prevTime)*.03*parseFloat($('speed').value);prevTime=ts;
 if(fraction>=1){
   at=Math.min(film.steps,at+Math.floor(fraction));fraction%=1;drawGame();
   if(at>=film.steps){play(false);return}
 }
 request=requestAnimationFrame(step);
}
function updateToggle(){
 $('toggle').textContent=showing?T('暂停','Pause'):film&&at>=film.steps?T('重播','Replay'):T('播放','Play');
}
function refreshFilmText(){
 $('clipName').textContent=titleFor(film)+'　·　'+maps[film.mp];
 $('clipInfo').textContent=film.names.map(nameOf).join(' / ')+T('　·　种子 ','　·　Seed ')+film.seed+'　·　'+film.id;
 $('shareURL').hidden=true;
 $('share').textContent=T('复制此帧链接','Copy frame link');
 updateToggle();
}
function play(v){
 cancelAnimationFrame(request);showing=v;prevTime=performance.now();fraction=0;
 if(v&&at>=film.steps)at=0;
 updateToggle();
 if(v)request=requestAnimationFrame(step);
}
function seek(t,run=false){if(!trace)return;at=clamp(Math.floor(t),0,film.steps);drawGame();play(run&&at<film.steps)}
async function watch(i,frame=null){
 window.pauseComparison?.();
 const round=++token,g=data.clips[i];if(!g)return;
 try{
    const raw=await decodeJson(g.frames);if(round!==token||g!==data.clips[i])return;
    film=g;trace=raw;at=0;events=trace.events;
    const c=art.getContext('2d');scenery(c,1440,790,g.seed);
    c.fillStyle='#071d2c';c.fillRect(0,0,1440,124);
    timebar.max=film.steps;$('speed').value='1×';
    refreshFilmText();
    strikes=events.filter(e=>['HIT','BLOCK','THROW'].includes(e[1])).map(e=>e[0]);
    $('marks').innerHTML=strikes.map(t=>'<i style="left:'+(t/g.steps*100)+'%"></i>').join('');
    if(!stage.open)stage.showModal();
    stage.focus();$('highlight').disabled=!strikes.length;
    if(frame!==null&&Number.isInteger(frame))seek(frame);
    else seek(g.focus==='last'?g.steps-150:0,true);
 }catch(e){notify(T('无法播放，请用新版浏览器打开战报。','Replay unavailable. Please use a recent browser.'));console.error(e)}
}
$('clips').onclick=e=>{let c=e.target.closest('button');if(c)watch(Number(c.dataset.key))};
stage.onclose=()=>{
 token++;play(false);trace=null;
 if(new URLSearchParams(location.search).has('clip'))updateLocation(null,null,'#replays');
};
$('share').onclick=async()=>{
 play(false);
 const u=reportLink(film,at);
 const field=$('shareURL');field.value=u.href;
 try{
   await navigator.clipboard.writeText(u.href);
   $('share').textContent=T('已复制','Copied');
   setTimeout(()=>$('share').textContent=T('复制此帧链接','Copy frame link'),2000);
 }catch{
   field.hidden=false;field.focus();field.select();
 }
};
$('close').onclick=()=>stage.close();
$('toggle').onclick=()=>{play(!showing);stage.focus()};
$('less').onclick=()=>seek(at-1);$('more').onclick=()=>seek(at+1);
$('last').onclick=()=>seek(film.steps-150,true);
$('highlight').onclick=()=>{let k=strikes.find(i=>i>at+2)??strikes[0];seek(Math.min(k+1,film.steps))};
timebar.oninput=()=>seek(Number(timebar.value));
document.addEventListener('keydown',e=>{
 if(!stage.open||!trace||e.target.matches('select,input[readonly]'))return;
 if(e.code==='Space'&&!e.target.closest('button')){e.preventDefault();play(!showing)}
 if(['ArrowLeft','ArrowRight'].includes(e.code)){e.preventDefault();seek(at+(e.code==='ArrowLeft'?-1:1)*(e.shiftKey?30:1))}
});
const query=params;
startPublicVersion(query.get('v')||SNOW[0].version);
const firstClip=data.clips.findIndex(c=>c.id===query.get('clip'));
if(firstClip>=0&&(!query.has('v')||query.get('v')===data.version)){
 watch(firstClip,query.has('frame')?Number(query.get('frame')):null);
}
