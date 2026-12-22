'use strict';
// Replay only. Geometry and timings come from a local trace of the unmodified referee.
const actions=['移动','格挡','轻拳一','轻拳二','轻拳三','重击','挑飞','空轻','空重','下砸','落地','投技','摔击','被投','冲刺','受击','浮空','倒地','起身','防住','破防','技能','大招','锁定','被拉','反击','替身','倒下','蓄跳'];
const accents=['#96f2ed','#ff9a79','#f9cf74','#c7a8ff','#ff9fd6','#95cfff'];
const moveNames=['轻拳一','轻拳二','轻拳三','重击','挑飞','空轻','空重','下砸','投技','瞬身','气功波','架势反击','突进斩','锁链','地雷','瞬身大招','光束','反击大招','突进大招','锁链大招','地裂'];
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
    return '<button data-key="'+i+'"><canvas class="thumb" aria-hidden="true" width="630" height="264"></canvas><span class="clipInfo"><span class="badge '+(g.result===0?'loss':'')+'">'+(g.result===0?'负':'胜')+'</span><b>'+safe(g.title)+'</b><span class="muted" title="'+safe(other)+'">'+safe(other)+'</span></span></button>'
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
 let end=at===trace.frames.length-1;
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
    label(c,skills[film.skill[j]]+' · '+(hp>0?actions[st]:'倒下'),l+6,106,18,520,'#b2c8d6');
    label(c,hp+' HP',l+4+bw,106,19,620,'#deedef','right');
    figure(c,x0,y0,scale*1800,dir,st,f,col,inv,st===0&&at>0&&trace.frames[at-1][j][0]===x?0:at);
    if(hp>0){
        const yLabel=y0-scale*1800-12;
        c.fillStyle='rgba(7,28,43,.85)';
        const txt=j===film.seat?'初雪':j+' 号';
        const labelX=clamp(x0,28,w-28);
        c.fillRect(labelX-24,yLabel-18,48,22);
        label(c,txt,labelX,yLabel,16,700,col,'center');
    }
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
 $('ending').textContent=film.result===1?(film.boss>=0?'初雪所在队获胜':'初雪获胜'):'初雪落败';
 timebar.value=at;
 $('timer').textContent=(at/30).toFixed(2)+' / '+(film.steps/30).toFixed(2)+' 秒　·　'+at+' 帧';
 let ev=events.findLast(e=>e[0]<=at&&at-e[0]<80&&['HIT','BLOCK','SUPER','KO','THROW','BURST','CATCH'].includes(e[1]));
 let text='淡青色角色是初雪。空格播放或暂停，左右键逐帧，Shift + 方向键跳一秒。';
 if(ev){
   let [t,k,u,v,m,z]=ev;let name=nameOf(film.names[u]);
   if(k==='HIT'||k==='BLOCK')text=name+'　'+(moveNames[m]||'攻击')+'　→　'+nameOf(film.names[v])+(k==='BLOCK'?' 格挡':'')+'　−'+z+' HP';
   else text=name+'　'+({SUPER:'发动大招',THROW:'投技命中',KO:'倒下',BURST:'使用替身',CATCH:'锁链抓取'})[k];
   text='第 '+t+' 帧　/　'+text;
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
function play(v){
 cancelAnimationFrame(request);showing=v;prevTime=performance.now();fraction=0;
 if(v&&at>=film.steps)at=0;
 $('toggle').textContent=v?'暂停':film&&at>=film.steps?'重播':'播放';
 if(v)request=requestAnimationFrame(step);
}
function seek(t,run=false){if(!trace)return;at=clamp(Math.floor(t),0,film.steps);drawGame();play(run&&at<film.steps)}
async function watch(i,frame=null){
 const round=++token,g=data.clips[i];if(!g)return;
 try{
    const raw=await decodeJson(g.frames);if(round!==token||g!==data.clips[i])return;
    film=g;trace=raw;at=0;events=trace.events;
    const c=art.getContext('2d');scenery(c,1440,790,g.seed);
    c.fillStyle='#071d2c';c.fillRect(0,0,1440,124);
    timebar.max=film.steps;$('speed').value='1×';
    $('clipName').textContent=film.title+'　·　'+maps[g.mp];
    $('clipInfo').textContent=g.names.map(nameOf).join(' / ')+'　·　种子 '+g.seed+'　·　'+g.id;
    strikes=events.filter(e=>['HIT','BLOCK','THROW'].includes(e[1])).map(e=>e[0]);
    $('marks').innerHTML=strikes.map(t=>'<i style="left:'+(t/g.steps*100)+'%"></i>').join('');
    if(!stage.open)stage.showModal();
    stage.focus();$('highlight').disabled=!strikes.length;
    $('shareURL').hidden=true;$('share').textContent='复制此帧链接';
    if(frame!==null&&Number.isInteger(frame))seek(frame);
    else seek(g.focus==='last'?g.steps-150:0,true);
 }catch(e){notify('无法播放，请用新版浏览器打开战报。');console.error(e)}
}
$('clips').onclick=e=>{let c=e.target.closest('button');if(c)watch(Number(c.dataset.key))};
stage.onclose=()=>{
 token++;play(false);trace=null;
 if(location.protocol!=='file:'&&new URLSearchParams(location.search).has('clip')){
   history.replaceState(null,'','?v='+encodeURIComponent(data.version)+'#replays');
 }
};
$('share').onclick=async()=>{
 play(false);
 const u=new URL('https://justmiku39.github.io/first-snow-ep15/');
 u.searchParams.set('v',data.version);u.searchParams.set('clip',film.id);
 u.searchParams.set('frame',String(at));u.hash='replays';
 const field=$('shareURL');field.value=u.href;
 try{
   await navigator.clipboard.writeText(u.href);
   $('share').textContent='已复制';
   setTimeout(()=>$('share').textContent='复制此帧链接',2000);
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
 if(e.code==='Space'){e.preventDefault();play(!showing)}
 if(['ArrowLeft','ArrowRight'].includes(e.code)){e.preventDefault();seek(at+(e.code==='ArrowLeft'?-1:1)*(e.shiftKey?30:1))}
});
const query=new URLSearchParams(location.search);
startPublicVersion(query.get('v')||SNOW[0].version);
const firstClip=data.clips.findIndex(c=>c.id===query.get('clip'));
if(firstClip>=0&&(!query.has('v')||query.get('v')===data.version)){
 watch(firstClip,query.has('frame')?Number(query.get('frame')):null);
}
