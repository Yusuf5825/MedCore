const $=id=>document.getElementById(id), app=$('app')
const esc=x=>String(x??'').replaceAll('&','&amp;').replaceAll('<','&lt;').replaceAll('>','&gt;').replaceAll('"','&quot;')
const icons={
 home:'M3 10L12 3L21 10V21H15V14H9V21H3Z',
 date:'M4 5H20V21H4ZM8 3V7M16 3V7M4 10H20M9 15H15M12 12V18',
 visits:'M6 4H18V21H6ZM9 3H15V7H9ZM9 11H15M9 15H14',
 map:'M3 6L9 3L15 6L21 3V18L15 21L9 18L3 21ZM9 3V18M15 6V21',
 exit:'M10 3H4V21H10M9 12H21M16 7L21 12L16 17',
 plus:'M12 4V20M4 12H20',back:'M14 5L7 12L14 19',next:'M10 5L17 12L10 19'}
const icon=i=>`<svg width="21" height="21" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true"><path d="${icons[i]}"/></svg>`
const brand=`<div class="brand"><svg viewBox="0 0 44 44"><rect width="44" height="44" rx="14" fill="#244ca4"/><path d="M22 10V34M10 22H34" stroke="white" stroke-width="8"/><circle cx="34" cy="10" r="5" fill="#37d4b9"/></svg>MedCore</div>`
const btn=(id,t,c='',i='')=>`<button type="button" id="${id}" class="${c}">${i?icon(i):''}${t}</button>`
const opt=(k,t,v)=>`<option value="${k}" ${String(k)===String(v)?'selected':''}>${esc(t)}</option>`
const dateText=(s,opts={day:'numeric',month:'long',year:'numeric'})=>new Date(s.slice(0,10)+'T12:00').toLocaleDateString('tr-TR',opts)
const iso=d=>[d.getFullYear(),String(d.getMonth()+1).padStart(2,'0'),String(d.getDate()).padStart(2,'0')].join('-')
const normalize=s=>s.toLocaleLowerCase('tr').normalize('NFD').replace(/[\u0300-\u036f]/g,'').replaceAll('ı','i')
let user,labels,dispose,timeout,working=false
function toast(msg){
 clearTimeout(timeout);$('toast').textContent=msg;$('toast').hidden=false
 timeout=setTimeout(()=>$('toast').hidden=true,4400)
}
async function api(op,data={}){
 const res=await fetch('/portal/'+op,{method:'POST',headers:{'Content-Type':'application/json','X-MedCore':'1'},body:JSON.stringify(data)})
 if(res.status===403){location.reload();throw Error('Oturum değişti.')}
 if(res.status===401){location.reload();throw Error('Oturum kapandı.')}
 if(!res.headers.get('content-type')?.includes('json'))throw Error('İşlem tamamlanamadı. Sunucu bağlantısını kontrol edin.')
 const result=await res.json()
 if(!res.ok)throw Error(result.error)
 return result
}
async function run(fn){
 if(working)return
 working=true;app.inert=true
 try{await fn()}catch(e){toast(e.message);console.error(e)}
 finally{app.inert=false;working=false}
}
function on(id,fn){$(id).onclick=()=>run(fn)}
function auth(role='patient',register=false){
 clearTimeout(timeout);$('toast').hidden=true
 const doctor=role==='doctor',admin=role==='admin'
 app.innerHTML=`<main class="login"><div><section class="intro">${brand}<div><h1>${admin?'Sistem yönetimi':doctor?'Gününüzü planlayın.':'Sağlığınız için bir sonraki adım.'}</h1><p>${admin?'Portalın durumunu ve algoritma ölçümlerini takip edin.':doctor?'Randevularınızı ve bekleyen hastalarınızı tek yerden takip edin.':'Polikliniğinizi bulun, randevunuzu alın ve hastane içinde yolunuzu takip edin.'}</p></div><img alt="" src="/static/clinic.svg"></section>
 <form id="login" class="stack"><div class="tabs">${btn('patient','Hasta',!doctor&&!admin?'on':'')}${btn('doctor','Doktor',doctor?'on':'')}${btn('manager','Yönetici',admin?'on':'')}</div>
 <h1>${register?'Hasta kaydı':doctor?'Doktor girişi':admin?'Yönetici girişi':'Hasta girişi'}</h1>
 ${register?'<label>Ad soyad<input name="name" autocomplete="name" required maxlength="40"></label>':''}
 <label>${doctor?'Doktor kodu':admin?'Yönetici kullanıcı adı':'T.C. kimlik numarası'}<input name="login" autocomplete="username" required ${doctor?'placeholder="D1041"':admin?'placeholder="admin"':'inputmode="numeric" pattern="[0-9]{11}" maxlength="11" placeholder="11 haneli kimlik numarası"'}></label>
 <label>Şifre<input type="password" autocomplete="${register?'new':'current'}-password" name="pw" minlength="8" maxlength="128" required placeholder="En az 8 karakter"></label>
 <button class="main">${register?'Hesap oluştur':'Giriş yap'}</button>
 ${doctor||admin?'':btn('toggle',register?'Hesabım var, giriş yap':'Yeni hasta kaydı oluştur','ghost')}
 </form></div></main>`
 on('patient',()=>auth());on('doctor',()=>auth('doctor'));on('manager',()=>auth('admin'))
 if(role==='patient')on('toggle',()=>auth('patient',!register))
 $('login').onsubmit=e=>{e.preventDefault();const data=Object.fromEntries(new FormData(e.target));run(async()=>{
 clearTimeout(timeout);$('toast').hidden=true
 await api(register?'register':'login',{...data,role});await start()})}
}
async function start(){
 user=await api('state')
 if(user.guest)return auth()
 if(!user.admin)labels=await (await fetch('/static/labels.json')).json()
 const nav=user.admin?[]:user.doctor?[['home','Randevu takibi','home'],['queue','Hasta sırası','visits'],['orders','Tetkik takibi','date']]:[['home','Ana sayfa','home'],['book','Randevu al','date'],['calendar','Randevularım','visits'],['history','Ziyaretlerim','visits'],['rx','Reçetelerim','visits'],['results','Tetkik sonuçlarım','date'],['guide','Hastane rehberi','map']]
 app.innerHTML=`<header class="top"><div class="between">${brand}<div class="row"><span class="avatar">${esc(user.name[0])}</span><b>${esc(user.name)}</b>${btn('logout','Çıkış','ghost','exit')}</div></div></header>
 <div class="layout ${user.admin?'management':''}"><nav>${nav.map(([k,t,i])=>btn(k,t,'',i)).join('')}</nav><main class="stack" id="main"></main></div>`
 on('logout',async()=>{await api('logout');location.reload()})
 if(user.admin)return adminPanel()
 for(const [id] of nav)on(id,()=>go(id))
 await go('home')
}
function page(id,html){
 dispose?.();dispose=null
 document.querySelectorAll('nav button').forEach(b=>b.classList.toggle('on',b.id===id))
 $('main').innerHTML=html
 window.scrollTo(0,0)
}
async function go(id){
 if(id==='orders'||id==='rx'||id==='results')return records(id)
 if(user.doctor)return office(id)
 if(id==='guide')return explore()
 if(id==='book')return book({})
 const fresh=await api('state')
 if(fresh.guest)return auth()
 user=fresh
 const {rows}=await api('list')
 const home=id==='home',history=id==='history'
 const upcoming=rows.filter(active),nearest=upcoming[0],done=rows.filter(r=>r.status==='done').at(-1)
 const nextDoc=nearest&&user.doctors[nearest.doc],prevDoc=done&&user.doctors[done.doc]
 let day='',month=new Date(user.today+'T12:00');month.setDate(1)
 page(id,`<div class="between"><h1>${home?'Merhaba, '+esc(user.name.split(' ')[0]):history?'Ziyaretlerim':'Randevularım'}</h1>${home?'':btn('new','Randevu al','main','plus')}</div>
 ${home?`<div class="heroRow"><div class="hero"><div class="stack"><h2>Hangi polikliniğe gitmeliyim?</h2><p>Belirtilerinizi seçin, önerilen bölümü inceleyin ve size uygun bir saat bulun.</p><div>${btn('new','Randevu al','main','date')}</div></div><img src="/static/clinic.svg" alt=""></div>
 <div class="card stack quick"><div class="between"><h2>Hızlı işlemler</h2>${btn('reload','Yenile','ghost')}</div>
 ${btn('direct','Poliklinik seçerek randevu al','','date')}
 ${nearest?btn('directMap',user.depts[nextDoc.dept]+' · Yol tarifi','','map'):btn('explore','Hastaneleri keşfet','','map')}
 ${done?btn('repeat',prevDoc.name+' · Tekrar randevu al','','plus'):btn('past','Ziyaret geçmişi','','visits')}
 </div></div>`:''}
 <div class="split"><article class="stack card"><div class="between"><h2 id="title"></h2>${btn('all','Tümünü göster','ghost')}</div><div id="list" class="stack"></div></article>
 <section class="stack card"><h2>Randevu takvimi</h2><div class="between"><h3 id="month"></h3><div class="row">${btn('prev','<span hidden>Önceki ay</span>','','back')}${btn('today','Bugün','ghost')}${btn('next','<span hidden>Sonraki ay</span>','','next')}</div></div><div class="week" id="week"></div><small>🟢 Aktif　🔵 Geçmiş　🔴 İptal</small></section></div>`)
 on('new',()=>go('book'))
 if(home){
 on('reload',()=>go('home'))
 on('direct',()=>choose({},null))
 if(nearest)on('directMap',()=>map(nearest,id))
 else on('explore',()=>explore())
 if(done)on('repeat',()=>choose({},null,prevDoc))
 else on('past',()=>go('history'))
 }
 const set=history?rows.filter(r=>r.status==='done').reverse():rows
 function render(){
 $('month').textContent=dateText(iso(month),{month:'long',year:'numeric'})
 const count=new Date(month.getFullYear(),month.getMonth()+1,0).getDate()
 $('week').innerHTML='Pzt Sal Çar Per Cum Cmt Paz'.split(' ').map(s=>`<small>${s}</small>`).join('')+'<span></span>'.repeat((month.getDay()+6)%7)+Array.from({length:count},(_,i)=>{
 const key=iso(month).slice(0,8)+String(i+1).padStart(2,'0')
 const list=set.filter(r=>r.slot.startsWith(key))
 return `<button data-day="${key}" class="${key===day?'on':key===user.today?'today':''} ${list.every(r=>r.status==='cancelled')?'off':list.some(r=>active(r))?'':'old'}">${i+1}${list.length?'<i></i>':''}</button>`}).join('')
 document.querySelectorAll('[data-day]').forEach(b=>b.onclick=()=>{day=b.dataset.day;render()})
 $('title').textContent=day?dateText(day):home?'Yaklaşan randevular':history?'Tamamlanan muayeneler':'Randevu listesi'
 $('all').hidden=!day
 const filtered=set.filter(r=>day?r.slot.startsWith(day):!home||active(r))
 $('list').innerHTML=filtered.map(visit).join('')||`<p>${history?'Tamamlanmış ziyaret bulunamadı.':'Burada gösterilecek randevunuz yok.'}</p>`
 for(const r of filtered){
 if($('refer'+r.id))on('refer'+r.id,()=>choose({},null,{dept:r.exam.referral,site:user.doctors[r.doc].site}))
 if($('map'+r.id))on('map'+r.id,()=>map(r,id))
 if($('cancel'+r.id))on('cancel'+r.id,async()=>{if(confirm('Randevuyu iptal etmek istiyor musunuz?')){await api('cancel',{id:r.id});await go(id);toast('Randevu iptal edildi.')}})
 if($('arrive'+r.id))on('arrive'+r.id,async()=>{await api('arrive',{id:r.id});await go(id);toast('Sıraya alındınız.')})
 }
 }
 on('all',()=>{day='';render()})
 for(const [k,n] of [['prev',-1],['next',1]])on(k,()=>{month.setMonth(month.getMonth()+n);day='';render()})
 on('today',()=>{month=new Date(user.today+'T12:00');month.setDate(1);day=user.today;render()})
 render()
}
const state=r=>r.status==='booked'&&r.slot.slice(0,10)<user.today?'past':r.status
const active=r=>['booked','waiting','called'].includes(state(r))
const statuses={booked:'Planlandı',waiting:'Sırada',called:'Muayeneye çağrıldı',done:'Tamamlandı',cancelled:'İptal edildi',past:'Geçmiş'}
function visit(r){
 const d=user.doctors[r.doc],s=state(r)
 return `<div class="visit"><div class="row"><div class="date"><strong>${r.slot.slice(8,10)}</strong>${dateText(r.slot,{month:'short',year:'numeric'})}</div><div><span class="status ${s}">${statuses[s]}${r.position?` · ${r.position}. sıra`:''}</span><h3>${r.slot.slice(11)} · ${user.depts[d.dept]}</h3><p>${user.sites[d.site]} · ${d.name}</p><small>Randevu #${r.id} · ${r.doc} · ${d.floor}. kat · ${d.room}</small></div></div>${r.exam?summary8(r)+(r.exam.referral?btn('refer'+r.id,user.depts[r.exam.referral]+' için randevu al','','date'):''):''}
 ${active(r)?`<div class="actions">${btn('map'+r.id,'3B yol tarifi','','map')}${r.status==='booked'&&r.slot.startsWith(user.today)?btn('arrive'+r.id,'Hastanedeyim','main'):''}${s==='booked'&&r.slot>user.stamp?btn('cancel'+r.id,'İptal et','danger ghost'):''}</div>`:''}</div>`
}

function book(symptoms){
 page('book',`<h1>Randevu al</h1><div class="steps"><span class="on">1　Belirtiler</span><span>2　Hastane ve doktor</span><span>3　Onay</span></div>
 <div class="split"><section class="stack card"><h2>Şikâyetlerinizi seçin</h2><input id="find" type="search" placeholder="Belirti ara, örneğin baş ağrısı"><div class="choices" id="options"></div></section>
 <section class="stack card"><h2>Seçtiğiniz belirtiler</h2><div class="stack" id="chosen"></div><small>Öneri için en az üç belirti seçin. 1 hafif, 7 çok yoğun.</small>${btn('suggest','Poliklinik önerisi al','main')}${btn('skip','Polikliniği kendim seçeceğim','ghost')}</section></div>`)
 function render(){
 const q=normalize($('find').value)
 $('options').innerHTML=user.features.filter(k=>!symptoms[k]&&normalize(labels[k]).includes(q)).map(k=>btn(k,'+ '+labels[k])).join('')||'<p>Başka belirti bulunamadı.</p>'
 $('options').querySelectorAll('button').forEach(b=>b.onclick=()=>{symptoms[b.id]=4;$('find').value='';render()})
 $('chosen').innerHTML=Object.keys(symptoms).map(k=>`<div class="chosen">${labels[k]}<select aria-label="${labels[k]} şiddeti" id="v${k}">${[1,2,3,4,5,6,7].map(v=>opt(v,v+'/7',symptoms[k])).join('')}</select>${btn('x'+k,'×')}</div>`).join('')||'<p>Henüz seçim yapmadınız.</p>'
 for(const k in symptoms){$('v'+k).onchange=e=>symptoms[k]=+e.target.value;$('x'+k).onclick=()=>{delete symptoms[k];render()}}
 $('suggest').disabled=Object.keys(symptoms).length<3
 }
 $('find').oninput=render;render()
 on('skip',()=>choose({},null))
 on('suggest',async()=>choose(symptoms,await api('predict',{symptoms})))
}
const diseases={'Bronsiyal astim':'Bronşiyal astım','Dang hummasi':'Dang humması','Felc (beyin kanamasi)':'Felç (beyin kanaması)','Gastroozofageal reflu':'Gastroözofageal reflü','Idrar yolu enfeksiyonu':'İdrar yolu enfeksiyonu','Ilac reaksiyonu':'İlaç reaksiyonu','Impetigo':'İmpetigo','Peptik ulser':'Peptik ülser',Sarilik:'Sarılık', 'Sedef hastaligi':'Sedef hastalığı',Sitma:'Sıtma','Soguk alginligi':'Soğuk algınlığı','Su cicegi':'Su çiçeği',Tuberkuloz:'Tüberküloz',Zaturre:'Zatürre'}
async function choose(symptoms,result,prior={}){
 const emergency=result?.dept===21
 const last=new Date(user.today+'T12:00');last.setDate(last.getDate()+60)
 page('book',`<div class="between"><h1>Hastane ve doktor seçimi</h1>${btn('edit','Belirtilere dön','ghost','back')}</div>
 ${result?`<div class="hint"><h2>${emergency?'Acil Servis':user.depts[result.dept]}</h2><div>Belirtilerinizle eşleşen olasılık · ${diseases[result.disease]||result.disease}</div>${emergency?'<strong>Acil servis için planlı randevu oluşturulamaz.</strong>':''}</div>`:''}
 ${emergency?'':`<section class="card stack"><div class="fields">
 <label>Poliklinik<select id="dept">${Object.entries(user.depts).map(([k,t])=>opt(k,t,prior.dept||result?.dept||5)).join('')}</select></label>
 <label>Hastane<select id="site">${user.sites.map((s,i)=>opt(i,s,prior.site)).join('')}</select></label>
 <label>Doktor<select id="doc"></select></label>
 <label>Tarih<input id="day" type="date" min="${user.today}" max="${iso(last)}" value="${prior.date||user.today}"></label></div>
 <h3>Uygun saatler</h3><div class="slots" id="slots"></div><div class="between">${btn('yesterday','Önceki gün','ghost','back')}${btn('tomorrow','Sonraki gün','ghost','next')}${btn('check','Randevuyu gözden geçir','main')}</div></section>`}`)
 on('edit',()=>book(symptoms))
 if(emergency)return
 let time,version=0
 async function times(){
 const id=++version;time=null;$('check').disabled=true;$('slots').innerHTML=''
 const date=$('day').value
 $('yesterday').disabled=!date||date<=user.today
 $('tomorrow').disabled=date>=$('day').max
 if(!date||!$('day').validity.valid)return
 const {free,times}=await api('slots',{date,code:$('doc').value})
 if(id!==version)return
 $('slots').innerHTML=times.map(t=>`<button type="button" ${free.includes(t)?'':'disabled'}>${t}</button>`).join('')+`<small>${free.length?free.length+' saat uygun':'Farklı bir gün seçin'}</small>`
 $('slots').querySelectorAll('button').forEach(b=>b.onclick=()=>{time=b.textContent;$('slots').querySelectorAll('button').forEach(x=>x.classList.toggle('on',b===x));$('check').disabled=false})
 }
 function doctors(){
 $('doc').innerHTML=Object.values(user.doctors).filter(x=>x.site===$('site').selectedIndex&&x.dept===+$('dept').value).map(x=>opt(x.code,x.name+' · '+x.room,prior.code)).join('')
 return times()
 }
 for(const k of ['site','dept'])$(k).onchange=()=>run(doctors)
 for(const k of ['doc','day'])$(k).onchange=()=>run(times)
 on('yesterday',()=>{$('day').stepDown();return times()})
 on('tomorrow',()=>{if(!$('day').value)$('day').value=user.today;$('day').stepUp();return times()})
 on('check',()=>{
 const code=$('doc').value,date=$('day').value,info=user.doctors[code]
 const back=()=>choose(symptoms,result,{...info,date})
 page('book',`<h1>Randevu onayı</h1><section class="stack card"><h2>${dateText(date)} · ${time}</h2><div><h3>${user.depts[info.dept]} · ${info.name}</h3><p>${user.sites[info.site]} · ${info.floor}. kat · ${info.room}</p></div>
 <p>${Object.keys(symptoms).map(k=>labels[k]).join(' · ')}</p>
 <div class="actions">${btn('confirm','Randevuyu onayla','main')}${btn('change','Seçimi değiştir')}</div></section>`)
 on('change',back)
 on('confirm',async()=>{
 try{await api('book',{code,date,time,symptoms})}catch(e){await back();throw e}
 await go('home');toast('Randevunuz takvime eklendi.')
 })
 })
 await doctors()
}

const levels=['','Yeşil','Sarı','Kırmızı']
const badge=r=>`<span class="status p${r.priority}">${levels[r.priority]}</span>`
const stat=(name,value)=>`<div class="stat"><small>${name}</small><strong>${value}</strong></div>`
let adminQuery={term:'',code:'',order:'name',number:0,page:1}
async function adminPanel(tab='search'){
 const docs=Object.values(user.doctors),q=adminQuery
 const monitoring=tab==='server'
 const nav=`<div class="between"><div><h1>Sistem yönetimi</h1><p>${monitoring?'Sunucu, veritabanı ve bakım işlemleri':'Hastaneler arası randevu araması ve algoritma ölçümleri'}</p></div>
 <div class="tabs adminNav">${btn('globalTab','Randevu analizi',monitoring?'':'on','visits')}${btn('serverTab','Sunucu ve bakım',monitoring?'on':'','home')}</div></div>`
 const switchTabs=()=>{
  on('globalTab',()=>adminPanel())
  on('serverTab',()=>adminPanel('server'))
 }
 if(monitoring){
  page('admin',nav+operationsHTML())
  switchTabs()
  return monitorServer()
 }
 page('admin',nav+`
 <form id="analysisForm" class="card search7">
 <label>Genel arama<input id="monitorId" type="search" maxlength="100" placeholder="Hasta adı, randevu no, doktor, bölüm veya hastane" value="${esc(q.term)}"></label>
 <label>Doktor filtresi<select id="monitorDoc">${opt('','Tüm doktorlar · Tüm hastaneler',q.code)}
 ${docs.map(d=>opt(d.code,d.code+' · '+d.name+' · '+user.depts[d.dept]+' · '+user.sites[d.site],q.code)).join('')}</select></label>
 <label>Sıralama ölçütü<select id="adminOrder">${opt('name','Hasta adı',q.order)}${opt('id','Randevu no',q.order)}</select></label>
 <button class="main" id="inspect">Ara</button>${btn('clearAdmin','Temizle','ghost')}</form>
 <div id="metrics" class="monitorGrid"></div>
 <div class="bench7"><section class="card stack">
 <div class="between"><h2 id="matches"></h2>${btn('example','Son kaydı kullan','ghost')}</div>
 <div id="hits"></div><div class="between">${btn('prevAdmin','Önceki','','back')}<small id="pages"></small>${btn('nextAdmin','Sonraki','','next')}</div>
 </section>
 <div class="stack"><section class="card stack">
 <div class="between"><h2>Algoritma karşılaştırması</h2><span id="size" class="status done"></span></div>
 <div id="focusRecord"></div><div><h3>Arama</h3><div id="algorithmGrid"></div></div>
 <div><h3 id="sortTitle">Sıralama</h3><div id="operations"></div></div>
 <small id="insight"></small>
 <details class="explain"><summary>Ölçümler nasıl hesaplandı?</summary><p>Seçilen doktor kapsamındaki kayıtlar aynı AVL ağacına yüklenir. Ad ve kurum filtreleri sonuç listesini daraltır. Üç yöntem seçili numarayı kapsamın tamamında arar. İki sıralama da numara sıralı dizinin ayrı kopyalarını kullanır.</p>
 <p>Süre, bir ısınma çağrısından sonraki beş C API çağrısının ortanca değeridir. AVL kurulumu ve SQL sorguları hariçtir. İkili ve doğrusal aramada ağacın diziye aktarılması süreye dahildir. Sayılar yalnızca algoritmaların karşılaştırma sayaçlarına aittir.</p></details>
 </section></div></div>
 <details class="card"><summary>Zaman ve alan karmaşıklığı</summary>
 <div style="overflow:auto"><table class="cost"><thead><tr><th>İşlem</th><th>Zaman</th><th>Ek alan</th></tr></thead><tbody>
 ${[['AVL ekleme, arama, silme','O(log n)','En çok O(log n)'],['İkili arama','O(log n)','O(1)'],['Doğrusal arama','O(n)','O(1)'],['Quicksort','Ortalama O(n log n), en kötü O(n²)','En çok O(n)'],['Mergesort','O(n log n)','O(n)'],['Yığın · push, pop, peek','O(1)','İşlem başına O(1)'],['Kuyruk · enqueue, dequeue, peek','O(1)','İşlem başına O(1)'],['Üç öncelik arasından seçim','O(1)','O(1)'],['Dijkstra','O(V²)','O(V) ve O(V²) matris']].map(row=>'<tr>'+row.map(c=>'<td>'+c+'</td>').join('')+'</tr>').join('')}
 </tbody></table></div><small>n kayıt sayısı, V graf düğümü sayısıdır. Tablo temel işlemleri kapsar. İstek başına ağaç kurma ve üyelik kontrolü ek maliyet getirir.</small></details>`)
 switchTabs()
 const format=n=>n.toLocaleString('tr-TR')
 function chart(entries,sort=false){
  const maximum=Math.max(1,...entries.map(([,m])=>m.count))
  return entries.map(([label,m])=>`<div class="comparison"><div class="between"><strong>${label}</strong><span>${format(m.count)} karşılaştırma</span></div><div class="track"><i style="width:${100*m.count/maximum}%"></i></div>
 <small>${format(m.us)} µs${sort?' · '+format(m.moves)+' veri taşıma':''}</small></div>`).join('')
 }
 async function inspect(){
  const d=await api('monitor',q)
  q.page=d.page
  const record=d.selected
  $('metrics').innerHTML=[['Toplam randevu',d.visits],['Kapsamdaki kayıt',d.records],['Eşleşen randevu',d.matches],['Bugün sırada',d.queueToday],['Tamamlanan',d.counts.done||0]].map(([k,n])=>stat(k,format(n))).join('')
  $('matches').textContent='Randevular · '+format(d.matches)
  $('hits').innerHTML=d.results.map(r=>{
   const doc=user.doctors[r.doc]
   return `<button id="hit${r.id}" class="hit7 ${record?.id===r.id?'selected7':''}" aria-pressed="${record?.id===r.id}">
    <span class="num7">#${r.id}</span><span><strong>${esc(r.name)}</strong><small>${dateText(r.slot)} · ${r.slot.slice(11)} · ${statuses[state(r)]}</small></span>
    <span>${doc.name} · ${doc.code}<small>${user.depts[doc.dept]} · ${user.sites[doc.site]}</small></span>${icon('next')}</button>`
  }).join('')||'<p>Bu aramayla eşleşen randevu bulunamadı. Filtreleri temizleyip tekrar deneyin.</p>'
  for(const r of d.results)on('hit'+r.id,()=>{q.number=r.id;return inspect()})
  $('prevAdmin').disabled=q.page===1
  $('nextAdmin').disabled=q.page*8>=d.matches
  $('pages').textContent=q.page+' / '+Math.max(1,Math.ceil(d.matches/8))
  $('size').textContent=format(d.records)+' kayıt'
  $('focusRecord').innerHTML=record?`<div class="focus7"><div><strong>#${record.id} · ${esc(record.name)}</strong><small>${user.doctors[record.doc].name} · ${record.doc} · ${user.depts[user.doctors[record.doc].dept]}</small><small>${user.sites[user.doctors[record.doc].site]} · ${dateText(record.slot)} · ${record.slot.slice(11)}</small></div>${btn('adminMap','3B rota','','map')}</div>`:
   d.number?`<p>#${d.number} bu kapsamda bulunamadı. Aşağıda başarısız aramanın ölçümleri var.</p>`:'<p>Bir randevu seçin.</p>'
  if(record)on('adminMap',()=>map({doc:record.doc,slot:record.slot},'admin'))
  const m=d.timings.search,s=d.timings.sort
  $('algorithmGrid').innerHTML=m.avl?chart([['AVL',m.avl],['Binary Search',m.binary],['Linear Search',m.linear]]):''
  $('sortTitle').textContent='Sıralama · '+(q.order==='name'?'Hasta adı':'Randevu no')
  $('operations').innerHTML=s.Quicksort?chart([['Quick Sort',s.Quicksort],['Merge Sort',s.Mergesort]],true):'<small>Kayıt yok.</small>'
  $('insight').textContent=q.order==='id'?'Girdi numaraya göre sıralı. Quick Sort son öğeyi pivot seçtiği için bu dizide en kötü duruma girer.':'İki algoritma aynı diziyi ada göre sıralar. C motoru adları UTF-8 bayt sırasıyla karşılaştırır.'
  $('example').disabled=!d.example
  on('example',()=>{$('monitorId').value=String(d.example);return query()})
 }
 function query(){
  Object.assign(q,{term:$('monitorId').value.trim(),code:$('monitorDoc').value,order:$('adminOrder').value,number:0,page:1})
  return inspect()
 }
 $('analysisForm').onsubmit=e=>{e.preventDefault();run(query)}
 $('monitorDoc').onchange=()=>run(query)
 $('adminOrder').onchange=()=>run(()=>{q.order=$('adminOrder').value;return inspect()})
 on('prevAdmin',()=>{q.page--;q.number=0;return inspect()})
 on('nextAdmin',()=>{q.page++;q.number=0;return inspect()})
 on('clearAdmin',()=>{$('monitorId').value='';$('monitorDoc').value='';return query()})
 await inspect()
}


function operationsHTML(){
 return `<div class="between"><div class="row"><span id="signal" class="status">Bağlanıyor</span><small id="updated"></small></div><div class="actions">${btn('download7','Tanı raporu indir')}${btn('refresh7','Yenile','main')}</div></div>
 <div id="metrics" class="monitorGrid"></div>
 <div class="adminColumns"><section class="card stack"><h2>İstek süreleri</h2><div id="spark7"></div><small id="legend7"></small><h3>En uzun süren istekler</h3><div id="slow7"></div></section>
 <section class="card stack"><h2>Veritabanı ve bakım</h2>
 <div id="database7"></div><div class="actions">${btn('check','Bütünlüğü tara')}${btn('backup','Yedek oluştur','main')}${btn('optimize','SQLite optimize et')}</div>
 <div class="focus7"><div><strong id="intake"></strong><small>Mevcut randevular ve muayene sırası çalışmaya devam eder.</small></div>${btn('pause7','5 dk duraklat')}</div>
 <div><h3>Bakım geçmişi</h3><div id="history7" aria-live="polite"></div></div></section></div>
 <section class="card stack"><div class="between"><h2>Hata günlüğü</h2><select id="logFilter" style="max-width:230px"><option value="">Tüm hatalar</option><option value="4">4xx · İstek</option><option value="5">5xx · Sunucu</option></select></div><div id="errors7"></div>
 <small>Bu oturumda sunucu başlatıldığından beri son 40 hata tutulur. Otomatik sürüm ve izleme sorguları ölçüme girmez. Tanı raporu hasta kaydı, parola ve istek içeriği barındırmaz.</small></section>`
}
async function monitorServer(){
 let alive=true,last,fetching=false
 const rows=items=>items.length?items.map(i=>`<div class="log7"><small>${i.at.slice(11,19)}</small><code>/portal/${esc(i.op)}</code><strong class="status ${i.status>=400?'cancelled':''}">${i.status}</strong><span>${i.ms} ms</span></div>`).join(''):'<p>Kayıt yok.</p>'
 function logs(){if(last)$('errors7').innerHTML=rows(last.errors.filter(i=>String(i.status).startsWith($('logFilter').value)))}
 function render(d){
  last=d
  $('signal').textContent='Bağlı · 5 sn'
  $('signal').className='status'
  $('updated').textContent='Son kontrol · '+d.at.slice(11,19)+' · Python '+d.python+' · SQLite '+d.sqlite
  $('metrics').innerHTML=[['Çalışma süresi',Math.floor(d.uptime/3600)+' sa '+Math.floor(d.uptime/60)%60+' dk '+d.uptime%60+' sn'],['Toplam API isteği',d.total],['P95 gecikme',d.p95+' ms'],['4xx yanıtları',d.clientErrors],['5xx yanıtları',d.serverErrors]].map(([k,n])=>stat(k,n)).join('')
  const top=Math.max(1,...d.recent.map(i=>i.ms))
  $('spark7').innerHTML=d.recent.map(i=>`<i title="${i.at.slice(11,19)} · ${esc(i.op)} · ${i.ms} ms" style="height:${Math.max(4,i.ms/top*100)}%;background:${i.status>=400?'#cc5367':'#3872c6'}"></i>`).join('')
  $('legend7').textContent='Son '+d.recent.length+' istek · en yüksek '+top+' ms · kırmızı çubuklar hatalı yanıtlar. P95 ve hata sayıları son '+d.window+' istekten hesaplanır (en fazla 500).'
  $('slow7').innerHTML=rows(d.slow)
  $('database7').innerHTML=`<p>SQLite · ${(d.dbBytes/1048576).toFixed(2)} MB · ${(d.free/1073741824).toFixed(1)} GB boş disk</p><p>${d.registered} bireysel hesap · ${d.backups} yerel yedek</p><small>${d.last?'Son yedek · '+esc(d.last):'Henüz yedek oluşturulmadı.'}</small>`
  $('intake').textContent=d.pause?'Duraklatıldı · '+d.pause+' sn kaldı':'Randevu alımı açık'
  $('pause7').textContent=d.pause?'Devam ettir':'5 dk duraklat'
  $('history7').innerHTML=d.actions.map(i=>`<p>${i.at.slice(11,19)} · ${esc(i.message)}</p>`).join('')||'<small>Sunucu açıldığından beri işlem yapılmadı.</small>'
  logs()
 }
 async function refresh(force=false){
  if(!force&&(fetching||working||document.hidden))return
  const ticket=++version
  fetching=true
  try{const d=await api('ops');if(alive&&ticket===version)render(d)}
  catch(e){if(alive&&ticket===version){$('signal').textContent='Bağlantı kesildi';$('signal').className='status cancelled'}}
  finally{if(ticket===version)fetching=false}
 }
 let version=0
 $('logFilter').onchange=logs
 on('refresh7',()=>refresh(true))
 on('download7',()=>{
  if(!last)return toast('Önce sunucuya bağlanın.')
  const a=document.createElement('a')
  a.href=URL.createObjectURL(new Blob([JSON.stringify(last,null,2)],{type:'application/json'}))
  a.download='MedCore-tani-'+last.at.slice(0,10)+'.json';a.click();setTimeout(()=>URL.revokeObjectURL(a.href),1000)
 })
 for(const id of ['check','backup','optimize','pause7'])on(id,async()=>{
  const action=id==='pause7'?(last?.pause?'resume':'pause'):id
  if(action==='pause'&&!confirm('Tüm hastanelerde yeni randevu alımı 5 dakika duraklatılsın mı?'))return
  const result=await api('maintenance',{action})
  await refresh(true);toast(result.message)
 })
 const timer=setInterval(()=>refresh(),5000)
 dispose=()=>{alive=false;clearInterval(timer)}
 await refresh(true)
}

async function office(id,date='',order='time',q='',status=''){
 const doc=user.doctors[user.uid],queuePage=id==='queue'
 const numeric=/^#?[0-9]+$/.test(q.trim()),number=numeric?Number(q.replace('#','')):0
 if(numeric&&(!number||number>=2147483648))throw Error('Randevu numarasını kontrol edin.')
 if(queuePage)date=user.today
 const {rows,queue,report}=await api('list',{date,order,number})
 user.today=report.today
 const days=Object.entries(report.counts).sort(([a],[b])=>a.localeCompare(b))
 const isToday=r=>r.slot.slice(0,10)===user.today
 const waiting=queue.map(n=>rows.find(r=>r.id===n)).filter(Boolean)
 const schedule=Object.entries(report.schedule),busy=schedule.filter(([t,v])=>v),total=busy.length
 const shown=queuePage?[...rows.filter(r=>isToday(r)&&r.status==='called'),...waiting]:rows.filter(r=>(!status||state(r)===status)&&(numeric||normalize(r.name).includes(normalize(q.trim()))))
 const again=()=>office(id,date,order,q,status)
 const options=(items,selected)=>items.map(([k,v])=>opt(k,v,selected)).join('')
 const nav=`<div class="between"><div><h1>${queuePage?'Hasta sırası':'Randevu takibi'}</h1><p>${user.sites[doc.site]} · ${user.depts[doc.dept]} · ${user.uid} · ${doc.floor}. kat · ${doc.room}</p></div>
 <div class="actions"><small class="live" id="live">Canlı</small>${btn('refresh','Yenile')}${queuePage?btn('call','Sıradakini çağır','main'):btn('toQueue','Hasta sırasına git','main','next')}</div></div>`
 const daily=date?`<div class="card strip"><div class="between"><h3>${dateText(date)} · ${total} randevu</h3>
 <div class="row"><span class="status">${schedule.length-total} boş saat</span><small>${queue.length} bekleyen</small> <small>${busy.filter(([t,v])=>v==='done').length} tamamlandı</small></div></div>
 <div class="timeline">${schedule.map(([t,v])=>`<div class="${v||'free'}" title="${statuses[v]||'Boş'}">${t}<small>${v==='booked'?'Dolu':v==='waiting'?'Sırada':v==='done'?'Bitti':v?'Çağrıldı':'Boş'}</small></div>`).join('')}</div></div>`:''
 const summary=`<section class="card overview stack">
 <div class="between"><div class="row"><h2>Tüm tarihler</h2><span class="count">${report.total} randevu</span></div>
 <div class="row"><span class="status">Bugün ${schedule.length-total} boş saat</span><small>${queue.length} hasta sırada</small>${btn('todayOnly','Bugüne git','','date')}</div></div>
 <div class="dayList">${days.map(([day,count])=>`<button data-filterday="${day}"><span><strong>${dateText(day,{day:'numeric',month:'long'})}</strong><small>${day===user.today?'Bugün':dateText(day,{weekday:'long',year:'numeric'})}</small></span><span class="daycount">${count} randevu</span>${icon('next')}</button>`).join('')||'<p>Henüz randevunuz yok.</p>'}</div></section>`
 const scheduleBar=date?daily:summary
 const filters=`<form id="filters" class="filters">
 <label>Tarih · isteğe bağlı<input type="date" id="date" value="${date}"></label>
 <label>Hasta adı veya randevu no<input type="search" id="term" value="${esc(q)}" placeholder="Örn. Aslı veya #125"></label>
 <label>Durum<select id="status">${options([['','Tümü'],...['booked','waiting','called','done','cancelled','past'].map(v=>[v,statuses[v]])],status)}</select></label>
 <label>Sıralama<select id="order">${options([['time','Tarih ve saat'],['name','Hasta adı'],['id','Randevu no']],order)}</select></label>
 <div class="actions"><button class="main">Ara</button>${btn('reset','Temizle','ghost')}</div></form>`

 const line=`<div class="card stack"><div class="between"><h2>Bekleyenler · ${waiting.length}</h2><div class="row">${[3,2,1].map(v=>`<span class="status p${v}">${levels[v]} · ${waiting.filter(r=>r.priority===v).length}</span>`).join('')}</div></div>
 <div class="queue">${waiting.map((r,i)=>`<div><small>${i?i+1+'. sıra':'Sıradaki'} · #${r.id}</small><h3>${esc(r.name)}</h3>${badge(r)}</div>`).join('')||'<p>Sırada hasta yok.</p>'}</div>
 <p>Aynı öncelikte önce gelen hasta çağrılır.</p></div>`
 page(id,nav+(queuePage?line:scheduleBar)+`<section class="card stack">${queuePage?'':filters}
 <div class="between"><h2>${queuePage?'Muayene yönetimi':'Randevular'} · ${shown.length}</h2>${queuePage?dateText(date):date?btn('showAll','Tüm tarihleri göster','ghost','back'):'<small>Gün seçerek listeyi daraltabilirsiniz.</small>'}</div>
 <div class="roster">${shown.map(r=>`<div class="person">
 <div class="row"><div class="when"><strong class="clock">${r.slot.slice(11)}</strong><small>${dateText(r.slot,{day:'numeric',month:'short',year:'numeric'})}</small></div><span class="avatar">${esc(r.name[0])}</span><div><h3>${esc(r.name)}</h3>${queuePage?'#'+r.id:btn('num'+r.id,'#'+r.id,'ghost mini')}</div></div>
 <div class="row"><span class="status ${state(r)}">${statuses[state(r)]}</span>${r.status==='waiting'?badge(r):''}</div>
 <div class="actions">${r.status==='booked'&&isToday(r)?btn('add'+r.id,'Sıraya al','','plus'):''}
 ${isToday(r)&&r.status==='waiting'?`<select aria-label="Öncelik" id="level${r.id}">${[3,2,1].map(v=>opt(v,levels[v],r.priority)).join('')}</select>${btn('save'+r.id,'Uygula')}${r.pos?btn('undo'+r.id,'Geri al'):''}${r.redo?btn('redo'+r.id,'Yinele'):''}`:''}
 ${isToday(r)&&r.status==='called'?btn('finish'+r.id,'Muayeneye dön','main'):r.exam?btn('file'+r.id,'Muayene kaydı'):''}</div>
 ${r.suggestion?`<details><summary>Belirtiler ve öneri</summary><p>${Object.entries(r.symptoms).map(([k,v])=>labels[k]+' ('+v+'/7)').join(', ')}</p>Olası eşleşme · ${diseases[r.suggestion]||r.suggestion}</details>`:''}
 </div>`).join('')||'<p>Eşleşen kayıt bulunamadı.</p>'}</div></section>`)
 on('refresh',again)
 // Watch only this doctor's version. Do not replace unsent searches or priority edits.
 let mounted=true,polling=false
 const poll=async()=>{
 if(!mounted||working||polling||document.hidden)return
 polling=true
 try{
 const fresh=await api('revision')
 if(!mounted||working)return
 const changed=fresh.rev!==report.rev||fresh.today!==report.today
 const draft=$('term')&&$('term').value.trim()!==q.trim()
 const editing=document.activeElement?.matches('input,select')||shown.some(r=>{
 const select=$('level'+r.id);return select&&+select.value!==r.priority
 })
 $('live').textContent=changed?'Yeni kayıt · Yenile':'Canlı'
 if(changed&&!draft&&!editing){
 const y=window.scrollY
 user.today=fresh.today
 await run(async()=>{await again()
 window.scrollTo(0,y)})
 }
 }catch(e){if(mounted)$('live').textContent='Bağlantı bekleniyor'}
 finally{polling=false}
 }
 const timer=setInterval(poll,2500)
 document.addEventListener('visibilitychange',poll)
 dispose=()=>{mounted=false;clearInterval(timer);document.removeEventListener('visibilitychange',poll)}
 if(queuePage){
 $('call').disabled=!waiting.length||rows.some(r=>r.status==='called')
 on('call',async()=>{const r=await api('call');await exam8(rows.find(x=>x.id===r.id)|| (await api('list',{number:r.id})).rows[0])})
 }else{
 on('toQueue',()=>office('queue'))
 const filter=()=>office(id,$('date').value,$('order').value,$('term').value.trim(),$('status').value)
 $('filters').onsubmit=e=>{e.preventDefault();run(filter)}
 on('reset',()=>office(id))
 const pick=day=>office(id,day,order,$('term').value.trim(),status)
 if(date)on('showAll',()=>pick(''))
 else on('todayOnly',()=>pick(user.today))
 for(const b of document.querySelectorAll('[data-filterday]'))b.onclick=()=>run(()=>pick(b.dataset.filterday))
 for(const key of ['order','date','status'])$(key).onchange=()=>{if($('date').validity.valid)run(filter)}
 }
 for(const r of shown){
 if($('num'+r.id))on('num'+r.id,()=>office(id,date,order,String(r.id)))
 if($('finish'+r.id))on('finish'+r.id,()=>exam8(r))
 if($('file'+r.id))on('file'+r.id,()=>file8(r,again))
 for(const key of ['add','save','undo','redo']){
 if($(key+r.id))on(key+r.id,async()=>{
 await api(({save:'priority',add:'arrive'})[key]||key,{id:r.id,level:Number($('level'+r.id)?.value)})
 await again();if(key==='add')toast(r.name+' sıraya alındı.')
 })
 }
 }
}

function explore(site=0,query=''){
 page('guide',`<div class="between"><h1>Hastane rehberi</h1><select id="guideSite" style="width:auto">${user.sites.map((t,i)=>opt(i,t,site)).join('')}</select></div>
 <section class="card stack"><div class="between"><h2>Poliklinikler</h2><input type="search" id="deptFind" placeholder="Poliklinik veya doktor ara" style="max-width:360px"></div><div id="catalog"></div></section>`)
 $('guideSite').onchange=()=>explore(+$('guideSite').value)
 function show(){
 const list=Object.values(user.doctors).filter(d=>d.site===site&&normalize(d.name+' '+user.depts[d.dept]).includes(normalize($('deptFind').value)))
 $('catalog').innerHTML=list.map(d=>`<div class="guideItem"><button id="doc${d.code}"><span class="avatar">${d.name[4]}</span><span>${d.name}<small>${user.depts[d.dept]} · ${d.floor}. kat · ${d.room}</small></span>${icon('date')}</button>${btn('plan'+d.code,'Kat planı','ghost','map')}</div>`).join('')||'<p>Sonuç bulunamadı.</p>'
 for(const d of list){
 on('doc'+d.code,()=>choose({},null,d))
 on('plan'+d.code,()=>map({doc:d.code,query:$('deptFind').value},'guide'))
 }
 }
 $('deptFind').value=query;show();$('deptFind').oninput=show
}


async function map(r,back,mode='auto'){
 const d=user.doctors[r.doc],dept=user.depts[d.dept]
 const [data,mod]=await Promise.all([user.admin?api('admin_map',{code:r.doc,mode}):r.id?api('route',{id:r.id,mode}):api('guide',{code:r.doc,mode}),import('./walk.js?v=8')])
 const {path,nodes,lengths,method,meters,other,levels}=data
 const target=nodes[path.at(-1)]
 const floor=f=>f===0?'Zemin':f<0?'Bodrum':f+'. kat'
 const elevator=method==='lift',diff=Math.abs(other-meters)
 const stops=[]
 let distance=0
 path.forEach((n,i)=>{
 const v=nodes[n]
 if(i)distance+=lengths[i-1]
 const prev=nodes[path[i-1]],next=nodes[path[i+1]]
 if(v.kind==='hall'&&next?.kind==='hall'&&prev&&(prev.x===next.x||prev.z===next.z))return
 stops.push({i,f:v.f,distance,name:v.kind==='hall'&&next?v.label+' · '+(next.x>v.x?'doğuya':next.x<v.x?'batıya':next.z>v.z?'güneye':'kuzeye')+' dön':v.label})
 distance=0
 })
 const scenario=['blocked','outage','fire'].includes(mode)
 const choices=[['auto','En kısa yol'],['lift','Yalnız asansör'],['stairs','Ana merdiven'],['outage','A arızalı · B asansörü'],['blocked','Geçit kapalı']]
 if(user.admin)choices.push(['fire','Yangın merdiveni · test'])
 page(back,`<div class="between"><div><h1>${dept} · ${target.room}</h1><p>${user.sites[d.site]} · ${floor(target.f)} · ${d.name}${r.slot?' · '+dateText(r.slot)+' '+r.slot.slice(11):''}</p></div>${btn('return','Geri dön','','back')}</div>
 <div class="routeHead">${stat((meters===data.shortest?'En kısa yol':'Seçilen yol')+' · '+data.via,meters+' m')}${stat(scenario?'Normal rota':elevator?'Merdivenle':'Asansörle',other+' m')}${stat(diff===0?'Eşit mesafe':other>meters?'Mesafe kazancı':'Ek mesafe',diff+' m')}${stat('Hedef',floor(target.f)+' · '+target.room)}</div>
 <section class="stack card mapcard"><div class="between"><div class="floorbar" id="floors"><button id="overview">Katları birlikte gör</button>${levels.map((title,i)=>`<button data-floor="${i-1}" class="${path.some(n=>nodes[n].f===i-1)?'via':''}" title="${title}">${floor(i-1)}</button>`).join('')}</div>
 <div class="maptools"><select id="scenario" aria-label="Rota seçimi" style="width:auto">${choices.map(([k,v])=>opt(k,v,mode)).join('')}</select>${btn('trace','Dijkstra adımları')}${btn('replay','Tekrar oynat','main')}</div></div>
 <div class="mapgrid"><div class="stack"><div id="stage"></div>
 <div class="between"><div class="maptools">${btn('pause','Duraklat')}${btn('topview','Üstten bak')}${btn('left','↶')}${btn('right','↷')}${btn('plus','＋')}${btn('minus','−')}${btn('resetview','Ortala')}</div>
 <div class="legend"><span>Rota</span><span class="alt">Alternatif</span><span class="graph">Graf</span></div></div>
 </div><div class="stack"><div class="routeStatus"><small id="floorname"></small><h3 id="progress">Ana giriş</h3></div>
 <div class="routeBar"><div id="routeFill"></div></div>
 <div class="between"><h3 id="legTitle">Yol tarifi</h3><small id="meter"></small></div>
 <div id="tracePanel" class="stack" hidden>
 <div class="stat"><small id="fromNode"></small><strong id="equation"></strong></div>
 <input id="seek" aria-label="Dijkstra adımı" type="range" min="0" value="0">
 <div class="maptools">${btn('previousStep','Önceki adım')}${btn('nextStep','Sonraki adım')}${btn('lastStep','Sonuca git')}</div>
 </div>
 <ol class="stepsList" id="legs">${stops.map(s=>`<li data-index="${s.i}"><span>${floor(s.f)} · ${s.name}</span><b>${s.distance} m</b></li>`).join('')}</ol>
 <label class="row" id="compareBox"><input style="width:18px;min-height:18px" type="checkbox" id="compare" checked> ${scenario?'Normal rotayı göster':'Alternatif yolu göster'}</label>
 <p id="info">${mode==='blocked'?'Kırmızı çarpı kapalı geçidi gösterir. ':mode==='outage'?'A asansörü devre dışı. ':mode==='fire'?'Yalnızca graf testi. Tahliye talimatı değildir. ':''}Odaya dokunarak ayrıntısını görün. ${user.admin?data.nodes.length+' düğüm · '+data.edges.length+' açık bağlantı':''}</p></div></div></section>`)
 on('return',()=>user.admin?adminPanel():back==='guide'?explore(d.site,r.query):go(back))
 $('scenario').onchange=()=>run(()=>map(r,back,$('scenario').value))
 if(!user.admin){
  $('trace').hidden=true
  document.querySelector('.legend .graph').hidden=true
 }
 dispose=mod.walk(data,stops,floor)
}

const tests8={lab:'Laboratuvar',mr:'MR / Görüntüleme',other:'Diğer işlem'}
const orders8=r=>Object.keys(tests8).filter(k=>r.exam?.[k])
const pending8=r=>orders8(r).filter(k=>!r.exam[k+'Result'])
const field8=(key,title,hint='',required=false)=>`<label>${title}<textarea rows="3" maxlength="1000" name="${key}" placeholder="${hint}" ${required?'required':''}></textarea></label>`
const line8=(title,text)=>text?`<div class="result8"><strong>${title}</strong><p>${esc(text)}</p></div>`:''
function summary8(r,view='all'){
 const e=r.exam
 return `<div class="summary8">
 ${view==='all'?line8('Tanı / Ön değerlendirme',e.diagnosis)+line8('Muayene notu',e.notes)+line8('Sevk · '+user.depts[e.referral],e.referral&&e.reason):''}
 ${view!=='results'?line8('Reçete · R-'+r.id,e.rx):''}
 ${view!=='rx'?orders8(r).map(k=>line8(tests8[k]+' · '+(e[k+'Result']?'Sonuçlandı':'Sonuç bekleniyor'),e[k]+(e[k+'Result']?'\n'+e[k+'Result']:''))).join(''):''}
 </div>`
}
function fileHeader8(r){
 const d=user.doctors[r.doc]
 return `<div><small>${dateText(r.slot)} · ${r.slot.slice(11)} · #${r.id}</small><h2>${user.doctor?esc(r.name):user.depts[d.dept]}</h2><p>${d.name} · ${user.sites[d.site]} · ${d.room}</p></div>`
}
function exam8(r){
 const d=user.doctors[r.doc]
 page('queue',`<div class="between"><h1>Hasta muayenesi</h1>${btn('back8','Sıraya dön','','back')}</div>
 <form id="exam8" class="stack">
 <div class="examgrid8"><aside class="card stack">
 <div class="row"><span class="avatar">${esc(r.name[0])}</span><span class="status waiting">Muayenede</span></div>
 ${fileHeader8(r)}
 <div><small>Poliklinik</small><h3>${user.depts[d.dept]} · ${d.floor}. kat</h3></div>
 <div><small>Hasta no · ${r.uid}</small><h3>Başvuru yakınmaları</h3></div>
 ${Object.entries(r.symptoms).map(([k,v])=>`<div class="between"><span>${esc(labels[k]||k)}</span><strong>${esc(v)}/7</strong></div>`).join('')||'<p>Yakınma kaydı yok.</p>'}
 ${line8('Başvuru önerisi',diseases[r.suggestion]||r.suggestion)}
 </aside><div class="stack">
 <section class="card stack"><h2>Muayene ve reçete</h2>
 ${field8('diagnosis','Tanı veya ön değerlendirme *','Değerlendirmenizi yazın',true)}
 ${field8('notes','Bulgular ve takip planı','Hastayla paylaşılacak notlar')}
 ${field8('rx','Reçete','Her ilacı ve kullanım bilgisini ayrı satıra yazın')}
 </section>
 <section class="card stack"><h2>Tetkik ve işlem istemleri</h2><p>Sonucu henüz çıkmayan istemleri daha sonra Tetkik takibi bölümünden tamamlayabilirsiniz.</p>
 ${Object.entries(tests8).map(([k,t])=>`<div class="pair8">${field8(k,t,'İstenen tetkik veya işlem')}${field8(k+'Result','Sonuç / Rapor','Varsa sonucu girin')}</div>`).join('')}
 </section>
 <section class="card stack"><h2>Poliklinik sevki</h2>
 <label>Hedef poliklinik<select name="referral" id="ref8"><option value="">Sevk yok</option>${Object.entries(user.depts).filter(([k])=>+k!==d.dept).map(([k,t])=>opt(k,t,'')).join('')}</select></label>
 ${field8('reason','Sevk gerekçesi','Sevk varsa doldurun')}
 </section>
 <div class="card stack"><label class="confirm8"><input type="checkbox" required> Bilgileri kontrol ettim. Hastanın kayıtlarına aktarılmasını onaylıyorum.</label><button class="main" id="complete8">Muayeneyi tamamla</button></div>
 </div></div></form>`)
 const form=$('exam8')
 const reason=form.elements.reason
 $('ref8').onchange=()=>{reason.disabled=!$('ref8').value;reason.required=!reason.disabled}
 $('ref8').onchange()
 on('back8',()=>{if(confirm('Kaydedilmeyen bilgiler silinecek. Sıraya dönmek istiyor musunuz?'))return office('queue')})
 form.onsubmit=e=>{e.preventDefault();run(async()=>{
 const exam=Object.fromEntries(new FormData(form))
 await api('finish',{id:r.id,exam,confirm:true})
 await office('queue');toast('Muayene tamamlandı. Hasta kaydı güncellendi.')
 })}
}
function file8(r,back){
 const todo=pending8(r)
 page('orders',`<div class="between"><h1>Muayene kaydı</h1>${btn('back8','Listeye dön','','back')}</div>
 <section class="card stack">${fileHeader8(r)}${summary8(r)}</section>
 ${todo.length?`<form id="pending8" class="card stack"><h2>Bekleyen sonuçlar</h2>${todo.map(k=>field8(k,tests8[k]+' sonucu','Rapor metni')).join('')}
 <label class="confirm8"><input type="checkbox" required> Girdiğim sonuçları kontrol ettim ve yayınlanmasını onaylıyorum.</label><button class="main">Sonuçları yayınla</button></form>`:''}`)
 on('back8',back)
 if(todo.length)$('pending8').onsubmit=e=>{e.preventDefault();run(async()=>{
 const results=Object.fromEntries([...new FormData(e.target)].filter(([,v])=>v.trim()))
 if(!Object.keys(results).length)throw Error('En az bir sonuç girin.')
 await api('results',{id:r.id,results,confirm:true});await back();toast('Sonuçlar yayınlandı.')
 })}
}
async function records(id){
 const {rows}=await api('list')
 const rx=id==='rx',doc=id==='orders'
 const list=rows.filter(r=>r.exam&&(rx?r.exam.rx:orders8(r).length)).sort((a,b)=>Number(!!pending8(b).length&&doc)-Number(!!pending8(a).length&&doc)||b.slot.localeCompare(a.slot))
 page(id,`<div class="between"><h1>${rx?'Reçetelerim':doc?'Tetkik takibi':'Tetkik sonuçlarım'}</h1>${btn('refetch8','Yenile')}</div>
 ${doc?`<div class="hint">${list.reduce((n,r)=>n+pending8(r).length,0)} istem sonuç bekliyor</div>`:''}
 ${list.map(r=>`<section class="card stack"><div class="between">${fileHeader8(r)}${doc?btn('open8'+r.id,pending8(r).length?'Sonuç gir':'Kaydı aç','main'):''}</div>${summary8(r,rx?'rx':'results')}</section>`).join('')||'<div class="card">Henüz kayıt bulunmuyor.</div>'}`)
 on('refetch8',()=>records(id))
 if(doc)for(const r of list)on('open8'+r.id,()=>file8(r,()=>records(id)))
}
run(start)
