# Veri yapılarının sunumdaki karşılığı

C motorunda anahtar randevu numarasıdır. Böylece aynı hastanın farklı ziyaretleri ayrı kayıtlar olarak işlenir. Aşağıdaki maliyetler temel algoritmalar içindir. n kayıt, q bekleyen, h öncelik değişikliği, V konum sayısıdır.

| İşlem | Uygulamadaki örnek | Zaman | Ek alan |
|---|---|---|---|
| AVL ekleme / arama / silme | Filtrelenmiş listeyi kurma ve numara araması, silme C API içinde | O(log n) | En çok O(log n) çağrı yığını |
| Quicksort | Randevu listesini ada göre sıralama | Ortalama O(n log n), en kötü O(n²) | En çok O(n) |
| Mergesort | Randevu numarasına göre sıralama | O(n log n) | O(n) |
| Binary search | Yönetici panelinde numara araması | O(log n) | O(1) |
| Doğrusal arama | Aynı numaranın dizide sırayla aranması | O(n) | O(1) |
| Stack push / pop / peek | Öncelik değişimini geri alma ve yineleme | O(1) | İşlem başına O(1), geçmiş O(h) |
| Queue enqueue / dequeue / peek | Eşit öncelikte geliş sırası | O(1) | İşlem başına O(1), kuyruk O(q) |
| Priority Queue | Üç FIFO kuyruğundan en yüksek dolu önceliği çağırma | Sabit üç seviye için O(1) | O(q) toplam |
| Kuyrukta üyelik / iptal | Yinelenen kaydın denetimi, kuyruktan çıkarma | O(q) | O(1) |
| Dijkstra | Girişten randevunun polikliniğine rota | O(V²) | O(V) ek, komşuluk matrisi O(V²) |

## İşlemlerin tamamı

SQLite kalıcı kaynaktır. C kütüphanesi tek global durum kullandığı için her istekte kilit altında ilgili doktora ait geçici yapı yeniden kurulur. Böylece iki doktorun kayıtları karışmaz. Bu kurulum AVL için O(n log n), kuyruk üyelik taramalarıyla en kötü O(n²) olabilir. Binary search ve doğrusal arama öncesi AVL'nin sıralı dolaşımı O(n) zaman ve dizi alanı alır. Varsayılan saat sırası Python ile sağlanır. Ad sırası C metin karşılaştırmasına dayanır ve Türkçe sözlük sırasından farklı olabilir.

Öncelik geçmişi randevu başına saklanır. C yığınları geçmişten yeniden kurulur, imleç geri alma ve yineleme konumunu belirtir. Bu işlem O(h) maliyetlidir. Geri aldıktan sonra yeni bir öncelik vermek ileri geçmişi siler. Sıraya katılım ve doktorun çağırması ayrı işlemlerdir. Geri alma yalnızca bekleyen hastanın önceliğine uygulanır.

## Sayacın anlamı

Tarih seçilmediğinde doktora ait tüm randevular C motoruna girer. Tarih seçilirse sadece o tarihin kayıtları kullanılır. Muayene kuyruğu bugünkü hastaları işler. Hasta adında metin filtresi uygulanır. Doktorun numara sorgusu AVL ile yapılır. Yönetici paneli tüm randevuları veya isteğe bağlı olarak seçilen doktorun kayıtlarını alır ve C motorunda AVL, ikili arama ve doğrusal aramayı aynı kayıtlar üzerinde çalıştırır. Sonuç seçilen yöntemden alınır. Sayaç her yöntemin kontrol ettiği kayıt sayısını gösterir. Dizi hazırlama, veritabanı okuma ve kullanıcı arayüzü bu sayaca girmez. Küçük listelerde yöntemlerin aynı sayıda karşılaştırma yapması mümkündür.

## Hastane grafı

python_engine/indoor.py her doktor için ayrı bir kapı üretir. Mavişehir 441, Çınar 430 düğüm içerir. Koridor boyunca komşu noktalar 6 m, iki kanat arasındaki geçit 22 m, oda bağlantısı 3 m olarak modellenir. Bir kat için asansör 4 m, ana merdiven 10 m, yangın merdiveni 12 m ağırlık alır.

c_engine/indoor.c içinde her turda kesinleşmemiş en küçük uzaklık seçilir ve komşu mesafeleri güncellenir. Hedef kesinleşince arama biter. Önceki düğüm dizisi rotayı, kesinleşme sırası Dijkstra gösterimini oluşturur. Her Dijkstra çalışması O(V²) zaman alır. Kapalı geçit örneğinde ana yolun kenarları sırayla denenir. Alternatif bulunana kadar k aday denenirse toplam süre O((k+1)V²) olur.

D1071 için otomatik rota 68 m, geçit kapalı rotası 80 m ve ana merdiven rotası 128 m uzunluğundadır. JSON yanıtındaki lengths dizisinin toplamı en kısa mesafeyi verir.

Windows için yeni modülü proje kökünden MinGW x64 ile yeniden derlemek isterseniz aşağıdaki komutu kullanın.

~~~powershell
gcc -std=c17 -O2 -shared c_engine/indoor.c -o c_engine/build/indoor.dll
~~~
