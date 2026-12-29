"use strict";
const ICONS={
  github:'<path d="M9 19c-4 1.2-4-2-6-2m12 5v-3.9a3.4 3.4 0 0 0-.9-2.7c3-.3 6-1.5 6-6.5A5 5 0 0 0 18.7 5c.2-.9.1-2-.3-3 0 0-1.1 0-3.5 1.3a13 13 0 0 0-6 0C6.5 2 5.4 2 5.4 2c-.4 1-.5 2.1-.3 3a5 5 0 0 0-1.4 3.9c0 5 3 6.2 6 6.5A3.4 3.4 0 0 0 9 18.1V22"/>',
  download:'<path d="M12 3v12m-5-5 5 5 5-5M4 16v4h16v-4"/>',
  play:'<path d="m7 4 15 8-15 8z" fill="currentColor" stroke="none"/>',
  sprout:'<path d="M12 21v-9M12 12C5 12 2 8 3 3c6 0 9 3 9 9Zm0 0c7 0 10-4 9-9-6 0-9 3-9 9Z"/><path d="M5 21h14l-2-4H7z" fill="#ffcb98"/>',
  book:'<path d="M12 6C8 3 5 3 2 4v16c4-1 7 0 10 2 3-2 6-3 10-2V4c-3-1-6-1-10 2Z"/><path d="M12 6v16" fill="none"/>',
  game:'<path d="M6 7h12c4 0 6 6 5 11-1 3-5 1-7-2H8c-2 3-6 5-7 2C0 13 2 7 6 7Z"/><path d="M5 11h5m-2.5-2.5v5m8.5-2.5h.1m4 2h.1" stroke="#101729" fill="none"/>',
  shield:'<path d="M12 2c3 3 6 4 9 5v6c0 5-4 8-9 10-5-2-9-5-9-10V7c3-1 6-2 9-5Z"/><rect x="8" y="10" width="8" height="7" rx="1" fill="#101729"/><path d="M10 10V8a2 2 0 0 1 4 0v2" fill="none"/><path d="M12 13v1" stroke="#fff"/>',
  grid:'<rect x="3" y="3" width="7" height="7" rx="1"/><rect x="14" y="3" width="7" height="7" rx="1"/><rect x="3" y="14" width="7" height="7" rx="1"/><rect x="14" y="14" width="7" height="7" rx="1"/>',
  pet:'<path d="M5 5V2l5 3h4l5-3v3l3 4v7l-4 4H6l-4-4V9z"/><path d="M8 11h.1m7.9 0h.1M10 15l2 2 2-2"/>',
  math:'<path d="M4 6h7M7.5 2.5v7M15 6h7M4 15l7 7m0-7-7 7m11-5h7m-7 4h7"/>',
  star:'<path d="m12 2 2.9 6 6.6.9-4.8 4.7 1.2 6.6-5.9-3.1-5.9 3.1 1.2-6.6-4.8-4.7L9.1 8z"/>',
  screen:'<path d="M3 9V4h5m8 0h5v5M3 15v5h5m8 0h5v-5"/>',
  chat:'<path d="M4 3h16a2 2 0 0 1 2 2v10a2 2 0 0 1-2 2h-7l-5 5v-5H4a2 2 0 0 1-2-2V5a2 2 0 0 1 2-2zM7 10h.1m4.9 0h.1m4.9 0h.1"/>',
  arrow:'<path d="M4 12h15m-6-6 6 6-6 6"/>',
  usb:'<path d="M12 21V3m-3 3 3-3 3 3M12 15l-6-4V7m6 6 6-4V6"/><circle cx="12" cy="21" r="2" fill="currentColor"/><circle cx="6" cy="7" r="2"/><rect x="16" y="3" width="4" height="4"/>',
  home:'<path d="m3 10 9-8 9 8v11H3z"/><path d="M9 21v-7h6v7"/>',
  reset:'<path d="M3 11a9 9 0 1 1 2.5 7M3 4v7h7"/>',
  wifi:'<path d="M2 8a16 16 0 0 1 20 0M5 12a11 11 0 0 1 14 0m-11 4a6 6 0 0 1 8 0m-4 4h.1"/>',
  lock:'<rect x="5" y="10" width="14" height="11" rx="2"/><path d="M8 10V6a4 4 0 0 1 8 0v4"/>',
};
const icon=(name)=>'<svg viewBox="0 0 24 24" aria-hidden="true" focusable="false">'+(ICONS[name]||'')+'</svg>';
const artwork=(group,room=false)=>'<svg aria-hidden="true" focusable="false" viewBox="'+(room?'0 0 214 121':'0 0 62 62')+'">'+CYD_ART[group].map(([x,y,w,h,r,c])=>'<rect x="'+x+'" y="'+y+'" width="'+w+'" height="'+h+'" rx="'+r+'" fill="'+c+'"/>').join('')+'</svg>';
document.querySelectorAll("[data-icon]").forEach(e=>e.innerHTML=icon(e.dataset.icon));
const apps=[
 ["Pet","pet",0,"#c87084"],["Games","games",1,"#8467b0"],["Science","science",2,"#3f99ab"],["Math","math",null,"#428b5b"],["Read","read",3,"#4f86bf"],["Spelling","spelling",null,"#a56eaa"],["Parents","parents",9,"#556783"],["Jokes","jokes",4,"#bb8a43"]
];
const demos={
 launcher:["Explore the launcher","Tap any of the eight apps to explore a small browser version of CYD Kids."],
 pet:["Meet Pixel","Feed, play with and rest your little friend. Care actions improve its stats; the real device saves progress over time."],
 math:["Math practice","Choose an answer, earn a coin when correct, and select Next. You can try again if you miss."],
 stars:["Star Catch","Catch six moving stars in 25 seconds. Tap the highlighted square as quickly as you can!"],
 games:["Offline games","Choose one of seven arcade activities from the ILI934x and 4-inch release."],
 science:["Science practice","Try a sample multiple-choice question."],
 read:["Reading practice","Try a simple reading question."],
 spelling:["Spelling practice","Choose the correctly spelled word."],
 parents:["Parent controls","The real device protects settings with a four-digit PIN. The browser demo does not ask for a PIN or change a device."],
 jokes:["Jokes","Reveal a punchline, then try another sample joke."],
 memory:["Memory Match","Find all three matching pairs."],
 colors:["Color Hunt","Tap the tile matching the target color."],
 trail:["Number Trail","Tap numbers in order from 1 to 6."],
 sum:["Sum Sprint","Solve five addition challenges."],
 pattern:["Patterns","Find the next number in the sequence."],
 race:["Number Race","Tap numbers in order for 30 seconds."],
};
const quizzes={
 math:[["2 + 3 = ?",["4","5","6"],1],["4 + 2 = ?",["6","7","8"],0],["7 − 3 = ?",["3","5","4"],2],["3 + 3 = ?",["5","6","7"],1]],
 science:[["Which needs sunlight to grow?",["Rock","Plant","Spoon"],1],["What do we breathe?",["Air","Sand","Water"],0],["What is frozen water?",["Steam","Rain","Ice"],2]],
 read:[["Which animal says meow?",["Dog","Cat","Cow"],1],["What do you read?",["Book","Chair","Shoe"],0],["Which word means big?",["Tiny","Blue","Large"],2]],
 spelling:[["Choose the correct word.",["Apel","Apple","Aple"],1],["Choose the correct word.",["School","Scool","Skool"],0],["Choose the correct word.",["Frend","Friand","Friend"],2]]
};
const jokes=[["Why did the teddy bear say no to dessert?","It was already stuffed!"],["Why did the math book look sad?","It had too many problems!"],["What do you call a bear with no teeth?","A gummy bear!"]];
const shuffled=(a)=>{a=[...a];for(let i=a.length-1;i>0;i--){const j=Math.floor(Math.random()*(i+1));[a[i],a[j]]=[a[j],a[i]];}return a;};
const pick=(max)=>Math.floor(Math.random()*max);
const another=(n,max=6)=>(n+1+pick(max-1))%max;
const colors=[["RED","#a62a3b"],["BLUE","#285bbd"],["GREEN","#23804d"],["PINK","#b23e8b"],["GOLD","#926018"],["TEAL","#147c84"]];
class Console{
 constructor(root,mode){
  this.root=root;this.mode="launcher";this.coins=0;this.pet={food:65,fun:70,rest:80};this.q={};this.jokeIndex=0;this.jokeReveal=false;this.timer=0;this.flipTimer=0;this.game=null;
  root.innerHTML='<div class="console-shell-left"><button type="button" class="console-home" aria-label="Return to launcher" title="Home">'+icon("home")+'</button></div><div class="console-screen"><div class="screen-head"><span>CYD Kids</span><span class="coin" aria-label="Demo coins">0 coins</span>'+icon("wifi")+'<span class="battery" aria-hidden="true"></span></div><div class="screen-content"></div></div><div class="console-shell-right"><button type="button" class="console-reset" aria-label="Restart current activity" title="Restart activity">'+icon("reset")+'</button><div class="speaker" aria-hidden="true"></div></div>';
  this.els={content:root.querySelector(".screen-content"),coins:root.querySelector(".coin")};
  root.querySelector(".console-home").addEventListener("click",()=>this.open("launcher"));
  root.querySelector(".console-reset").addEventListener("click",()=>this.open(this.mode,true));
  this.els.content.addEventListener("click",e=>{const b=e.target.closest("button");if(!b||b.disabled)return;if(b.dataset.open){this.open(b.dataset.open);return}if(b.dataset.action)this.action(b.dataset.action,b.dataset.value)});
  this.open(mode);
 }
 destroyTimers(){clearInterval(this.timer);clearTimeout(this.flipTimer);this.timer=0;this.flipTimer=0;}
 open(mode,reset=false){
  if(!demos[mode])mode="launcher";
  this.destroyTimers();this.mode=mode;this.feedback="";
  if(quizzes[mode]){if(!this.q[mode]||reset)this.q[mode]={index:0,answer:-1,correct:false};}
  if(mode==="jokes"){this.jokeReveal=false;if(reset)this.jokeIndex=0;}
  if(["stars","memory","colors","trail","sum","pattern","race"].includes(mode))this.initGame(mode);
  else this.game=null;
  this.render();
  if(this.root.dataset.console==="demo"){document.querySelector("#demo-title").textContent=demos[mode][0];document.querySelector("#demo-desc").textContent=demos[mode][1];document.querySelectorAll("[data-demo]").forEach(b=>b.setAttribute("aria-pressed",String(b.dataset.demo===mode)));}
 }
 addCoins(n){this.coins+=n;this.els.coins.textContent=this.coins+" coins";}
 title(name,back="launcher"){return '<div class="screen-title"><button type="button" class="back-btn" data-open="'+back+'" aria-label="Back">←</button><strong>'+name+'</strong></div>'}
 btn(label,act,value="",extra=""){return '<button type="button" class="screen-btn" data-action="'+act+'" data-value="'+value+'" '+extra+'>'+label+'</button>'}
 render(){
  this.els.coins.textContent=this.coins+" coins";
  const el=this.els.content;const m=this.mode;
  if(m==="launcher"){
   el.innerHTML='<div class="launcher">'+apps.map(([label,mode,group,color])=>'<button type="button" class="app-tile" data-open="'+mode+'" style="--tile:'+color+'">'+(group!==null?artwork(group):'<span style="font-size:clamp(24px,10cqw,40px);line-height:1.1">'+(mode==="math"?'＋−':'ABC')+'</span>')+'<span>'+label+'</span></button>').join('')+'</div>';return;
  }
  if(m==="pet"){
   el.innerHTML=this.title("Pixel — Baby")+'<div class="pet-room">'+artwork(11,true)+'</div><div class="pet-stats">'+Object.entries(this.pet).map(([name,value])=>'<div>'+name[0].toUpperCase()+name.slice(1)+' '+value+'<meter min="0" max="100" value="'+value+'"></meter></div>').join('')+'</div><div class="screen-actions">'+this.btn("Feed","care","food")+this.btn("Play","care","fun")+this.btn("Rest","care","rest")+'</div><p class="screen-feedback" role="status">'+(this.feedback||"Take care of Pixel!")+'</p>';return;
  }
  if(quizzes[m]){
   const q=this.q[m], [prompt,answers,correct]=quizzes[m][q.index];
   el.innerHTML=this.title(demos[m][0])+'<div class="quiz-question">'+prompt+'</div><div class="quiz-answers">'+answers.map((answer,i)=>'<button type="button" data-action="answer" data-value="'+i+'" class="'+(q.answer===i?(q.correct?'correct':'wrong'):'')+'" '+(q.correct?'disabled':'')+'>'+answer+'</button>').join('')+'</div><p class="screen-feedback" role="status">'+(q.correct?"Correct! +1 coin":q.answer>=0?"Try again!":"Choose an answer.")+'</p>'+this.btn("Next","next","",q.correct?"":"disabled");return;
  }
  if(m==="games"){
   const gameList=[["Memory","memory"],["Color Hunt","colors"],["Star Catch","stars"],["Number Trail","trail"],["Sum Sprint","sum"],["Patterns","pattern"],["Number Race","race"],["Quiz","math"]];
   el.innerHTML=this.title("Games")+'<div class="game-menu">'+gameList.map(([name,mode])=>'<button type="button" class="screen-btn" data-open="'+mode+'">'+name+'</button>').join('')+'</div>';return;
  }
  if(m==="jokes"){
   const [q,a]=jokes[this.jokeIndex];
   el.innerHTML=this.title("Jokes")+'<div class="joke-card"><p>'+q+'</p>'+(this.jokeReveal?'<p style="color:#ffdb62">'+a+'</p>':'')+'</div>'+this.btn(this.jokeReveal?"Next joke":"Reveal punchline","joke");return;
  }
  if(m==="parents"){
   el.innerHTML=this.title("Parents")+'<div class="parents-info"><p><strong>Settings are PIN-protected on the device.</strong></p><p>Learning: Grade K–5 and difficulty</p><p>Wi-Fi, updates, brightness and touch</p><p>SD card files and device monitor</p><a href="https://github.com/gametimesav/cyd-kids/blob/main/PARENT-SETUP.md">Read the parent guide ↗</a></div>';return;
  }
  this.renderGame();
 }
 initGame(m){
  const g=this.game={score:0,time:m==="race"?30:25,active:false,done:false,target:0,matched:[],first:-1,second:-1,feedback:"",board:shuffled([0,1,2,3,4,5])};
  if(m==="memory")g.board=shuffled([0,1,2,0,1,2]);
  if(m==="stars"||m==="colors")g.target=pick(6);
  if(m==="sum"||m==="pattern")this.newProblem();
 }
 newProblem(){
  const g=this.game;g.board=shuffled([0,1,2,3,4,5]);
  if(this.mode==="sum"){g.a=1+pick(3);g.b=1+pick(6-g.a);g.target=g.a+g.b-1;g.prompt=g.a+" + "+g.b+" = ?";}
  else{const step=pick(2)?1:-1;const a=step===1?1+pick(3):4+pick(3);g.target=a+step*3-1;g.prompt=[a,a+step,a+2*step,"?"].join(", ");}
 }
 startTimed(){
  const g=this.game;if(g.active||g.done)return;
  g.active=true;g.started=performance.now();g.lastMove=g.started;g.feedback=this.mode==="stars"?"Catch the star!":"Tap 1 first.";this.renderGame();
  this.timer=setInterval(()=>{
   if(!this.game||this.game!==g||!g.active){this.destroyTimers();return;}
   const now=performance.now();const time=Math.max(0,(this.mode==="race"?30:25)-Math.floor((now-g.started)/1000));let changed=time!==g.time;g.time=time;
   if(!time){this.finish(this.mode==="stars"&&g.score>=3?1:0,"Time is up!");return;}
   if(this.mode==="stars"&&now-g.lastMove>=2000){g.target=another(g.target);g.lastMove=now;changed=true;}
   if(changed)this.updateTimed();
  },100);
 }
 updateTimed(){
  const g=this.game,el=this.els.content;
  const time=el.querySelector("[data-timer]");if(time)time.textContent=g.time+"s";
  if(this.mode==="stars")el.querySelectorAll("[data-action=tile]").forEach((b,i)=>{const current=i===g.target;if(current!==b.classList.contains("active")){b.classList.toggle("active",current);b.innerHTML=current?icon("star"):"";b.setAttribute("aria-label",current?"Catch star, tile "+(i+1):"Empty tile "+(i+1));}});
 }
 finish(reward,msg="Great job!"){
  const g=this.game;if(g.done)return;g.done=true;g.active=false;this.destroyTimers();if(reward)this.addCoins(reward);
  g.feedback=msg+(reward?" +"+reward+" coin"+(reward!==1?"s":""):"");this.renderGame();
 }
 renderGame(){
  const g=this.game,m=this.mode,el=this.els.content;if(!g)return;
  const timed=m==="stars"||m==="race";
  const goal={stars:6,memory:3,colors:5,trail:6,sum:5,pattern:5,race:0}[m];
  const prompts={stars:"Catch the moving star!",memory:"Find the matching pairs",colors:"Find "+colors[g.target][0],trail:"Find number "+(g.target+1),sum:g.prompt,pattern:g.prompt,race:"Tap number "+(g.target+1)};
  let tiles="";
  for(let i=0;i<6;i++){
   let label="",cls="",style="",aria="Tile "+(i+1);
   if(m==="stars"){if(i===g.target&&!g.done){label=icon("star");cls="active";aria="Catch star, tile "+(i+1);}else aria="Empty tile "+(i+1);}
   else if(m==="memory"){const shown=g.done||g.matched.includes(i)||i===g.first||i===g.second;label=shown?["SUN","MOON","TREE"][g.board[i]]:"?";if(g.matched.includes(i))cls="matched";aria=shown?label+" tile":"Hidden tile "+(i+1);}
   else if(m==="colors"){[label]=colors[g.board[i]];style="background:"+colors[g.board[i]][1];aria=label;}
   else{label=g.board[i]+1;if(m==="trail"&&g.board[i]<g.target)cls="matched";aria="Number "+label;}
   tiles+='<button type="button" class="'+cls+'" style="'+style+'" aria-label="'+aria+'" data-action="tile" data-value="'+i+'" '+(g.done||(timed&&!g.active)?"disabled":"")+'>'+label+'</button>';
  }
  const score=(m==="race"?"Score: ":"Score: ")+g.score+(goal?" / "+goal:"");
  const footer=g.done?this.btn("Play again","restart"):timed&&!g.active?this.btn("Start "+(m==="stars"?"25-second":"30-second")+" game","start"):'<p class="screen-feedback" role="status">'+(g.feedback||"Tap a tile")+'</p>';
  el.innerHTML=this.title(demos[m][0],"games")+'<div class="scoreline"><span>'+score+'</span>'+(timed?'<span data-timer>'+g.time+'s</span>':'<span>'+prompts[m]+'</span>')+'</div><div class="star-board '+(m==="stars"?"":"number")+'">'+tiles+'</div>'+(g.done?'<p class="screen-feedback" role="status">'+g.feedback+'</p>':'')+footer;
 }
 action(act,value){
  const m=this.mode;
  if(act==="care"){this.pet[value]=Math.min(100,this.pet[value]+15);this.feedback={food:"Yum! Pixel loved that.",fun:"Pixel is happy!",rest:"Pixel feels refreshed."}[value];this.render();return;}
  if(act==="answer"){const q=this.q[m];if(q.correct)return;q.answer=Number(value);q.correct=q.answer===quizzes[m][q.index][2];if(q.correct)this.addCoins(1);this.render();return;}
  if(act==="next"){const q=this.q[m];if(q.correct){q.index=(q.index+1)%quizzes[m].length;q.answer=-1;q.correct=false;this.render();}return;}
  if(act==="joke"){if(this.jokeReveal){this.jokeIndex=(this.jokeIndex+1)%jokes.length;this.jokeReveal=false;}else this.jokeReveal=true;this.render();return;}
  if(act==="restart"){this.open(m,true);return;}
  if(act==="start"){this.startTimed();return;}
  if(act!=="tile"||!this.game||this.game.done)return;
  const g=this.game,i=Number(value);
  if(m==="memory"){
   if(g.second>=0||g.first===i||g.matched.includes(i))return;
   if(g.first<0){g.first=i;g.feedback="Find its match.";this.renderGame();return;}
   if(g.board[g.first]===g.board[i]){g.matched.push(g.first,i);g.first=-1;g.score++;if(g.score===3){this.finish(3);return;}g.feedback="Nice match!";}
   else{g.second=i;g.feedback="Try again!";this.flipTimer=setTimeout(()=>{if(this.game===g){g.first=g.second=-1;g.feedback="Find the matching pairs.";this.renderGame();}},900);}
   this.renderGame();return;
  }
  if(m==="stars"||m==="race"){if(!g.active)return;if(performance.now()-g.started>=(m==="stars"?25000:30000)){g.time=0;this.finish(m==="stars"&&g.score>=3?1:0,"Time is up!");return;}}
  const good=m==="stars"?i===g.target:g.board[i]===g.target;
  if(!good){g.feedback="Try again!";this.renderGame();return;}
  g.score++;g.feedback="Great job!";
  if(m==="stars"){if(g.score===6){this.finish(2);return;}g.target=another(g.target);g.lastMove=performance.now();}
  else if(m==="colors"){if(g.score===5){this.finish(2);return;}g.target=another(g.target);g.board=shuffled(g.board);}
  else if(m==="trail"){if(g.score===6){this.finish(2);return;}g.target++;}
  else if(m==="sum"||m==="pattern"){if(g.score===5){this.finish(2);return;}this.newProblem();}
  else if(m==="race"){if(g.score>=99){this.finish(0);return;}g.target=(g.target+1)%6;if(g.target===0)g.board=shuffled(g.board);}
  this.renderGame();
 }
}
const hero=new Console(document.querySelector('[data-console="hero"]'),"launcher");
const demo=new Console(document.querySelector('[data-console="demo"]'),"stars");
document.querySelectorAll("[data-demo]").forEach(b=>b.addEventListener("click",()=>demo.open(b.dataset.demo)));
document.querySelectorAll("[data-size]").forEach(b=>b.addEventListener("click",()=>selectSize(b.dataset.size)));
function selectSize(size){
 document.querySelectorAll("[data-size]").forEach(b=>b.setAttribute("aria-pressed",String(b.dataset.size===size)));
 document.querySelectorAll("[data-board-size]").forEach(r=>r.hidden=r.dataset.boardSize!==size);
 document.querySelector("#board-hint").textContent=size==="small"?"Classic and battery-equipped 2.8-inch CYD boards. Check your LCD controller.":"LCDWIKI E32R40T resistive touch. Select ST7796 manually; skip the 2.8-inch detector.";
}
selectSize("small");
async function refreshVersions(){
 const items=[...document.querySelectorAll("[data-version]")];
 const loaded=await Promise.all(items.map(async e=>{try{const r=await fetch(e.dataset.version+".ota.json",{cache:"no-store"});if(!r.ok)throw new Error();const m=await r.json();if(!/^\d+\.\d+\.\d+$/.test(m.version))throw new Error();e.textContent=m.version;return true;}catch{return false;}}));
 const count=loaded.filter(Boolean).length;
 document.querySelector("#release-status").textContent=count===items.length?"Versions verified from published OTA manifests.":count?"Some live manifests unavailable; showing last documented versions where needed.":"Last documented release versions.";
}
refreshVersions();
const menu=document.querySelector(".menu-toggle"),nav=document.querySelector("#nav-links");
menu.addEventListener("click",()=>{const open=menu.getAttribute("aria-expanded")!=="true";menu.setAttribute("aria-expanded",String(open));nav.classList.toggle("open",open);});
nav.addEventListener("click",e=>{if(e.target.closest("a")){menu.setAttribute("aria-expanded","false");nav.classList.remove("open");}});
