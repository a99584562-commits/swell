import {makeRenderer} from "./render.js"
const $=id=>document.getElementById(id)
const text=(id,value)=>{if($(id).textContent!==value)$(id).textContent=value}
const coarse=matchMedia("(pointer:coarse)")
const waves=[
  ["Поинт","4–8","Длинный склон и плавный вход в трубу","M0 37Q8 35 17 35C29 35 34 21 41 23S46 40 60 36Q66 34 74 36"],
  ["Риф","7–11","Быстрый разгон и просторная труба","M0 36Q8 36 14 31T24 27C29 26 35 12 40 14S45 37 58 35Q64 33 74 37"],
  ["Гигант","11–16","Отвесная стена и самая длинная труба","M0 36C12 29 16 42 23 33S35 3 40 4S47 38 57 35Q63 32 74 38"],
  ["Раскат","3–5","Пологая волна для длинных дуг","M0 36C12 33 16 38 25 34S38 24 44 31S54 33 74 36"],
  ["Шторм","8–14","Крутой склон и короткие секции","M0 36Q12 34 15 26T23 21C30 26 34 8 39 9S46 37 57 35Q64 33 74 38"]
]
const suits=[["Закат","#fb6537"],["Лагуна","#32bfbe"],["Ультрафиолет","#9c75ff"],["Пингвин","#202837"],["Акула","#86a9c2"],["Утёнок","#ffce38"]]
const boards=[["Шортборд","2,00","Универсальная доска для первых заездов"],["Фиш","1,78","Быстрые перекладки и вращения"],["Лонгборд","2,74","Устойчивость и длинные дуги"],["Ган","2,42","Скорость и контроль на больших волнах"]]
const prefs={
  camera:["Камера","За спиной","От первого лица","Общий план"],
  assist:["Удержание линии","Выкл","Вкл"],hud:["Интерфейс","Выкл","Вкл"],
  hints:["Подсказки","Выкл","Вкл"],sound:["Шум прибоя","Выкл","Вкл"],
  quality:["Графика","Авто","Экономная","Высокая"]
}
const cfg={wave:0,suit:0,board:0,camera:0,assist:1,hud:1,hints:1,quality:0,sound:1,best:0}
try{
  const saved=JSON.parse(localStorage.getItem("swell.v1")||"{}")
  for(const key of Object.keys(cfg)){
    const max=({wave:5,suit:6,board:4,best:1e9})[key]??prefs[key]?.length-1
    if(Number.isInteger(saved[key])&&saved[key]>=0&&saved[key]<max)cfg[key]=saved[key]
  }
}catch{}
const save=()=>{try{localStorage.setItem("swell.v1",JSON.stringify(cfg))}catch{}}
let api,draw,screen="load",playing=false,angle=0,ambience,prev=0,clock=0,scale=1
const held=new Set(),pressed=new Set()
function sound(){
  if(!cfg.sound||!window.AudioContext)return
  if(ambience){ambience.context.resume().catch(()=>{});return}
  const context=new AudioContext(),buffer=context.createBuffer(1,context.sampleRate*5,context.sampleRate)
  const samples=buffer.getChannelData(0)
  for(let i=0;i<samples.length;i++)samples[i]=2*Math.random()-1
  function layer(hz){
    const src=context.createBufferSource(),filter=context.createBiquadFilter(),gain=context.createGain()
    src.buffer=buffer;src.loop=true
    filter.type="lowpass";filter.frequency.value=hz;gain.gain.value=0
    src.connect(filter).connect(gain).connect(context.destination);src.start(0,Math.random()*4)
    return (freq,volume)=>{
      filter.frequency.setTargetAtTime(freq,context.currentTime,.12)
      gain.gain.setTargetAtTime(volume,context.currentTime,.12)
    }
  }
  const swell=layer(270),spray=layer(1400)
  ambience={context,update(s){
    const vol=cfg.sound&&!document.hidden?(screen==="ride"?1:.23):0
    const force=Math.min(1,s[2]/10),sub=Math.min(1,s[11])
    swell(280+force*220-sub*160,vol*(.26+.1*Math.sin(s[19]*1.3)+force*.19+s[18]*.26+sub*.15))
    spray(900+2400*force,vol*(1-sub)*(.024+.087*force+.025*Math.abs(s[20])+.09*s[23]+.03*s[24]))
  }}
}
const state=()=>new Float32Array(api.memory.buffer,api.status(),35)
function message(n){
  const ptr=api.message(n),memory=new Uint8Array(api.memory.buffer)
  return ptr?new TextDecoder().decode(memory.subarray(ptr,memory.indexOf(0,ptr))):""
}
function select(key,n){
  const [cmd,id,list]={wave:[1,"waves",waves],suit:[2,"suits",suits],board:[3,"boards",boards]}[key]
  const index=(n+list.length)%list.length
  cfg[key]=index;api.command(cmd,index)
  Array.from($(id).children).forEach((el,i)=>el.setAttribute("aria-pressed",i===index))
  text("name",waves[cfg.wave][0]);text("summary",waves[cfg.wave][2]);text("spec",boards[cfg.board][2])
  save()
}
function choices(id,key,list,label){
  list.forEach((v,i)=>{
    const el=document.createElement("button")
    el.innerHTML=label(v,i);el.onclick=()=>select(key,i)
    $(id).append(el)
  })
  select(key,cfg[key])
}
function toggle(key,advance=true){
  const options=prefs[key]
  if(advance)cfg[key]=(cfg[key]+1)%(options.length-1)
  if(key==="assist"||key==="camera")api.command(key==="assist"?5:4,cfg[key])
  if(key==="sound"){
    $("sound").setAttribute("aria-pressed",!!cfg.sound)
    if(advance)sound()
  }
  if(key==="quality")scale=1
  $("pref-"+key).innerHTML=options[0]+"<b>"+options[1+cfg[key]]+"</b>"
  if(advance)save()
}
function clear(){
  held.clear();pressed.clear()
  document.querySelectorAll(".down").forEach(el=>el.classList.remove("down"))
}
function show(next){
  clear()
  if(screen==="gear")api.command(8,0)
  if(next==="gear"){api.command(8,1);angle=0}
  if(next==="home"&&playing){api.command(7,0);playing=false}
  api.command(6,+(playing&&next!=="ride"))
  const s=state()
  cfg.best=Math.max(cfg.best,Math.floor(s[26]));save()
  text("best",cfg.best?"Рекорд  "+cfg.best+" м":"")
  text("result",waves[s[7]%5][0]+" · "+Math.floor(s[4])+" м")
  text("stats",s[6]+" очк.   ·   Рекорд "+cfg.best+" м")
  document.activeElement?.blur()
  $(screen).hidden=true;screen=next;$(screen).hidden=false
  $(screen).scrollTop=0;document.body.dataset.screen=screen
  prev=clock=0
}
function start(){sound();api.command(0,0);playing=true;show("ride")}
function back(){show(playing?"pause":"home")}
function rotate(){angle=(angle+1)%4;api.command(9,angle)}
async function full(){
  try{
    if(document.fullscreenElement)await document.exitFullscreen()
    else await document.documentElement.requestFullscreen()
  }catch{text("full","Полный экран недоступен")}
}
function setup(){
  choices("waves","wave",waves,([name,h,_,path],i)=>'<small>0'+(i+1)+'</small><b>'+name+'</b><span>'+h+' м</span><svg aria-hidden="true" viewBox="-2 0 78 42"><path fill="currentColor" opacity=".11" d="'+path+'V42H0Z"/><path fill="none" stroke="currentColor" stroke-width="2.3" d="'+path+'"/></svg>')
  choices("suits","suit",suits,([name,color])=>'<i style="background:linear-gradient(130deg,'+color+' 56%,#edf6ec 56% 65%,#0d2d3f 65%)"></i>'+name)
  choices("boards","board",boards,([name,len])=>name+'<span>'+len+' м</span>')
  for(const key in prefs){
    const el=document.createElement("button");el.id="pref-"+key;el.onclick=()=>toggle(key)
    $("prefs").append(el);toggle(key,false)
  }
  for(const b of document.querySelectorAll("[data-show]"))b.onclick=()=>show(b.dataset.show)
  for(const b of document.querySelectorAll(".back"))b.onclick=back
  $("start").onclick=$("restart").onclick=start
  $("stop").onclick=()=>show("pause");$("resume").onclick=()=>show("ride")
  $("quit").onclick=()=>show("home");$("rotate").onclick=rotate
  $("sound").onclick=()=>toggle("sound");$("camera").onclick=()=>toggle("camera")
  $("full").onclick=full;$("full").hidden=!document.fullscreenEnabled
  document.onfullscreenchange=()=>text("full",document.fullscreenElement?"Выйти из полного экрана":"На весь экран")
  document.addEventListener("keydown",keyDown)
  document.addEventListener("keyup",e=>held.delete(e.code))
  for(const b of document.querySelectorAll("[data-key]")){
    const code=b.dataset.key
    b.onpointerdown=e=>{
      e.preventDefault();b.setPointerCapture(e.pointerId)
      held.add(code);pressed.add(code);b.classList.add("down")
    }
    b.onlostpointercapture=b.onpointercancel=b.onpointerup=()=>{held.delete(code);b.classList.remove("down")}
    b.oncontextmenu=e=>e.preventDefault()
  }
  window.onblur=()=>{clear();if(screen==="ride")show("pause")}
  document.onvisibilitychange=()=>{
    if(document.hidden){window.onblur();ambience?.context.suspend()}
    else ambience?.context.resume().catch(()=>{})
  }
  window.onpagehide=()=>{cfg.best=Math.max(cfg.best,Math.floor(state()[26]));save()}
}
function keyDown(e){
  if(e.ctrlKey||e.altKey||e.metaKey||e.repeat)return
  const k=e.code
  if(k==="KeyM")return toggle("sound")
  if(k==="KeyF")return full()
  if(k==="Escape")return screen==="ride"?show("pause"):screen==="pause"?show("ride"):screen!=="home"&&back()
  if(k==="Enter"||k==="Space"){
    if(screen!=="ride"&&document.activeElement?.matches("button:focus-visible"))return
    e.preventDefault()
    if(screen==="home")return start()
    if(screen==="pause")return show("ride")
    if(screen!=="ride")return back()
  }
  const dir=k==="ArrowLeft"?-1:k==="ArrowRight"?1:0
  if(screen==="gear"){
    if(dir)select("suit",cfg.suit+dir)
    if(k==="ArrowUp"||k==="ArrowDown")select("board",cfg.board+(k==="ArrowUp"?-1:1))
    if(k==="KeyC")rotate()
    return
  }
  if(screen==="home"){
    if(dir)return select("wave",cfg.wave+dir)
    if(k==="KeyI")return show("gear")
    if(k==="KeyW"||k==="KeyS")start()
  }
  if(screen==="home"||screen==="pause"){
    if(k==="KeyK")show("guide")
    if(k==="KeyO")show("settings")
  }
  if(screen!=="ride")return
  if(k==="KeyR")return start()
  if(k==="KeyC")return toggle("camera")
  if(k==="KeyH")return toggle("hud")
  if(k==="KeyT")return toggle("assist")
  held.add(k);pressed.add(k)
}
function hud(s){
  const [phase,recovery,speed,distance,,,score,index,skip]=s
  const touch=coarse.matches,stand=phase===3&&!recovery
  const paddle=touch?"Грести":"W",jump=touch?"Встать":"Пробел",turn=touch?"← / →":"A / D"
  const canMount=recovery===3&&s[12]<.68,canStand=phase===1&&!recovery
  $("ride").dataset.phase=recovery?"fall":skip?"skip":["paddle","catch","rise","surf"][phase]
  $("meters").hidden=!cfg.hud
  text("profile",waves[index%5][0])
  text("speed",Math.round(speed*3.6)+" км/ч")
  text("distance",Math.floor(distance)+" м");text("points",score+" очк.")
  let hint="",trick=""
  if(recovery){
    hint=["",message(1),paddle+" · Держи, чтобы всплыть",canMount?(touch?"На доску":"Пробел · На доску"):paddle+" · Подплыви к доске","Возвращаемся на доску"][recovery]
  }else if(skip)hint="Следующая волна · "+waves[(index+1)%5][0]+"  "+waves[(index+1)%5][1]+" м"
  else if(!phase)hint=touch?"Держи «Грести» до сигнала":"Держи W · Грести     /     S · Пропустить волну"
  else if(canStand)hint=jump+" · Волна подхватила!"
  else if(stand){
    if(s[14]>0)hint="В трубе · "+s[14].toFixed(1)+" с"
    else if(s[15]>0)hint=touch?"Грэб / Хвост":"G / B · Захват доски"
    else if(distance<42)hint=turn+" · К гребню / вниз по склону"
    if(s[16]>0)trick=message(0)
  }
  $("hint").classList.toggle("hot",canMount||canStand)
  text("hint",cfg.hints?hint:"");text("trick",cfg.hud?trick:"")
  if(touch){
    $("stunts").hidden=!stand
    text("jump",stand?"Присесть":recovery?"На доску":"Встать")
    text("brake",stand?"Назад":"Пропуск")
    text("paddle",stand?"Вперёд":recovery?"Плыть":"Грести")
  }
}
function resize(){
  const target=cfg.quality===2?2100000:cfg.quality===1?420000:(coarse.matches?720000:1250000)*scale
  const ratio=Math.min(devicePixelRatio,Math.sqrt(target/(innerWidth*innerHeight)))
  const w=Math.max(2,Math.round(innerWidth*ratio)),h=Math.max(2,Math.round(innerHeight*ratio))
  if($("sea").width!==w||$("sea").height!==h){$("sea").width=w;$("sea").height=h}
}
let frames=0,elapsed=0
function frame(now){
  if(screen==="load")return
  const dt=prev?Math.min(.1,(now-prev)/1000):1/60
  prev=now
  if(!cfg.quality&&(!playing||screen==="ride")){
    elapsed+=dt
    if(++frames===50){
      if(elapsed>1.55)scale=Math.max(.35,scale*.76)
      else if(elapsed<.98)scale=Math.min(1,scale+.06)
      frames=elapsed=0
    }
  }
  resize()
  clock+=dt*120
  const ticks=Math.floor(clock)
  clock-=ticks
  const key=k=>+(held.has(k)||pressed.has(k))
  if(ticks){
    const flags=key("Space")+2*key("KeyG")+4*key("KeyX")+8*key("KeyB")+16*key("KeyE")
    api.stepGame(key("KeyD")-key("KeyA"),key("KeyW")-key("KeyS"),flags,ticks)
    pressed.clear()
  }
  draw(dt,key("KeyQ"),screen)
  const s=state()
  if(screen==="ride")hud(s)
  ambience?.update(s)
  requestAnimationFrame(frame)
}
function failure(err){
  console.error(err)
  $(screen).hidden=true;screen="load";$("load").hidden=false;document.body.dataset.screen=screen
  text("status","Не удалось запустить Swell. Обнови страницу или открой её в браузере с поддержкой WebGL 2 и WebAssembly.")
  $("load").querySelector("a").hidden=false
}
async function boot(){
  const wasi={fd_close:()=>8,fd_write:()=>8,fd_seek:()=>8}
  const response=await fetch("game.wasm")
  if(!response.ok)throw Error(response.statusText)
  api=(await WebAssembly.instantiate(await response.arrayBuffer(),{wasi_snapshot_preview1:wasi})).instance.exports
  api._initialize()
  draw=await makeRenderer($("sea"),api)
  setup()
  api.stepGame(0,0,0,155)
  show("home")
  $("sea").addEventListener("webglcontextlost",()=>failure(Error("WebGL context lost")))
  frame(performance.now())
}
boot().catch(failure)
