'use strict';
// Static labels live beside the markup. The same match objects drive both languages.
const params = new URLSearchParams(location.search);
function preferredLanguage() {
  const requested = params.get('lang');
  if (requested === 'en' || requested === 'zh') return requested;
  try {
    if (localStorage.getItem('first-snow-language') === 'en') return 'en';
  } catch { /* Reading local storage is optional, including in the offline report. */ }
  return 'zh';
}
let lang = preferredLanguage();
const T = (zh, en) => lang === 'en' ? en : zh;
const languages = {
  zh: {
    maps: {dojo:'道场', rooftop:'屋顶', bamboo:'竹林', bridge:'断桥', dock:'码头', tower:'高塔', harbor4:'港口', temple4:'古寺', arena4:'演武场', crown6:'王冠庭院'},
    skills: {blink:'瞬身', chain:'锁链', wave:'气功波', counter:'架势反击', rush:'突进斩', mine:'地雷'},
    contexts: {duel:'单挑', ffa:'四人战', raid:'上山', boss:'守擂', show:'强手加赛'},
    actions: ['移动','格挡','轻拳一','轻拳二','轻拳三','重击','挑飞','空轻','空重','下砸','落地','投技','摔击','被投','冲刺','受击','浮空','倒地','起身','防住','破防','技能','大招','锁定','被拉','反击','替身','倒下','蓄跳'],
    moveNames: ['轻拳一','轻拳二','轻拳三','重击','挑飞','空轻','空重','下砸','投技','瞬身','气功波','架势反击','突进斩','锁链','地雷','瞬身大招','光束','反击大招','突进大招','锁链大招','地裂'],
    events: {SUPER:'发动大招', THROW:'投技命中', KO:'倒下', BURST:'使用替身', CATCH:'锁链抓取'}
  },
  en: {
    maps: {dojo:'Dojo', rooftop:'Rooftop', bamboo:'Bamboo', bridge:'Bridge', dock:'Dock', tower:'Tower', harbor4:'Harbor', temple4:'Temple', arena4:'Arena', crown6:'Crown Court'},
    skills: {blink:'Blink', chain:'Chain', wave:'Wave', counter:'Counter', rush:'Rush', mine:'Mine'},
    contexts: {duel:'Duel', ffa:'Free-for-all', raid:'Raid', boss:'Boss defense', show:'Exhibition'},
    actions: ['Move','Guard','Jab 1','Jab 2','Jab 3','Heavy','Launcher','Air jab','Air heavy','Slam','Landing','Throw','Throwing','Thrown','Dash','Hit','Air hit','Knockdown','Getting up','Blocking','Guard break','Skill','Super','Locked','Pulled','Counter','Burst','KO','Jump startup'],
    moveNames: ['Jab 1','Jab 2','Jab 3','Heavy','Launcher','Air jab','Air heavy','Slam','Throw','Blink','Wave','Counter','Rush','Chain','Mine','Blink super','Beam','Counter super','Rush super','Chain super','Fissure'],
    events: {SUPER:'uses a super', THROW:'lands a throw', KO:'is knocked out', BURST:'uses a burst', CATCH:'lands a chain grab'}
  }
};
let {maps, skills, contexts, actions, moveNames, events: eventNames} = languages[lang];
const rosterEN = {
  gptfull:'GPT-6.3 · 2 hours', gptnormal:'GPT-6.3 · 1 hour', gptfish:'GPT-6.3 · 10 min',
  doubao:'Doubao Seed Evolving', qwen:'Qwen4 Max'
};
const runsEN = {v1:'Original · 21', v2:'Tuned · 21', v3:'Challenge · 31', v4:'Revised · 31'};
const titlesEN = {
  '瞬身对决':'Blink showdown', '迎战锁链':'Against the chain', '混战收尾':'The last survivor',
  '对空追击':'An aerial follow-up', '与突进斩交手':'Facing Rush', '失守的一局':'A lost duel',
  '独守王冠庭院':'Defending Crown Court', '组队上山':'Taking on the boss', '四方交锋':'Four-way fight',
  '迎战 Astra Low':'Facing Astra Low', '攻破地雷阵':'Past the mines', '锁链与高台':'Chains and platforms',
  '冲刺后的空隙':'After the dash', '同招较量':'A mirror match', '失守与反击':'A close loss'
};
const titleFor = c => T(c.title, titlesEN[c.title] || 'Match replay');
const versionLabel = d => T(d.name, runsEN[d.version] || d.version.toUpperCase());
const seatName = i => T(`${i} 号位`, `Seat ${i}`);
const rankLabel = n => T(`第 ${n} 名`, '#'+n);
const languageButtons = ['language','viewerLanguage'];
const queryOne = s => document.querySelector(s);
const staticLabels = Array.from(document.querySelectorAll('[data-en]'), el => [el, el.textContent]);
const ariaLabels = Array.from(document.querySelectorAll('[data-aria-en]'), el => [el, el.getAttribute('aria-label')]);
const heroZH = [queryOne('.hero h1').innerHTML, queryOne('.hero p').innerHTML];
const descriptionZH = queryOne('meta[name="description"]').content;

function translateShell() {
  ({maps, skills, contexts, actions, moveNames, events: eventNames} = languages[lang]);
  document.documentElement.lang = T('zh-CN','en');
  document.title = T('初雪 · 武林大会 | First Snow', 'First Snow · EP15 Fight Report');
  queryOne('meta[name="description"]').content = T(descriptionZH,
    'Explore First Snow’s independent EP15 tournament results, frame-by-frame replays, training notes and source code.');
  for (const [el, zh] of staticLabels) el.textContent = T(zh, el.dataset.en);
  for (const [el, zh] of ariaLabels) el.setAttribute('aria-label', T(zh, el.dataset.ariaEn));
  queryOne('.brand b').textContent = T('初雪','First Snow');
  queryOne('.brand span').textContent = T('FIRST SNOW','EPISODE 15');
  queryOne('.hero h1').innerHTML = T(heroZH[0],'First Snow<span>EP 15</span>');
  queryOne('.hero p').innerHTML = T(heroZH[1],
    'A jab lands in five frames. The bot sees its rival six frames late.<br> Two networks in a single C++ file predict moves and damage.');
  $('guide').href = repo+'/blob/main/'+T('README.md','README.en.md');
  for (const id of languageButtons) {
    const btn = $(id);
    btn.textContent = T('English','中文');
    btn.setAttribute('aria-label', T('Switch to English','切换到中文'));
    btn.lang = T('en','zh-CN');
  }
}

function reportLink(clip=null, frame=null) {
  const u = new URL('https://justmiku39.github.io/first-snow-ep15/');
  u.searchParams.set('lang', lang);
  u.searchParams.set('v', data.version);
  if (selected !== 'gptfull' && Object.hasOwn(data.vs, selected)) u.searchParams.set('op',selected);
  if (clip) {
    u.searchParams.set('clip', clip.id);
    if (Number.isInteger(frame)) u.searchParams.set('frame', String(frame));
    u.hash = 'replays';
  }
  return u;
}
function updateLocation(clip=null, frame=null, hash=location.hash) {
  if (location.protocol === 'file:') return;
  const url = !clip && hash==='#compare' && window.comparisonLocation && !$('compare').hidden ? window.comparisonLocation() : reportLink(clip, frame);
  history.replaceState(null, '', url.search + (clip ? url.hash : hash));
}
function switchLanguage() {
  lang = T('en','zh');
  try {localStorage.setItem('first-snow-language',lang)} catch {}
  const inViewer = stage.open && trace;
  const anchor = Array.from(document.querySelectorAll('section:not([hidden]), .beneath'))
    .reverse().find(e => e.getBoundingClientRect().top <= 40);
  const prevY = anchor?.getBoundingClientRect().top;
  const openNotes = Array.from($('about').querySelectorAll('details'), d=>d.open);
  translateShell();
  renderRun(true);
  $('about').querySelectorAll('details').forEach((el,i)=>{el.open=!!openNotes[i]});
  if (inViewer) {
    refreshFilmText();
    drawGame();
    updateLocation(film,at);
  } else {
    updateLocation();
  }
  if (anchor && prevY!==undefined) {
    const shift = anchor.getBoundingClientRect().top-prevY;
    if (Math.abs(shift)>1) window.scrollBy({top:shift,behavior:'instant'});
  }
}
