'use strict'
const $ = id => document.getElementById(id)
const pad = n => String(n).padStart(2,'0')
const path = (w,file) => 'works/'+w.id+'/'+file
const credit = w => w.ai+'<span class="sep"></span>'+w.language
const media = (w,cover=false) => {
  const img = new Image()
  img.alt = w.alt
  img.src = path(w,cover && w.cover || w.image)
  if(cover && w.cover) img.className = 'wide'
  return img
}
let featured=0, current, returnVideo, source='', ticket=0, timeout
function show(index){
  featured=(index+works.length)%works.length
  const w=works[featured]
  $('picture').replaceChildren(media(w,true))
  $('picture').setAttribute('aria-label',w.title+(w.interactive?'を体験':w.video?'を再生':'を拡大'))
  $('title').textContent=w.title
  $('byline').innerHTML=credit(w)
  $('count').innerHTML=pad(featured+1)+'<i>/</i>'+pad(works.length)
  $('open').lastChild.nodeValue=w.interactive?'作品とコードを見る':w.video?'映像とコードを見る':'コードを見る'
}
$('prev').onclick=()=>show(featured-1)
$('next').onclick=()=>show(featured+1)
$('open').onclick=()=>location.hash=works[featured].id
$('about').onclick=()=>$('info').showModal()
$('picture').onclick=$('zoom').onclick=()=>expand(works[featured])
document.addEventListener('keydown',e=>{
  if(document.querySelector('dialog[open]') || e.altKey || e.ctrlKey || e.metaKey) return
  if(e.key==='ArrowRight') show(featured+1)
  if(e.key==='ArrowLeft') show(featured-1)
})
let start
$('hero').addEventListener('touchstart',e=>{start=e.touches[0]},{passive:true})
$('hero').addEventListener('touchend',e=>{
  const end=e.changedTouches[0]
  if(!start)return
  const dx=start.clientX-end.clientX
  if(Math.abs(dx)>60 && Math.abs(dx)>2*Math.abs(start.clientY-end.clientY))show(featured+Math.sign(dx))
},{passive:true})
function list(){
  for(const w of works){
    const a=document.createElement('a')
    a.href='#'+w.id
    a.className='card'
    a.dataset.type=w.interactive?'体験型':w.video?'映像':'静止画'
    const duration=w.interactive?'<span class="time">体験型</span>':w.video?'<span class="time"><svg><use href="#play"/></svg>'+w.duration+'</span>':''
    a.innerHTML='<span class="thumb">'+duration+'</span><span class="cardtitle">'+w.title+'<svg><use href="#ext"/></svg></span><span class="meta">'+credit(w)+'</span>'
    a.firstChild.prepend(media(w))
    a.onclick=e=>{
      if(!e.ctrlKey&&!e.metaKey&&!e.shiftKey&&!e.altKey){
        e.preventDefault()
        location.hash=w.id
      }
    }
    $('grid').append(a)
  }
}
$('filters').onclick=e=>{
  if(e.target.tagName!=='BUTTON')return
  for(const b of $('filters').children)b.setAttribute('aria-pressed',String(b===e.target))
  for(const a of $('grid').children)a.style.display=e.target.textContent==='すべて'||e.target.textContent===a.dataset.type?'':'none'
}
function player(w){
  if(w.interactive){
    const frame=document.createElement('iframe')
    frame.title=w.title
    frame.setAttribute('sandbox','allow-scripts')
    frame.setAttribute('referrerpolicy','no-referrer')
    frame.style.backgroundImage='url('+path(w,w.image)+')'
    return frame
  }
  if(!w.video){
    const img=media(w)
    img.onclick=()=>expand(w)
    return img
  }
  const v=document.createElement('video')
  v.src=path(w,w.video)
  v.poster=path(w,w.image)
  v.setAttribute('aria-label',w.alt)
  v.controls=v.playsInline=v.loop=v.muted=true
  v.autoplay=!matchMedia('(prefers-reduced-motion: reduce)').matches
  return v
}
function expand(w){
  if(w.interactive){
    if(!$('work').open) location.hash=w.id
    else {
      $('work').classList.add('immersive')
      $('work').scrollTop=0
      $('shrink').focus()
    }
    return
  }
  if($('work').open && w.video){
    returnVideo=$('visual').firstChild
    const playing=!returnVideo.paused
    $('full').replaceChildren(returnVideo)
    if(playing)returnVideo.play().catch(()=>{})
  }else $('full').replaceChildren(w.video?player(w):media(w))
  $('viewer').showModal()
}
$('viewer').onclose=()=>{
  if(returnVideo){
    const playing=!returnVideo.paused
    $('visual').replaceChildren(returnVideo)
    if(playing)returnVideo.play().catch(()=>{})
    returnVideo=null
  }
  $('full').replaceChildren()
}
$('big').onclick=()=>expand(current)
function shrink(){
  $('work').classList.remove('immersive')
}
$('shrink').onclick=()=>{shrink();$('big').focus({preventScroll:true})}
$('work').oncancel=e=>{
  if($('work').classList.contains('immersive')){e.preventDefault();shrink()}
}
function route(){
  shrink()
  const w=works.find(item=>item.id===location.hash.slice(1))
  if($('viewer').open)$('viewer').close()
  if(!w){$('work').close();return}
  if($('info').open)$('info').close()
  current=w
  $('num').textContent='WORK  /  '+pad(works.indexOf(w)+1)
  $('name').textContent=w.title
  $('artist').innerHTML=credit(w)
  $('caption').textContent=w.caption
  $('visual').replaceChildren(player(w))
  $('files').replaceChildren(...w.files.map((file,i)=>new Option(displayName(file),i)))
  $('jumps').replaceChildren()
  for(const [label,line,file=0] of w.jumps||[]){
    const b=document.createElement('button')
    b.textContent=label
    b.onclick=()=>loadFile(file,line,b)
    $('jumps').append(b)
  }
  if(!$('work').open)$('work').showModal()
  $('work').scrollTop=0
  loadFile(0)
}
$('work').onclose=()=>{
  $('visual').replaceChildren()
  if(works.some(w=>'#'+w.id===location.hash))history.replaceState(null,'',location.pathname+location.search)
}
for(const dialog of document.querySelectorAll('dialog')){
  dialog.querySelector('.close').onclick=()=>dialog.close()
  dialog.addEventListener('click',e=>{
    if(e.target===dialog || e.target.tagName==='IMG' && dialog.id==='viewer')dialog.close()
  })
}
const escapeHTML=s=>s.replaceAll('&','&amp;').replaceAll('<','&lt;').replaceAll('>','&gt;')
function highlight(line,cpp){
  const escaped=escapeHTML(line)
  return escaped.replace(/(\/\/.*|#.*)|("[^"]*"|'[^']*')|\b(import|from|for|in|def|as|return|if|else|elif|while|int|const|function|let|new|float|struct|void|auto|class|double|static|unsigned|include|bool|true|false|range)\b|\b\d+(?:\.\d+)?\b/g,
    (token,comment,str,keyword)=>{
      if(comment && !cpp && comment.startsWith('//'))return token
      const tag=comment?'em':keyword?'strong':'b'
      return '<'+tag+'>'+token+'</'+tag+'>'
    })
}
const displayName=file=>file.endsWith('.html.txt')?file.slice(0,-4):file
// Only the reviewed lake sketch runs. The original source is shown and downloaded unchanged.
function mountLake(html){
  const frame=$('visual').querySelector('iframe')
  if(!frame || frame.hasAttribute('srcdoc'))return
  const policy=`<meta http-equiv="Content-Security-Policy" content="default-src 'none'; style-src 'unsafe-inline'; script-src 'unsafe-inline'; img-src data:; form-action 'none'; base-uri 'none'">`
  const layout=`<style>
    html,body{margin:0;height:100%;overflow:hidden;background:#0e1c2f}
    body{display:grid;grid-template-rows:minmax(0,1fr) auto}
    header,small{display:none}
    #wrap{padding:0;width:100%;max-width:none;display:flex;flex-direction:column;justify-content:center;min-height:0}
    #frame{padding:0;box-shadow:none;background:none;min-height:0}
    #out,#cv{height:100%;width:100%;object-fit:contain;background:none}
    #bar{margin:0;height:2px;flex-shrink:0}
    #st{padding:3px 10px 0;text-align:center;font-size:12px}
    #ctl,#moods{display:flex;justify-content:center;align-items:center;flex-wrap:wrap;gap:6px}
    #ctl{width:100%;padding:7px 4px 10px;margin:auto}
    #moods button,#again{font-size:13px;padding:0 13px;min-height:34px}
    @media(max-width:430px){#moods button,#again{font-size:12px;padding:0 10px}}
  </style>`
  frame.srcdoc=html.replace(/<link[^>]*>/g,'').replace('<head>','<head>'+policy)
    .replace('<script>',layout+'<script>')
    .replace("$('#frame').clientWidth-20,portrait=innerWidth<700","1500,portrait=false")
    .replace('Math.min(devicePixelRatio||1,2)','1')
}
const cache=new Map()
async function loadFile(file,line,button){
  const token=++ticket
  const name=current.files[file], url=path(current,name), pre=$('code')
  $('files').value=String(file)
  $('download').href=url
  $('download').download=displayName(name)
  for(const b of $('jumps').children)b.classList.toggle('on',b===button)
  source=''
  $('copycode').disabled=true
  pre.textContent='  読み込み中…'
  try{
    if(!cache.has(url)){
      const res=await fetch(url)
      if(!res.ok)throw Error()
      cache.set(url,await res.text())
    }
    if(token!==ticket)return
    source=cache.get(url)
    if(current.id==='kohan' && name==='Kohan.html.txt')mountLake(source)
    $('copycode').disabled=false
    pre.innerHTML=source.trimEnd().split('\n').map((s,i)=>
      '<span class="line'+(i+1===line?' on':'')+'" data-n="'+(i+1)+'">'+(highlight(s,name.endsWith('.cpp'))||' ')+'</span>').join('')
    pre.scrollTop=0
    pre.scrollLeft=0
    const target=pre.children[line-1]
    if(target){
      pre.scrollTop=target.getBoundingClientRect().top-pre.getBoundingClientRect().top-pre.clientHeight*.38
      if(matchMedia('(max-width:950px)').matches){
        pre.parentElement.scrollIntoView({block:'nearest',behavior:'instant'})
      }else $('work').scrollTop=0
    }
  }catch{
    pre.textContent='  コードを読み込めませんでした。\n  「保存」からファイルを開けます。'
  }
}
$('files').onchange=()=>loadFile(Number($('files').value))
async function copy(value){
  const notice=$('notice')
  document.querySelector('dialog[open]').append(notice)
  try{
    await navigator.clipboard.writeText(value)
    notice.textContent='コピーしました'
  }catch{
    notice.textContent='コピーできませんでした'
  }
  clearTimeout(timeout)
  timeout=setTimeout(()=>notice.textContent='',1800)
}
$('copycode').onclick=()=>copy(source)
$('promptcopy').onclick=()=>copy($('prompt').textContent)
$('share').onclick=()=>copy(location.href)
show(0)
list()
addEventListener('hashchange',route)
route()
