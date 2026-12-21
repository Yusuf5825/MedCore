"""Run with python -m unittest test_portal. Uses a temporary database."""
import heapq
import sqlite3
from datetime import date, timedelta
from unittest.mock import patch
import unittest
from pathlib import Path
from tempfile import TemporaryDirectory
from python_engine.indoor import building, route
from python_engine.portal import DEPTS, DOCS, create_app


class Routes(unittest.TestCase):
    def test_doors(self):
        self.assertEqual(len({d['room'] for d in DOCS.values()}),60)
        for code,d in DOCS.items():
            for m in ['auto','lift','stairs','outage','blocked','fire']:
                plan=route(code,d['site'],m,DEPTS)
                self.assertEqual(plan['nodes'][plan['path'][-1]]['room'],d['room'])
                graph=[{} for _ in plan['nodes']]
                for a,b,w,k in plan['edges']:
                    if m!='fire':self.assertNotEqual(k,'fire')
                    graph[a][b]=graph[b][a]=w
                if m=='blocked':
                    a,b=plan['closed']
                    self.assertNotIn(b,graph[a])
                if m=='outage':self.assertEqual(plan['via'],'Asansör B')
                q=[(0,plan['path'][0])]
                seen=set()
                while q:
                    dist,v=heapq.heappop(q)
                    if v in seen:continue
                    seen.add(v)
                    if v==plan['path'][-1]:break
                    for j,w in graph[v].items():heapq.heappush(q,(dist+w,j))
                self.assertEqual((v,dist),(plan['path'][-1],plan['meters']))

    def test_routes(self):
        # Independent heap implementation to verify the C adjacency matrix solver.
        for site in range(2):
            nodes, edges, start, doors, _ = building(site)
            for mode in ['auto', 'stairs', 'lift']:
                graph = [{} for _ in nodes]
                for a, b, w, k in edges:
                    if k!='fire' and (mode == 'auto' or k in ('walk', mode)):
                        graph[a][b] = graph[b][a] = w
                distance = {}
                queue = [(0, start)]
                while queue:
                    d, u = heapq.heappop(queue)
                    if u in distance:
                        continue
                    distance[u] = d
                    for v, w in graph[u].items():
                        if v not in distance:
                            heapq.heappush(queue, (d + w, v))
                for dept in DEPTS:
                    r = route(dept, site, mode, DEPTS)
                    self.assertEqual(r['meters'], distance[doors[dept]])
                    path = r['path']
                    self.assertEqual((path[0], path[-1]), (start, doors[dept]))
                    self.assertEqual([graph[a][b] for a,b in zip(path,path[1:])], r['lengths'])
                    self.assertEqual(sum(r['lengths']), r['meters'])
                    self.assertEqual(r['trace'][-1][0], doors[dept])
                    self.assertEqual([d for v,d,_ in r['trace']], sorted(distance[v] for v,_,_ in r['trace']))


class Portal(unittest.TestCase):
    def setUp(self):
        tmp = TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.folder = Path(tmp.name)
        self.app = create_app(self.folder)
        self.app.config.update(TESTING=True, DEMO=True)
        self.patient = self.app.test_client()
        self.api(self.patient, 'register', login='00000000001', name='Test Hasta', pw='TestHasta123')
        self.day = self.api(self.patient, 'state')['today']

    def api(self, client, op, expected=200, **data):
        reply = client.post('/portal/' + op, json=data, headers={'X-MedCore':'1'})
        self.assertEqual(reply.status_code, expected, reply.get_json())
        return reply.get_json()

    def doctor(self, code):
        c = self.app.test_client()
        with c.session_transaction() as s:
            s.update(uid=code, doctor=True)
        return c

    def test_capacity_and_restart(self):
        def check():
            with sqlite3.connect(self.folder / 'portal.sqlite3') as db:
                counts = db.execute("SELECT doc,substr(slot,1,10),count(*),sum(status='waiting') FROM visits GROUP BY 1,2 ORDER BY 1,2").fetchall()
                self.assertEqual(len(counts), len(DOCS) * 3)
                self.assertEqual(db.execute("SELECT COUNT(DISTINCT uid) FROM visits").fetchone()[0],1200)
                self.assertEqual(db.execute("SELECT COUNT(DISTINCT name) FROM users JOIN samples ON users.id=samples.uid").fetchone()[0],1200)
                for code,day,n,q in counts:
                    self.assertEqual(n,[11,6,3][(date.fromisoformat(day)-date.fromisoformat(self.day)).days])
                    self.assertEqual(q, 4 if day == self.day else 0)
                self.assertEqual(db.execute("SELECT count(*) FROM visits WHERE doc IN ('D1181','D1071') AND substr(slot,-5) IN ('11:30','15:30')").fetchone()[0],0)
                return counts
        before = check()
        app = create_app(self.folder)
        app.config.update(DEMO=True)
        self.api(app.test_client(),'state')
        self.assertEqual(before,check())

    def test_admin_separation_and_monitor(self):
        code='D1181'
        self.api(self.patient,'monitor',expected=403,code=code,number=0)
        doctor=self.doctor(code)
        self.api(doctor,'monitor',expected=403,code=code,number=0)
        pw=(self.folder/'yonetici.txt').read_text(encoding='utf-8-sig').splitlines()[1].split(' | ')[1]
        admin=self.app.test_client()
        self.api(admin,'login',role='admin',login='admin',pw=pw)
        state=self.api(admin,'state')
        self.assertTrue(state['admin'])
        self.assertEqual(len(state['doctors']),60)
        self.assertIn(str(state['doctors'][code]['dept']),state['depts'])
        self.assertIn('trace',self.api(admin,'admin_map',code=code))
        self.assertNotIn('trace',self.api(self.patient,'guide',code=code))
        self.assertEqual(self.api(admin,'state')['name'],'Site yöneticisi')
        result=self.api(admin,'monitor',code=code,number=0)
        self.assertTrue(result['ok'])
        self.assertEqual(result['visits'],1200)
        self.assertEqual(result['sampleUsers'],1200)
        number=self.api(doctor,'list')['rows'][0]['id']
        result=self.api(admin,'monitor',code=code,number=number)
        self.assertTrue(result['search'])
        self.assertTrue(result['found'])
        self.assertEqual(result['records'],20)
        self.assertEqual(set(result['sort']),{'Quicksort','Mergesort'})
        self.assertFalse(self.api(admin,'monitor',code=code,number=999999)['found'])
        self.assertEqual(set(result['search']),{'avl','binary','linear'})
        self.api(admin,'list',expected=403)
        bad=self.app.test_client()
        self.api(bad,'login',role='admin',login='admin',pw='incorrect-password',expected=400)

    def test_global_and_maintenance(self):
        pw=(self.folder/'yonetici.txt').read_text(encoding='utf-8-sig').splitlines()[1].split(' | ')[1]
        admin=self.app.test_client()
        self.api(admin,'login',role='admin',login='admin',pw=pw)
        record=self.api(admin,'monitor',term='#500',order='id')
        self.assertEqual(record['records'],1200)
        self.assertEqual(record['selected']['doc'],'D1181')
        self.assertEqual(record['sort']['Quicksort'],719400)
        self.assertEqual(self.api(admin,'monitor',term=record['selected']['name'])['selected']['id'],500)
        self.assertEqual(self.api(admin,'monitor',term='#500',code='D1071')['matches'],0)
        for c in [self.patient,self.doctor('D1181')]:
            self.api(c,'ops',expected=403)
            self.api(c,'maintenance',expected=403,action='pause')
        for action in ('backup','check','optimize','pause'):
            self.api(admin,'maintenance',action=action)
        self.api(self.patient,'book',expected=503,code='D1181',date=self.day,time='11:30')
        status=self.api(admin,'ops')
        self.assertGreater(status['pause'],0)
        self.assertNotIn(record['selected']['name'],str(status))
        self.assertNotIn(pw,str(status))
        with sqlite3.connect(self.folder/'backups'/status['last']) as backup:
            self.assertEqual(backup.execute('select count(*) from visits').fetchone()[0],1200)
        self.api(admin,'maintenance',action='resume')
        new=self.api(self.patient,'book',code='D1181',date=self.day,time='11:30')
        self.assertEqual(self.api(admin,'monitor',term='test hasta')['selected']['id'],new['id'])

    def test_sample_login(self):
        entries=(self.folder/'ornek_hastalar.txt').read_text(encoding='utf-8-sig').splitlines()[1:]
        self.assertEqual(len(entries),1200)
        code,login,pw,name=next(line for line in entries if line.startswith('D1181')).split(' | ')
        client=self.app.test_client()
        self.api(client,'login',login=login,pw='wrong-password',expected=400)
        self.api(client,'login',login=login,pw=pw)
        self.assertEqual(self.api(client,'state')['name'],name)
        self.assertEqual([r['doc'] for r in self.api(client,'list')['rows']],[code])

    def test_all_dates_and_filters(self):
        doctor=self.doctor('D1181')
        tomorrow=(date.fromisoformat(self.day)+timedelta(days=1)).isoformat()
        self.assertEqual(len(self.api(doctor,'list')['rows']),20)
        self.assertEqual(len(self.api(doctor,'list',date='')['rows']),20)
        self.assertEqual(len(self.api(doctor,'list',date=tomorrow)['rows']),6)
        self.api(doctor,'list',date='2026-02-31',expected=400)
        before=self.api(doctor,'revision')['rev']
        key=self.api(self.patient,'book',code='D1181',date=tomorrow,time='15:30')['id']
        self.assertGreater(self.api(doctor,'revision')['rev'],before)
        self.assertEqual(len(self.api(doctor,'list')['rows']),21)
        self.assertEqual(self.api(doctor,'list',number=key)['rows'][0]['id'],key)
        self.assertEqual(self.api(doctor,'list',number=key,date=self.day)['rows'],[])
        self.assertEqual(self.api(self.doctor('D1182'),'list',number=key)['rows'],[])
        self.api(doctor,'arrive',id=key,expected=400)
        self.api(self.patient,'cancel',id=key)
        self.assertEqual(self.api(doctor,'list',number=key)['rows'][0]['status'],'cancelled')
        self.assertIn('15:30',self.api(self.patient,'slots',date=tomorrow,code='D1181')['free'])

    def test_rollover_and_normal_start(self):
        key=self.api(self.patient,'book',code='D1181',date=self.day,time='11:30')['id']
        new_day=date.fromisoformat(self.day)+timedelta(days=1)
        import datetime
        with patch('python_engine.portal.datetime', wraps=datetime.datetime) as clock:
            clock.now.return_value=datetime.datetime.combine(new_day,datetime.time(8,30))
            new_app=create_app(self.folder)
            client=new_app.test_client()
            self.api(client,'login',login='00000000001',pw='TestHasta123')
            rows=self.api(client,'list')['rows']
            self.assertEqual([(r['id'],r['slot']) for r in rows],[(key,self.day+'T11:30')])
            with sqlite3.connect(self.folder/'portal.sqlite3') as db:
                self.assertEqual(db.execute("SELECT COUNT(*) FROM visits").fetchone()[0],1201)
                self.assertEqual(db.execute("SELECT COUNT(*) FROM visits WHERE slot LIKE ? AND status='waiting'",(new_day.isoformat()+'%',)).fetchone()[0],240)

    def test_v2_records_and_normal_mode(self):
        with TemporaryDirectory() as folder:
            app=create_app(folder)
            with sqlite3.connect(Path(folder)/'portal.sqlite3') as db:
                db.execute("INSERT INTO users(login,name,pw) VALUES('sample:old','Old sample',''),('manual','Keep me','test')")
                db.execute("INSERT INTO visits(uid,doc,slot,symptoms,suggestion) VALUES(1,'D1181',?,'{}','')",(self.day+'T10:00',))
                db.execute("INSERT INTO visits(uid,doc,slot,symptoms,suggestion) VALUES(2,'D1181',?,'{}','')",(self.day+'T11:30',))
            self.api(app.test_client(),'state')
            with sqlite3.connect(Path(folder)/'portal.sqlite3') as db:
                self.assertEqual(db.execute("SELECT COUNT(*) FROM visits WHERE doc='D1181'").fetchone()[0],21)
                self.assertEqual(db.execute("SELECT doc,slot FROM visits WHERE uid=2").fetchone(),('D1181',self.day+'T11:30'))
                self.assertEqual(db.execute("SELECT doc FROM visits WHERE uid=1").fetchone()[0],'v2:D1181')

    def test_booking_search_queue(self):
        doctor = self.doctor('D1071')
        def action(op, **data):
            return self.api(doctor, op, **data)
        choice = dict(code='D1071', date=self.day, time='11:30')
        key = self.api(self.patient, 'book', **choice)['id']
        self.api(self.patient, 'book', expected=400, **choice)
        self.api(self.doctor('D1072'), 'arrive', expected=400, id=key)
        plan=self.api(self.patient,'route',id=key)
        self.assertEqual(plan['nodes'][plan['path'][-1]]['code'],'D1071')
        for method in ('avl','binary','linear'):
            result = action('list', number=key, method=method)
            self.assertEqual([r['id'] for r in result['rows']], [key])
            self.assertNotIn('search',result['report'])
        for order in ('id','name'):
            table = action('list', order=order)
            self.assertNotIn('sort',table['report'])
            col = [r[order] for r in table['rows']]
            self.assertEqual(col, sorted(col))
        queue = action('list')['queue']
        self.assertEqual(len(queue), 4)
        action('arrive', id=key)
        self.assertEqual(action('list')['queue'], queue + [key])
        action('priority', id=key, level=3)
        self.assertEqual(action('list')['queue'][1], key)
        action('undo', id=key)
        self.assertEqual(action('list')['queue'][-1], key)
        action('redo', id=key)
        self.assertEqual(self.api(self.patient,'list')['rows'][0]['position'], 2)
        self.assertEqual(action('call')['id'], queue[0])
        action('call', expected=400)
        action('finish',id=queue[0],expected=400)
        action('finish',id=queue[0],confirm=True,exam={'diagnosis':'Kontrol'})
        self.assertEqual(action('call')['id'], key)
        exam=dict(diagnosis='Test',rx='Test reçete',mr='Görüntüleme',lab='Analiz',labResult='Test raporu',referral='5',reason='Kontrol')
        action('finish',id=key,confirm=True,exam=exam)
        self.api(self.doctor('D1072'),'results',expected=400,id=key,results={'mr':'test'},confirm=True)
        self.api(self.patient,'results',expected=400,id=key,results={'mr':'test'},confirm=True)
        action('results',id=key,results={'mr':'Rapor'},confirm=True)
        action('results',expected=400,id=key,results={'mr':'Rapor2'},confirm=True)
        saved=self.api(self.patient,'list')['rows'][0]['exam']
        self.assertEqual(saved['mrResult'],'Rapor')
        for k,v in exam.items():self.assertEqual(saved[k],v)
        self.assertEqual(self.api(self.patient, 'list')['rows'][0]['status'], 'done')


if __name__ == '__main__':
    unittest.main()
