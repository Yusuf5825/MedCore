import * as T from './three.js'

// The same metre coordinates drive the solver, room doors and path overlay.
export function walk(data,stops,floor){
 const $=id=>document.getElementById(id),host=$('stage')
 const {nodes,path,trace=[],edges=[],lengths,alternative,bays,levels,meters}=data
 const dest=nodes[path.at(-1)],width=bays*6
 const scene=new T.Scene(),cam=new T.OrthographicCamera(-50,50,25,-25,.1,500)
 let renderer=null
 try{renderer=new T.WebGLRenderer({alpha:true,antialias:true});host.append(renderer.domElement)}catch(e){$('info').textContent='Üstten plan görünümü açık.'}
 const canvas=document.createElement('canvas'),ctx=canvas.getContext('2d')
 canvas.style.cssText='position:absolute;inset:0;pointer-events:none'
 host.append(canvas)
 const tag=document.createElement('span');tag.className='tag3';host.append(tag)
 const sun=new T.DirectionalLight(0xfff8e4,1.48)
 sun.position.set(-20,50,18);scene.add(sun,new T.HemisphereLight(0xffffff,0xb4c7dc,1.42))
 const cube=new T.BoxGeometry(),mat=new T.MeshStandardMaterial({roughness:.91})
 let model=null,plan=[],geometry=[],offset=0
 let overview=false
 const gap=data.depth*.69+10,visible=f=>overview?(f>=0&&f<=dest.f):f===level
 $('overview').hidden=!renderer
 function box(x,y,z,w,h,d,color){geometry.push([x,y+offset,z,w,h,d,color])}
 const wall=0xc7d3de,trim=0x869db5,white=0xffffff,blue=0x326399,teal=0x07977b
 function bench(x,z){
 for(let i=-1;i<=1;i++){
 box(x+i*.88,.38,z,.77,.16,.8,0x5a8bc2)
 box(x+i*.88,.78,z+.38,.77,.8,.15,0x456faa)
 box(x+i*.88,.17,z,.15,.34,.48,trim)
 }
 }
 function room(n,k){
 const x=n.x,s=n.side,goal=k===path.at(-1),id=n.room
 const origin=n.z-s*(n.kind==='entry'?11:3)
 const add=(dx,y,z,w,h,d,c)=>box(x+dx,y,origin+z*s,w,h,d,c)
 add(0,-.35,7,6,.7,8,0xa3b5c9)
 add(2.94,.93,7,.16,1.9,8,wall)
 const color=goal?0x95ecd2:n.kind==='clinic'?0xd3e5fa:n.kind==='stairs'||n.kind==='lift'?0xffe8bf:0xf1f5f9
 if(n.kind==='entry'){
 add(0,.05,7,6,.1,8,0xcbe3ed)
 for(const a of [-1,1]){add(a*2.72,.85,7,.28,1.7,8,0x7a9bb4);add(a*2,1,10.8,1.4,2,.2,0x8cc4d6)}
 add(0,2.12,10.9,5.9,.22,.4,blue)
 return
 }
 add(0,.055,7,5.92,.1,8,color)
 add(-2.94,.93,7,.16,1.9,8,wall)
 add(-2.94,1.92,7,.18,.1,8,trim)
 add(0,1.1,10.88,5.97,2.2,.23,wall)
 add(0,1.35,10.74,3.8,1,.1,0x6ca4c4)
 for(const j of [-1,1]){
 add(1.95*j,.74,3.1,2.04,1.5,.2,goal?teal:wall)
 add(1.95*j,1.53,3.1,2.08,.11,.22,goal?0x006654:trim)
 add(.91*j,1,3.1,.14,2,.25,goal?teal:blue)
 }
 add(-.84,.95,3.94,.1,1.85,1.65,goal?teal:0x98b8d3)
 if(n.kind==='stairs'||n.kind==='fire'){
 if(n.kind==='fire')add(0,.13,7,5.7,.08,7.8,0xf2a695)
 for(let i=0;i<10;i++)add(0,.12+i*.1,4.4+i*.58,3.8,.24+i*.2,.58,i%2?0x949eab:0xadb8c5)
 for(const j of [-1,1])add(2*j,1.22,7.15,.14,2.44,6.1,trim)
 }else if(n.kind==='lift'){
 add(0,1.25,7.4,4.8,2.5,4.4,0x556681)
 for(const j of [-1,1])add(j*.79,1.13,5.15,1.5,2.25,.14,0xadcee1)
 add(0,2.54,7.4,3.8,.1,3.8,0xf5b755)
 }else if(['MR','Tomografi'].includes(n.label)){
 add(0,1.45,9,4,2.9,2.4,0xd0e3eb)
 add(0,1.48,7.74,2,1.68,.18,0x366482)
 add(0,.66,6.4,1,1.22,3.4,0x8db6c4)
 add(0,1.34,6.4,1.4,.2,3.6,white)
 }else if(['Hemşire','Kayıt','Danışma'].includes(n.label)){
 add(0,.54,6,4.2,1.08,1.1,teal)
 add(-1.68,.54,7.6,.85,1.08,2.2,teal)
 add(0,1.12,6,4.42,.13,1.22,0xf0d1a7)
 add(0,1.56,6,.97,.75,.12,0x274968)
 add(.1,.48,7.6,1,.92,1,blue)
 add(1.85,.9,9,1.3,1.8,1.2,0xaccdd7)
 }else if(n.label==='WC'){
 for(const dx of [-1.7,0,1.7]){
 add(dx,.31,9,.8,.55,1.3,white)
 add(dx,1,9.7,.84,1.15,.38,white)
 add(dx+.81,.93,8.8,.12,1.86,3.8,trim)
 }
 add(-2,.49,5.3,1.1,.98,2.7,0xbcd9e4)
 }else if(n.label==='Bekleme'||n.label==='Kafe'){
 bench(x,origin+5.6*s);bench(x,origin+9*s)
 }else if(n.label==='Hasta odası'||n.label.startsWith('Ameliyat')||n.label==='Yoğun bakım'||n.kind==='clinic'){
 add(1.6,.5,7.8,1.7,.85,3.9,white);add(1.6,.98,7.3,1.69,.17,2.73,goal?teal:0x80c5d7)
 add(1.6,1,9.2,1.41,.27,.73,white)
 add(-1.38,.53,6,2.25,1.06,1.15,0xb5c8df);add(-1.38,1.12,6,2.45,.16,1.25,0xe6c59b)
 add(-1.6,1.56,6.3,.84,.74,.13,0x285379);add(-1.5,.48,7.45,.95,.88,.95,blue)
 }else{
 add(-1.75,.98,9,1.9,1.96,1.45,0xc8d4e5)
 add(.65,.55,7,2.95,1.1,1.2,0x88a5bd);add(.65,1.16,7,3.15,.14,1.38,0xe8ceae)
 add(.65,.4,8.45,.88,.8,.85,0x45839b)
 add(2.06,.39,4.55,.77,.78,.77,0xf2e6d4);add(2.06,1.05,4.55,1,.8,1,0x5ab695)
 }
 }
 function build(){
 if(model){scene.remove(model);model.dispose()}
 geometry=[]
 plan=nodes.map((n,i)=>({...n,i})).filter(n=>visible(n.f))
 for(let f=-1;f<=5;f++){
 if(!visible(f))continue
 offset=overview?(f-dest.f/2)*gap:0
 const halls=plan.filter(n=>n.f===f&&n.kind==='hall')
 for(const n of halls){
 const {x,z}=n
 box(x,-.35,z,6,.7,6,0xa3b5c9)
 box(x,.015,z,6,.03,6,0xf9faf9)
 for(const sign of [-1,1]){
 if(!halls.some(m=>m.x===x+sign*6&&m.z===z))box(x+sign*2.94,1,z,.18,2,6,wall)
 const cross=!plan.some(m=>m.f===f&&m.x===x&&m.z===z+sign*3)&&halls.some(m=>m.x===x&&m.z===z+sign*22)
 if(cross){
 box(x,-.35,z+sign*7,6,.7,8,0xa3b5c9)
 box(x,.02,z+sign*7,6,.04,8,0xe4f4f4)
 for(const side of [-1,1]){
 box(x+side*2.94,.9,z+sign*7,.12,1.8,8,wall)
 box(x+side*2.62,.06,z+sign*7,.14,.05,8,teal)
 }
 }else box(x,.06,z+sign*2.65,6,.04,.11,0x77c9bd)
 }
 }
 for(const n of plan)if(n.f===f&&n.kind!=='hall')room(n,n.i)
 }
 model=new T.InstancedMesh(cube,mat,geometry.length)
 const m=new T.Matrix4()
 geometry.forEach(([x,y,z,w,h,d,c],i)=>{
 m.makeScale(w,h,d);m.setPosition(x,y,z);model.setMatrixAt(i,m);model.setColorAt(i,new T.Color(c))
 })
 scene.add(model)
 markFloor()
 }
 function markFloor(){
 $('overview').classList.toggle('on',overview)
 $('floorname').textContent=floor(level)+' · '+levels[level+1]
 document.querySelectorAll('[data-floor]').forEach(b=>b.classList.toggle('on',!overview&&+b.dataset.floor===level))
 }
 let angle=overview?.12:.18,top=!renderer,zoom=1,drag=null,level=0,w,h,scale,dx=0,dy=0
 let raf=0,paused=false,kind='walk',time=0,stamp=0,frameIndex=0,ratio=0
 const durations=lengths.map((m,i)=>nodes[path[i]].f!==nodes[path[i+1]].f?900:Math.max(330,m*89))
 const duration=durations.reduce((a,b)=>a+b,0)
 const vec=new T.Vector3()
 function project(n,y=.18){
 vec.set(n.x,y+(overview?(n.f-dest.f/2)*gap:0),n.z).project(cam)
 return [(1+vec.x)*w/2+dx,(1-vec.y)*h/2+dy]
 }
 function base(){
 const cos=Math.abs(Math.cos(angle)),sin=Math.abs(Math.sin(angle))
 const fit=overview?.49*(width*sin+data.depth*cos)+.88*gap*dest.f+10:width*sin+data.depth*cos+9
 const span=Math.max(width*cos+data.depth*sin+(overview?16:6),fit*w/h)/zoom
 scale=w/span
 cam.left=-span/2;cam.right=span/2;cam.top=h/scale/2;cam.bottom=-cam.top
 cam.position.set(Math.sin(angle)*(top?.001:overview?133:70),top?100:overview?73:87,Math.cos(angle)*(top?.001:overview?133:70))
 cam.up.set(-Math.sin(angle),0,-Math.cos(angle))
 cam.lookAt(0,0,0);cam.updateProjectionMatrix();cam.updateMatrixWorld()
 if(renderer){
 renderer.domElement.style.transform=`translate(${dx}px,${dy}px)`
 renderer.render(scene,cam)
 }
 draw()
 }
 function stroke(a,b,color,size,dash=[]){
 ctx.beginPath();ctx.setLineDash(dash);ctx.moveTo(...a);ctx.lineTo(...b);ctx.strokeStyle=color;ctx.lineWidth=size;ctx.stroke();ctx.setLineDash([])
 }
 function circle(a,r,c){
 ctx.beginPath();ctx.arc(...a,r,0,Math.PI*2);ctx.fillStyle=c;ctx.fill()
 }
 function label(text,[x,y],bg,color='white',size=12){
 ctx.font='600 '+size+'px Segoe UI, sans-serif'
 const width=ctx.measureText(text).width+13
 x=Math.max(width/2+3,Math.min(w-width/2-3,x))
 ctx.beginPath();ctx.roundRect(x-width/2,y-size/2-5,width,size+10,6);ctx.fillStyle=bg;ctx.fill()
 ctx.textAlign='center';ctx.textBaseline='middle';ctx.fillStyle=color;ctx.fillText(text,x,y+.5)
 }
 function edgesOnFloor(ids,color,thick,dashed){
 for(let i=1;i<ids.length;i++){
 const a=nodes[ids[i-1]],b=nodes[ids[i]]
 if(visible(a.f)&&visible(b.f))stroke(project(a),project(b),color,thick,dashed?[7,6]:[])
 }
 }
 function draw(){
 ctx.clearRect(0,0,w,h);ctx.lineCap='round'
 if(!renderer){
 for(const [x,y,z,b,ht,d,c] of geometry){
 const corners=[[x-b/2,z-d/2],[x+b/2,z-d/2],[x+b/2,z+d/2],[x-b/2,z+d/2]]
 ctx.beginPath();corners.forEach(([x,z])=>ctx.lineTo(...project({x,z})));ctx.closePath();ctx.fillStyle='#'+c.toString(16).padStart(6,'0');ctx.fill()
 }
 }
 const graph=kind==='trace'
 if(data.closed.length){
 const [a,b]=data.closed.map(k=>nodes[k])
 if(visible(a.f)){
 const p=project(a),q=project(b)
 stroke(p,q,'#ba3147',5,[4,4])
 label('×',[(p[0]+q[0])/2,(p[1]+q[1])/2],'#ba3147')
 }
 }
 if(graph){
 for(const [a,b] of edges)if(visible(nodes[a].f)&&visible(nodes[b].f)&&(nodes[a].f===nodes[b].f||data.mode==='auto'||nodes[a].kind===data.mode))
 stroke(project(nodes[a]),project(nodes[b]),'#8c9bb9',1.8)
 for(const n of plan)circle(project(n),3,'#667eac')
 for(let j=0;j<=frameIndex;j++){
 const [v,dist,parent]=trace[j],n=nodes[v]
 if(!visible(n.f))continue
 if(parent>=0&&visible(nodes[parent].f))stroke(project(nodes[parent]),project(n),'#4481da',2.8)
 circle(project(n),4,'#245aba')
 if(n.kind==='hall'&&scale>7){
 const [x,y]=project(n);label(dist+'',[x,y-12],'#224a89','white',10)
 }
 }
 }
 if($('compare').checked&&!graph)edgesOnFloor(alternative,'#df8b29',3.8,true)
 let dot
 if(!graph){
 const current=nodes[path[frameIndex]],next=nodes[path[frameIndex+1]]
 const part=path.slice(0,frameIndex+1)
 edgesOnFloor(part,'white',9);edgesOnFloor(part,'#009777',5.5)
 if(visible(current.f)){
 dot=project(current)
 if(next&&visible(next.f)){
 const [x,y]=dot,[u,v]=project(next)
 dot=[x+(u-x)*ratio,y+(v-y)*ratio]
 stroke([x,y],dot,'white',9);stroke([x,y],dot,'#009777',5.5)
 }
 }
 }else{
 const n=nodes[trace[frameIndex][0]]
 if(visible(n.f))dot=project(n)
 if(frameIndex===trace.length-1)edgesOnFloor(path,'#009777',6)
 }
 for(const n of plan){
 if(n.kind==='hall')continue
 const [x,y]=project({f:n.f,x:n.x,z:n.z+(n.kind==='entry'?0:n.side*4.25)},1.8)
 if(x<0||x>w||y<0||y>h)continue
 if(['lift','stairs','fire'].includes(n.kind)){
 if(!overview&&scale>4)label(scale>17?n.label:n.kind==='fire'?'Yangın':n.kind==='lift'?'As. '+n.label.slice(-1):'Merdiven',[x,y],n.kind==='fire'?'#b03838':'#915516','white',scale>11?12:10)
 }else if(n.kind==='entry')label('Giriş',[x,y+12],'#153e7e')
 else if(!overview&&n.i!==path.at(-1)&&scale>=6.5){
 label(scale>17&&n.kind==='room'&&n.label.length<14?n.label:n.room,[x,y],n.kind==='clinic'?'#315a90':'#ffffffbd',n.kind==='clinic'?'white':'#324c70',scale>10?12:10)
 }
 }
 if(overview){
 for(let f=0;f<=dest.f;f++){
 const point=project({x:-width/2-3,z:0,f})
 label(floor(f),point,'#16396a','white',11)
 }
 const lift=nodes[path.find(i=>nodes[i].kind===data.method)]
 const [p,q]=project(lift),[r,t]=project({...lift,f:1})
 label(data.via,[p+36,(q+t)/2],'#126258','white',11)
 }
 if(visible(dest.f)){
 const [x,y]=project(dest)
 const [u,v]=project({f:dest.f,x:dest.x,z:dest.z+dest.side*6},2)
 const py=Math.min(h-18,Math.max(17,v<y?Math.min(v,y-33):Math.max(v,y+33)))
 stroke([x,y],[u,py],'#008b73',2)
 label(overview?dest.room+' · '+dest.label:dest.room,[u,py],'#006b58','white',13)
 }
 if(dot){
 circle(dot,14,'#2f64e53a');circle(dot,9,'white');circle(dot,6.5,'#1550e9')
 }
 }
 function resize(){
 w=Math.max(1,host.clientWidth);h=Math.max(1,host.clientHeight)
 const pixel=Math.min(devicePixelRatio,2)
 canvas.width=w*pixel;canvas.height=h*pixel;ctx.setTransform(pixel,0,0,pixel,0,0)
 if(renderer){renderer.setPixelRatio(pixel);renderer.setSize(w,h,false)}
 base()
 }
 function setFloor(f){
 if(level===f)return
 level=f;if(overview)markFloor();else{build();base()}
 }
 function pause(){
 paused=true;cancelAnimationFrame(raf);$('pause').textContent='Devam et'
 }
 $('overview').onclick=()=>{
 overview=true;zoom=1;dx=dy=0;angle=.12;top=false
 $('topview').textContent='Üstten bak';build();base()
 }
 function inspect(f){
 pause();overview=false;zoom=1;dx=dy=0;level=f;build();base()
 tag.textContent=floor(f)+' · '+levels[f+1]
 $('pause').disabled=false
 }
 const stepMs=Math.min(86,16000/Math.max(1,trace.length))
 const distances=new Map(trace.map(([v,d])=>[v,d]))
 $('seek').max=Math.max(0,trace.length-1)
 function changeMode(mode){
 kind=mode
 const active=kind==='trace'
 $('tracePanel').hidden=!active
 $('legs').hidden=$('compareBox').hidden=active
 $('legTitle').textContent=active?'Dijkstra':'Yol tarifi'
 $('trace').classList.toggle('on',active)
 $('info').textContent=active?'Mavi düğümlerin girişe mesafesi kesinleşti. Çizgiler önceki düğüme uzanır. Adım seçerek o düğümün katına geçebilirsiniz.':'Bir odaya dokunarak adını görün. Sürükleyerek çevirin, yakınlaştırınca görünümü kaydırın.'
 }
 function seek(i){
 pause()
 time=Math.min(trace.length-1,Math.max(0,i))*stepMs
 stamp=performance.now()
 update(stamp)
 }
 $('seek').oninput=e=>seek(+e.target.value)
 $('previousStep').onclick=()=>seek(frameIndex-1)
 $('nextStep').onclick=()=>seek(frameIndex+1)
 $('lastStep').onclick=()=>seek(trace.length-1)
 function update(now){
 const total=kind==='walk'?duration:(trace.length-1)*stepMs
 time=Math.min(total,time+Math.max(0,now-stamp));stamp=now
 const done=time>=total
 let n
 if(kind==='walk'){
 let i=0,t=time
 while(i<durations.length&&t>=durations[i])t-=durations[i++]
 frameIndex=i;ratio=i===durations.length?0:t/durations[i]
 n=nodes[path[i]]
 const stop=stops.find(s=>s.i>i)
 $('progress').textContent=done?'Hedefe ulaştınız':stop?stop.name.endsWith('dön')?stop.name:stop.name+' yönüne ilerleyin':'Ana giriş'
 const distance=lengths.slice(0,i).reduce((a,b)=>a+b,0)+(lengths[i]||0)*ratio
 $('meter').textContent=Math.round(distance)+' / '+meters+' m'
 $('routeFill').style.width=distance/meters*100+'%'
 for(const li of $('legs').children)li.classList.toggle('on',Number(li.dataset.index)<=i)
 tag.textContent=done?dest.room+' · '+meters+' m':floor(n.f)+' · '+Math.ceil(meters-distance)+' m kaldı'
 }else{
 frameIndex=Math.min(trace.length-1,Math.floor(time/stepMs))
 const [id,dist,parent]=trace[frameIndex];n=nodes[id]
 const prev=nodes[parent],before=distances.get(parent)||0
 $('seek').value=frameIndex
 $('previousStep').disabled=frameIndex===0
 $('nextStep').disabled=$('lastStep').disabled=done
 $('fromNode').textContent=prev?floor(prev.f)+' · '+prev.label+' → '+n.label:'Başlangıç'
 $('equation').textContent=prev?before+' m + '+(dist-before)+' m = '+dist+' m':'0 m'
 $('progress').textContent=done?'Hedefe en kısa mesafe · '+dist+' m':floor(n.f)+' · '+n.label+' · '+dist+' m'
 $('meter').textContent=(frameIndex+1)+' / '+trace.length+' düğüm'
 $('routeFill').style.width=(frameIndex+1)/trace.length*100+'%'
 tag.textContent='Dijkstra · '+(frameIndex+1)+'. düğüm · '+dist+' m'
 }
 // Keep the model stable while the solver alternates between several floors.
 if(overview&&paused&&!visible(n.f)){overview=false;level=n.f;build();base()}
 if(kind==='walk'||paused||done||frameIndex===0||overview&&visible(n.f))setFloor(n.f)
 draw()
 if(!done&&!paused)raf=requestAnimationFrame(update)
 if(done){pause();$('pause').textContent='Başa dön'}
 }
 function play(mode){
 cancelAnimationFrame(raf);changeMode(mode);time=0;stamp=performance.now();paused=false
 $('pause').textContent='Duraklat'
 for(const li of $('legs').children)li.classList.remove('on')
 update(stamp)
 }
 if(trace.length)$('trace').onclick=()=>{if(renderer)$('overview').click();play('trace')}
 $('replay').onclick=()=>play('walk')
 $('pause').onclick=()=>{
 if(!paused)return kind==='trace'?seek(frameIndex):pause()
 if(time>=(kind==='walk'?duration:(trace.length-1)*stepMs))return play(kind)
 paused=false;stamp=performance.now();$('pause').textContent='Duraklat';update(stamp)
 }
 $('compare').onchange=draw
 for(const b of document.querySelectorAll('[data-floor]'))b.onclick=()=>inspect(+b.dataset.floor)
 for(const li of $('legs').children)li.onclick=()=>{
 const i=Number(li.dataset.index)
 changeMode('walk');time=durations.slice(0,i).reduce((a,b)=>a+b,0);pause();stamp=performance.now();update(stamp);$('trace').classList.remove('on')
 }
 function zoomTo(amount){
 zoom=Math.max(.8,Math.min(3,zoom*amount))
 if(zoom<=1)dx=dy=0
 base()
 }
 $('plus').onclick=()=>zoomTo(1.22);$('minus').onclick=()=>zoomTo(1/1.22)
 $('left').onclick=()=>{angle-=.27;base()};$('right').onclick=()=>{angle+=.27;base()}
 $('topview').onclick=()=>{if(overview){overview=false;level=nodes[kind==='trace'?trace[frameIndex][0]:path[frameIndex]].f;build()}top=!top;angle=0;$('topview').textContent=top?'3B görünüm':'Üstten bak';base()}
 $('resetview').onclick=()=>{angle=.18;top=!renderer;zoom=1;dx=dy=0;$('topview').textContent='Üstten bak';base()}
 if(!renderer)$('topview').hidden=true
 host.onpointerdown=e=>{drag=[e.clientX,e.clientY,angle,dx,dy];host.setPointerCapture(e.pointerId)}
 host.onpointermove=e=>{
 if(!drag)return
 const x=e.clientX-drag[0],y=e.clientY-drag[1]
 if(zoom>1){dx=Math.max(-w,Math.min(w,drag[3]+x));dy=Math.max(-h,Math.min(h,drag[4]+y))}
 else angle=drag[2]+x/260
 base()
 }
 host.onpointerup=e=>{
 if(drag&&Math.hypot(drag[0]-e.clientX,drag[1]-e.clientY)<5){
 const bounds=host.getBoundingClientRect()
 let best=Infinity,room
 for(const n of plan)if(n.kind!=='hall'){
 const [x,y]=project({f:n.f,x:n.x,z:n.z+(n.kind==='entry'?0:n.side*4)},1.2)
 const d=Math.hypot(e.clientX-bounds.left-x,e.clientY-bounds.top-y)
 if(d<best){room=n;best=d}
 }
 if(best<scale*4){pause();tag.textContent=floor(room.f)+' · '+(room.room?room.room+' · ':'')+room.label+(room.code?' · '+room.code:'')}
 }
 drag=null
 }
 host.onlostpointercapture=()=>drag=null
 build();resize()
 const observer=new ResizeObserver(resize);observer.observe(host)
 play('walk')
 return ()=>{cancelAnimationFrame(raf);observer.disconnect();model.dispose();cube.dispose();mat.dispose();renderer?.dispose()}
}
