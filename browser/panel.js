// SPDX-License-Identifier: MPL-2.0
const svg=$('panel'), P=fm1Panel(svg), NS=svg.namespaceURI
const defs=P.el('defs',{})
function ramp(id,colors,attrs={}){
  const grad=P.el('linearGradient',{id,x1:0,y1:0,x2:0,y2:1,...attrs},defs)
  colors.forEach(([offset,color])=>P.el('stop',{offset,'stop-color':color},grad))
}
ramp('alloy',[[0,'#627676'],[.011,'#3e5052'],[.25,'#304246'],[1,'#263538']],{x2:.13})
ramp('dial',[[0,'#646c70'],[.05,'#464e52'],[.22,'#343a3d'],[1,'#171a1d']],{x2:.34})
ramp('cap',[[0,'#596164'],[.06,'#40484b'],[.9,'#303539'],[1,'#292f30']])
ramp('ivory',[[0,'#fff'],[.12,'#edeee7'],[.8,'#daddd5'],[.94,'#d4d8cf'],[1,'#a5aaa4']])
ramp('smoke',[[0,'#adb0b4'],[.08,'#93969a'],[.9,'#818588'],[1,'#56595d']])
const body=svg.querySelector('rect')
body.setAttribute('fill','url(#alloy)')
body.setAttribute('stroke','#576166')
body.setAttribute('stroke-width',1.5)
for(const [x,y] of [[40,41],[960,41],[40,315],[960,315]]){
  P.el('circle',{cx:x,cy:y,r:5.4,fill:'#202729',stroke:'#646c6d','stroke-width':.6})
  P.el('path',{d:`M${x-2},${y+2}l4 -4`,stroke:'#0d1112','stroke-width':2})
}
P.text(svg,418,311,'H U N T    /    D E V   2',14).setAttribute('class','tag')
for(const g of [...P.buttons,...P.keys].map(o=>o.g)){
  const face=g.firstChild,lip=face.cloneNode(false)
  lip.setAttribute('transform','translate(0 3)')
  lip.setAttribute('fill','#141718')
  lip.setAttribute('class','lip')
  lip.setAttribute('stroke','#13171a')
  g.prepend(lip)
}
for(const k of Object.values(P.knobs)){
  const {g,x,y,r}=k
  const face=g.querySelector('.knobface')
  const foot=P.el('circle',{cx:x,cy:y+3,r:r+1,fill:'#121619'},g)
  g.insertBefore(foot,face)
  for(let i=-10;i<=10;i++){
    const mark=P.el('path',{d:`M${x} ${y-r-8}v${i%5?2:4}`,stroke:i%5?'#748084':'#a8b6b6','stroke-width':i%5?1:1.7,transform:`rotate(${i*13} ${x} ${y})`},g)
    g.insertBefore(mark,face)
  }
  k.ind.setAttribute('stroke','#f8f7ec')
}
const pages=[
  ['Home','Rate Cluster Slew Hunt','Play Night Insects. Hold Wood, then add Bell. Pin while holding both. Tap Pin alone to clear it.'],
  ['Arp','Root Scale Span Pull','Set the pitch collection for tuned strikes. Hold lower keys to choose an exact set of notes.'],
  ['Edit','Fin Square Ring Child','Mix the four sound sources. Press EDIT again to enter Wings.'],
  ['Env','Bright Decay Return Burst','Shorten Decay for dry taps. Raise Burst to bring out the little rolls near Night.'],
  ['Lfo','A→B B→A Chaos Drift','Feedback couples the two sides. Drift bends free clock rates.'],
  ['Fx','Time Feedback Delay Reverb','The delay repeats across the stereo field. Turn knob 1 to leave tempo sync.'],
  ['Glo','Tempo Clock-A Clock-B Echo','Sync clocks and echoes to one tempo. Turn HOME knob 1 for a free clock.'],
  ['Seq','Density-A Density-B Rolls Hits','Set the chance of a strike for each side and the chance and length of a roll.'],
  ['Wings','Color Touch Rise Fall','Sweep K1 through all four colors. Hold a pad and press a lower note deeper to add color. Tap B to pin the blend.']
]
const patches=['Night Insects','Bare Teeth','Loose Springs','Rain Glass','Swarm','Slow Lantern','Snapshot']
const btnNames=['Delay and reverb','Hold both clocks','Pluck envelope','Coupling and chaos','Mix or Wings','Tempo and sync','Focus rates','Capture a Snapshot','Pitch set','Strike density and rolls','Play or stop','Force a step','Down one octave','Up one octave']
const padNames=['Wood','Bell','Reed','Fold','Pin','Chaos','Solo']
const regularNames=['Step A','Step B','Ping A','Ping B','Both','Chaos','Solo']
const pads=[...document.querySelectorAll('[data-pad]')]
const keyRole=[]
const noteName=i=>['C','C♯','D','D♯','E','F','F♯','G','G♯','A','A♯','B'][(i+53)%12]+(Math.floor((i+53)/12)-1)
const zone=m=>m<16?0:m<48?1:m<82?2:3
const algos=['Bare','Loose','Night','Glass']
const anchors=[...document.querySelectorAll('[data-point]')]
const algo=$('algo')
let activeSlide=false
function setAlgorithm(n){dispatch('algorithm',n)}
algo.oninput=()=>{setAlgorithm(+algo.value);algo.style.setProperty('--percent',algo.value+'%')}
algo.onpointerdown=event=>{activeSlide=true;algo.setPointerCapture(event.pointerId)}
for(const event of ['lostpointercapture','pointerup','pointercancel','blur'])algo.addEventListener(event,()=>{activeSlide=false})
for(const mark of anchors)mark.onclick=()=>setAlgorithm(+mark.dataset.point)
$('wings').onclick=()=>info?.[6]?tap(PANEL_BTN.HOME):dispatch('wings')
const letters=Array(27),keyMap={}
for(const [keys,map] of [[PANEL_WHITE_K,'qwertyuiasdfghjk'],[PANEL_BLACK_K,'1234567890-']]){
  keys.forEach((id,i)=>{letters[id]=map[i];keyMap[map[i]]=id})
}
const help=$('help'),magnify=$('magnify')
$('labels').onclick=()=>{
  const on=!document.body.classList.toggle('bare')
  $('labels').setAttribute('aria-pressed',String(on))
}
$('guide').onclick=()=>{
  releaseAll()
  help.showModal()
  help.scrollTop=0
}
$('scope').onclick=$('zoom').onclick=()=>{magnify.showModal();copyLCD()}
for(const dlg of [help,magnify]){
  dlg.querySelector('.close').onclick=()=>dlg.close()
  dlg.addEventListener('click',e=>{if(e.target===dlg&&e.clientX!==0){
    const b=dlg.getBoundingClientRect()
    if(e.clientX<b.left||e.clientX>b.right||e.clientY<b.top||e.clientY>b.bottom)dlg.close()
  }})
}
for(const [name,params] of pages){
  const row=document.createElement('div')
  row.innerHTML='<b>'+name+'</b><span>'+params.replaceAll('-',' ').split(/ (?=[A-Z][a-z])/).join(' · ')+'</span>'
  $('table').append(row)
}
function caption(g,x,y,txt,size=14,color='#d8dcdd'){
  const text=P.text(g,x,y,txt,size,color)
  text.setAttribute('class','overlay')
  return text
}
const kNames=P.byRole.slice(3).map(k=>caption(k.g,k.x,145,'',15))
caption(P.byRole[0].g,215,145,'Focus')
caption(P.byRole[1].g,215,249,'Morph')
const roles=['Space','Freeze','Gate','Chaos','Mix','Sync','Rates','Patch','Pitch','Rolls']
const bNames=roles.map((t,id)=>{
  const g=P.buttons[id].g,f=g.querySelector('.btnface')
  const x=+f.getAttribute('x')+27,y=+f.getAttribute('y')
  return caption(g,x,y+45,t,12,'#ced2d3')
})
// Secondary legends leave the printed hardware labels visible.
for(let id=0;id<10;id++)P.buttons[id].g.querySelector('.btn').setAttribute('dy',-6)
caption(P.buttons[12].g,113,332,'Octave−')
caption(P.buttons[13].g,211,332,'Octave+')
let info,msgTimer
const context2d=id=>$(id).getContext('2d',{alpha:false})
const lcd=context2d('lcd'),field=context2d('field'),large=context2d('large')
const imageData=lcd.createImageData(240,240)
const colorLut=new Uint32Array(65536),rgba=new Uint32Array(imageData.data.buffer)
for(let v=0;v<65536;v++){
  const p=((v>>8)|(v<<8))&65535
  colorLut[v]=0xff000000 | ((p&31)*255/31<<16) | ((p>>5&63)*255/63<<8) | ((p>>11)*255/31|0)
}
function say(msg){
  clearTimeout(msgTimer);$('status').textContent=msg
  msgTimer=setTimeout(()=>$('status').textContent='',2300)
}
function copyLCD(){large.drawImage($('lcd'),0,0)}
function label(el,val){if(el.textContent!==val)el.textContent=val}
function describe(g,val){
  if(g.getAttribute('aria-label')!==val){
    label(g.querySelector('title'),val);g.setAttribute('aria-label',val)
  }
}
function paint({pixels,bank:written,info:a,lights:[b,k,db,dk]}){
  for(let i=0;i<pixels.length;i++)rgba[i]=colorLut[pixels[i]]
  lcd.putImageData(imageData,0,0)
  field.drawImage($('lcd'),0,0)
  if(magnify.open)copyLCD()
  P.lights(b|((b>>14&1)<<10),k,db,dk)
  const [page,patch,run,focus,frozen,morph,wings,pin,blocked,queued,color,touch,rise,fall]=a
  if(blocked&&!info?.[8])warn('The current Snapshot could not be verified. Writing is disabled to preserve it.')
  if(written&&!blocked){
    keepBank(written)
    say(sessionOnly?'This session only':'Saved in this browser')
  }
  if(!activeSlide){
    algo.value=String(morph)
    algo.style.setProperty('--percent',morph+'%')
  }
  const touching=pads.slice(0,4).some(btn=>btn.classList.contains('held'))
  label($('pin'),pin&&!touching?'Clear':'Pin')
  label($('coach'),touching?'Pin while holding':pin?'Tap Clear to release':wings?'Stack colors, then pin':'Hold a color to enter')
  if(info&&a.every((v,i)=>v===info[i]))return
  info=a
  const [name,names,hint]=pages[wings?8:page]
  const alg=algos[zone(morph)]
  label($('patchId'),patch===6?'Saved patch':'Preset 0'+(patch+1))
  label($('patch'),patches[patch])
  $('play').classList.toggle('on',!!run)
  label($('verb'),run?'Stop':'Play')
  label($('part'),['A','B','AB'][focus])
  label($('sound'),alg)
  label($('mode'),morph)
  label($('val'),morph)
  algo.setAttribute('aria-valuetext',alg+' '+morph)
  anchors.forEach((el,i)=>el.classList.toggle('active',i===zone(morph)))
  $('wings').setAttribute('aria-pressed',String(!!wings))
  pads.slice(0,4).forEach((pad,i)=>pad.style.setProperty('--level',a[14+i]+'%'))
  pads[4].classList.toggle('pinned',!!pin)
  pads[4].setAttribute('aria-pressed',String(!!pin))
  label($('run'),queued?'Pending':frozen?'Held':run?'Playing':'Ready')
  label($('page'),name)
  label($('steps'),queued?'Stop to save':wings?(pin?'Blend pinned':'Color '+color):frozen?'Clocks held':pin?'Wings pinned':'Focus '+['A','B','A + B'][focus])
  label($('hint'),queued?'Stop, release the keys and wait three seconds for SAVED. Snapshot stores the patch. Wings is temporary.':hint)
  label(bNames[4],wings?'Mix':page===2?'→ Wings':'Mix / W')
  const labels=names.split(' ')
  kNames.forEach((el,i)=>{
    const val=labels[i].replace('-',' ')
    label(el,val)
    describe(P.byRole[3+i].g,'Knob '+(i+1)+' · '+val+(wings?' '+a[10+i]:''))
  })
  describe(P.byRole[0].g,'Focus '+['A','B','A and B'][focus])
  describe(P.byRole[1].g,'Algorithm · '+alg+' '+morph)
  describe(P.byRole[2].g,'Preset · '+patches[patch])
  const dial=P.byRole[1]
  dial.angle=morph*2.7-135
  dial.ind.setAttribute('transform','rotate('+dial.angle+' '+dial.x+' '+dial.y+')')
  for(let i=20;i<27;i++){
    const role=(wings?padNames:regularNames)[i-20]
    label(keyRole[i],role)
    describe(P.keys[i].g,noteName(i)+' · '+role+' · '+letters[i].toUpperCase())
  }
}
function identify(g,name,role='button'){
  g.setAttribute('role',role);g.setAttribute('aria-label',name);g.setAttribute('tabindex','0')
  P.el('title',{},g).textContent=name
}
function tap(id){dispatch('tap',id)}
function turn(k,n){
  if(!n)return
  if(k.role==='master'){
    master=clamp(master+n*72,0,4096)
    dispatch('master',master)
    k.angle=master/4096*270-135
    say('Master '+Math.round(master/4096*100)+'%')
  }else{
    dispatch('enc',k.role,n)
    k.angle=(k.angle+n*11)%360
  }
  k.ind.setAttribute('transform',`rotate(${k.angle} ${k.x} ${k.y})`)
}
function wireKnob(el,k){
  let drag
  el.addEventListener('pointerdown',e=>{
    if(e.button!==0||drag)return
    el.setPointerCapture(e.pointerId);k.g.classList.add('pressed')
    drag={y:e.clientY,id:e.pointerId,moved:false}
    if(!context)startAudio()
  })
  el.addEventListener('pointermove',e=>{
    if(drag?.id!==e.pointerId)return
    const px=e.shiftKey?24:k.role===1?7:k.role<=2?18:info[6]||info[0]===1||info[0]===7?9:5
    let steps=Math.trunc((drag.y-e.clientY)/px)
    if(steps){drag.moved=true;drag.y-=steps*px;turn(k,steps)}
  })
  function drop(e){
    if(drag?.id!==e.pointerId)return
    if(!drag.moved&&e.type==='pointerup')turn(k,e.shiftKey?-1:1)
    drag=null;k.g.classList.remove('pressed')
  }
  for(const type of ['pointercancel','pointerup','lostpointercapture'])el.addEventListener(type,drop)
  let acc=0,prev=0
  el.addEventListener('wheel',e=>{
    if(e.ctrlKey)return
    e.preventDefault()
    let d=e.deltaY
    if(e.timeStamp-prev>130||Math.sign(d)!==Math.sign(acc))acc=0
    prev=e.timeStamp
    acc+=d*(e.deltaMode?16:1)
    const unit=k.role<=2?48:20
    if(Math.abs(acc)>=unit){
      turn(k,-Math.sign(acc)*Math.min(k.role<=2||e.shiftKey?1:4,Math.trunc(Math.abs(acc)/unit)))
      acc=0
    }
  },{passive:false})
  el.addEventListener('keydown',e=>{
    if(['ArrowRight','ArrowUp','Enter','ArrowLeft','ArrowDown'].includes(e.key)){
      e.preventDefault()
      turn(k,e.key==='ArrowLeft'||e.key==='ArrowDown'?-1:1)
    }
  })
}
for(const k of Object.values(P.knobs)){
  identify(k.g,({MASTER:'Master volume',SELECT:'Focus',PRESETS:'Choose preset',ALGORITHM:'Morph'})[k.label]||k.name)
  wireKnob(k.g,k)
}
P.knobs.MASTER.ind.setAttribute('transform',`rotate(${master/4096*270-135} 105 100)`)
$('play').onclick=()=>tap(10)
$('prev').onclick=()=>turn(P.byRole[2],-1)
$('next').onclick=()=>turn(P.byRole[2],1)
for(const {g,bit,label:name} of P.buttons){
  g.id='b'+bit
  identify(g,name+' · '+btnNames[bit])
  g.addEventListener('pointerdown',e=>{
    if(e.button!==0)return
    g.setPointerCapture(e.pointerId)
    g.classList.add('pressed')
    tap(bit)
  })
  g.addEventListener('lostpointercapture',()=>g.classList.remove('pressed'))
  g.addEventListener('keydown',e=>{if(e.key==='Enter'&&!e.repeat)tap(bit)})
}
const held=new Map()
function release(id){
  const note=held.get(id)
  if(!note)return
  held.delete(id)
  if([...held.values()].some(h=>h.i===note.i))return
  P.keys[note.i].g.classList.remove('pressed')
  pads[note.i-20]?.classList.remove('held')
  dispatch('key',note.i,0,0)
}
function hold(id,i,p,gesture=false){
  let note=held.get(id)
  if(note?.i!==i){
    release(id)
    note={i,v:Math.round(43+p*84),force:-1}
    held.set(id,note)
    P.keys[i].g.classList.add('pressed')
    if(gesture||info[6])pads[i-20]?.classList.add('held')
  }
  const force=i<20?Math.round(p*990):0
  if(note.force!==force){
    note.force=force
    dispatch(gesture?'pad':'key',i,note.v,force)
  }
}
function slide(e,i){
  // Vertical motion changes pressure without jumping to another pitch.
  const r=P.keys[i].g.querySelector('.keyface').getBoundingClientRect()
  hold(e.pointerId,i,clamp((e.clientY-r.top)/r.height,0,1))
}
for(const pad of pads){
  const i=+pad.dataset.pad
  pad.addEventListener('pointerdown',e=>{
    if(e.button!==0)return
    e.preventDefault();pad.setPointerCapture(e.pointerId)
    const r=pad.getBoundingClientRect()
    hold(e.pointerId,i,clamp((e.clientY-r.top)/r.height,0,1),true)
  })
  pad.addEventListener('contextmenu',e=>e.preventDefault())
  for(const ev of ['lostpointercapture','pointerup','pointercancel'])pad.addEventListener(ev,e=>release(e.pointerId))
  pad.addEventListener('keydown',e=>{if(e.key==='Enter'&&!e.repeat){e.preventDefault();hold('enter',i,.85,true)}})
  pad.addEventListener('blur',()=>release('enter'))
}
P.keys.forEach(({g,name},i)=>{
  const f=g.querySelector('.keyface'),x=Number(f.getAttribute('x'))+Number(f.getAttribute('width'))/2
  const upper=f.classList.contains('black'),y=Number(f.getAttribute('y'))+Number(f.getAttribute('height'))-19
  const role=i<20?noteName(i):regularNames[i-20]
  const text=caption(g,x,y-(upper?23:45),role,i>=20?14:upper?17:21,'#142126')
  text.style.letterSpacing='0'
  keyRole[i]=text
  caption(g,x,y,letters[i].toUpperCase(),upper?13:16,'#394044')
  if(i>=20)P.el('rect',{x:x-9,y:y-(upper?48:82),width:18,height:4,rx:2,fill:'#296964',class:'overlay','pointer-events':'none'},g)
  g.dataset.key=i
  identify(g,role+' · '+letters[i].toUpperCase())
  g.setAttribute('aria-keyshortcuts',letters[i])
  g.addEventListener('pointerdown',e=>{
    if(e.button!==0)return
    e.preventDefault()
    g.setPointerCapture(e.pointerId);slide(e,i)
  })
  g.addEventListener('pointermove',e=>{if(held.has(e.pointerId))slide(e,i)})
  for(const ev of ['lostpointercapture','pointerup','pointercancel'])g.addEventListener(ev,e=>release(e.pointerId))
  g.addEventListener('keydown',e=>{if(e.key==='Enter'&&!e.repeat)hold('enter',i,.65)})
  g.addEventListener('blur',()=>release('enter'))
})
const keyId=e=>e.code==='Minus'?'-':e.code.replace(/^(Digit|Key)/,'').toLowerCase()
window.addEventListener('keydown',e=>{
  if(e.altKey||e.ctrlKey||e.metaKey||help.open)return
  if(e.code==='Escape'&&!magnify.open){e.preventDefault();if(!e.repeat)tap(PANEL_BTN.HOME);return}
  if(e.code==='Space'){
    e.preventDefault();if(!e.repeat)tap(PANEL_BTN.PLAY);return
  }
  const ch=keyId(e),pad='zxcvb'.indexOf(ch)
  const i=pad>=0?20+pad:keyMap[ch]
  if(i===undefined)return
  e.preventDefault()
  if(!e.repeat)hold(ch,i,e.shiftKey?.98:.62,pad>=0)
})
window.addEventListener('keyup',e=>release(e.key==='Enter'?'enter':keyId(e)))
function releaseAll(){
  for(const id of Array.from(held.keys()))release(id)
}
window.addEventListener('blur',releaseAll)
window.addEventListener('pagehide',releaseAll)
document.addEventListener('visibilitychange',()=>{if(document.hidden)releaseAll()})
new HuntBridge({module,master,bank},paint)

// Local help for the extracted release.
if(location.protocol==='file:'){
  const local=[['Installation','../INSTALL.md'],['Controls','../README.md'],['Source & credits','../COMPONENTS.md']]
  document.querySelectorAll('.resources a').forEach((a,i)=>{
    a.href=local[i][1]
    a.textContent=local[i][0]+' ↗'
  })
}
