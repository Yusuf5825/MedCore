# MedCore

MedCore, bir hastane randevusunun alınmasından muayene sonuçlarının paylaşılmasına kadar geçen süreci modelleyen bir veri yapıları projesidir. Flask uygulaması kayıtları SQLite'ta tutar ve C17 ile yazılan algoritmaları Python üzerinden `ctypes` ile çağırır. Three.js kat planını ve rota animasyonunu çizer.

![Mavişehir Hastanesi ikinci katında M204 odasına giden güzergâh](docs/rota.png)

## Uygulama

- **Hasta** şikâyetlerini seçerek poliklinik önerisi alabilir, randevu oluşturabilir, doktorun odasına giden yolu izleyebilir ve muayene kayıtlarına erişebilir.
- **Doktor** randevuları arar, bekleme sırasını yönetir, muayene kaydı oluşturur ve tetkik sonuçlarını yayımlar.
- **Yönetici** tüm randevularda arama yapar, algoritma ölçümlerini karşılaştırır, Dijkstra adımlarını inceler ve yerel veritabanının bakımını yapar.

Örnek kurulumda iki hastane, 15 poliklinik, 60 doktor ve 1.200 randevu bulunur. Her hekimin ayrı bir odası vardır. Hastaneler, kişiler ve planlar kurgusaldır. Yalnızca örnek kimlik ve sağlık bilgileri kullanın. Sentetik verilerle eğitilen öneri modeli klinik kullanım için doğrulanmamıştır.

## Veri yapıları ve algoritmalar

| Uygulamadaki işlem | Yöntem | Kaynak |
| --- | --- | --- |
| Randevu numarasından kayıt bulma | AVL ağacı, ikili ve doğrusal arama | [avl.c](c_engine/src/avl.c), [search.c](c_engine/src/search.c) |
| Ad ve numara sıralaması | Quick Sort, Merge Sort | [sorting.c](c_engine/src/sorting.c) |
| Muayene sırası | Üç öncelik düzeyi ve her düzeyde FIFO | [priority_queue.c](c_engine/src/priority_queue.c) |
| Öncelik değişikliğini geri alma ve yineleme | LIFO yığınları | [stack.c](c_engine/src/stack.c) |
| Girişten doktorun kapısına ulaşma | Ağırlıklı graf ve Dijkstra | [indoor.c](c_engine/indoor.c), [indoor.py](python_engine/indoor.py) |

[Zaman ve alan karmaşıklıkları](ALGORITMALAR.md) temel işlemlerle istek sırasında yapılan hazırlığı ayrı ayrı açıklar.

## Kurulum

64 bit Python 3.12 ve GCC gerekir. Windows'ta MinGW-w64 GCC'nin `PATH` üzerinde olması gerekir. Komutları proje kökünde çalıştırın.

### Windows

```powershell
python -m venv .venv
.\.venv\Scripts\python.exe -m pip install -r requirements-web.txt
.\.venv\Scripts\python.exe build_windows.py
.\.venv\Scripts\python.exe app.py --demo --open
```

Sonraki açılışlarda `DEMO_BASLAT.bat` kullanılabilir. C kaynaklarını değiştirirseniz uygulamayı kapatıp derleme adımını tekrarlayın.

### Linux

```bash
python3 -m venv .venv
source .venv/bin/activate
python -m pip install -r requirements-web.txt
python app.py --demo --open
```

Linux'ta ilk açılışta C kütüphaneleri derlenir. Uygulama yalnızca yerel adreste çalışır. `--demo` günün saatini 08.30 olarak sabitler. Gerçek saat için `python app.py` kullanın.

### Hesaplar ve örnek akış

İlk açılışta uygulama yerel anahtar ve parolaları üretir. Giriş sayfası yüklendikten sonra aşağıdaki dosyaları kullanabilirsiniz.

| Rol | Yerel dosya |
| --- | --- |
| Hasta | `storage/ornek_hastalar.txt` veya yeni kayıt |
| Doktor | `storage/doktorlar.txt` |
| Yönetici | `storage/yonetici.txt` |

Hasta ve doktor oturumlarını ayrı tarayıcı profillerinde açın. Hastane rehberinde Mavişehir Nöroloji bölümünden D1071'i seçin. M204 kapısına en kısa yol 68 metredir. Geçit kapatıldığında rota 80 metreye çıkar. Yönetici hesabında aynı hekimin bir randevusunu açarak graf üzerindeki adımları izleyebilirsiniz.

### Testler

Sanal ortam etkin ve C kütüphaneleri hazırken çalıştırın.

```bash
python -m unittest test_portal -v
```

Testler geçici veritabanı kullanır. Rotalar 60 doktor ve altı senaryoda bağımsız bir en kısa yol hesabıyla karşılaştırılır. Testler ayrıca rol sınırlarını, randevu çakışmalarını, sırayı, muayene sonuçlarını ve bakım işlemlerini kapsar.

## Dosyalar

Portal, `model/experiment_005.pth` ağırlıklarını ve ilgili ön işleme ayarlarını kullanır. Çıkarım için PyTorch kurulumu gerekmez. Three.js lisansı [THREE-LICENSE.txt](python_engine/static/THREE-LICENSE.txt) dosyasındadır.

Yerel anahtar, parolalar, kayıtlar ve yedekler `storage/` altında saklanır. Bu klasörü paylaşmayın.
