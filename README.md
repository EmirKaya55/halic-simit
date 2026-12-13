# Haliç Simit

Haliç kıyısında geçen, birinci şahıs kameralı simitçilik oyunu. Pastaneden sipariş ver, kuryeden kolileri al ve meydandaki müşterilere simit sat.

![Haliç meydanı](docs/Halic-Meydan.png)

## Windows'ta oyna

[Releases](../../releases) bölümünden Windows x64 ZIP dosyasını indir. Arşivin tamamını çıkar ve HalicSimit klasöründeki **HalicUE.exe** dosyasını çalıştır. Engine ve HalicUE klasörlerini uygulamayla birlikte tut. Oynamak için Unreal Editor gerekmez.

| Tuş | İşlev |
| --- | --- |
| WASD ve fare | Yürü ve etrafa bak |
| Space | Zıpla |
| E | Pastanede sipariş ver veya arabanın yanında teslim al |
| P | Telefonu aç veya kapat |
| Sol tık | Sağ alttaki telefonda Sipariş veya Geliştirme uygulamasını aç. İşlem düğmesine tıkla. Alt çubuktan geri dön veya kapat. |
| G | Arabanın önüne veya arkasına yaklaşarak tut. WASD ile it, tekrar G ile bırak. |
| F / R | Arabada müşteri için simit hazırla / teslim et |
| Enter | Gün sonu ekranından ertesi sabaha geç |
| Esc | Duraklat, alt menüden geri dön veya oyuna devam et |
| Yön tuşları ve Enter | Menüde gezin, ayarları değiştir ve seçimi onayla |

## Duraklatma ve ayarlar

Esc ile menüyü açınca saat, şehir hareketleri, satışlar ve teslimatlar durur. **Devam et** veya tekrar Esc ile kaldığın yerden devam edebilirsin. **Kaydet ve çık** seçeneği önce onay ister. Vazgeçmek için Esc tuşuna bas.

**Ayarlar** bölümünde fareyle sürükleyerek veya sol ve sağ ok tuşlarıyla menü müziğini, oyun sesini ve fare hassasiyetini değiştir. Görüntü kalitesi için Düşük, Orta veya Yüksek seç. Tercihler otomatik olarak %LOCALAPPDATA%/HalicUE/Saved/HalicAyarlar.ini dosyasına kaydedilir.

300 TL ve boş vitrinle başlarsın. Pastanedeki çalışana yaklaş ve **E** ile 240 TL karşılığında 24 simit sipariş et. Kurye arabaya gelince yanına git ve **E** ile koliyi al. Vitrine yaklaş, vitrine bak ve **E** tuşunu basılı tut. Elini tuştan çekince veya uzaklaşınca dizim durur. Kalan simitleri daha sonra dizebilirsin. 24 simidi yerleştirdiğinde servis başlar. Her simit kasaya 15 TL ekler. İlk partinin sonunda bahşiş ve yükseltme giderleri hariç bakiyen 420 TL olur.

Telefonla da aynı pastaneden 24 simit sipariş edebilirsin. Teslim almak için telefonu kapat ve arabanın yanında **E** tuşuna bas. Vitrin genişletmeleri 120 ve 240 TL tutar. Her kademe, müşteriye satış yapılabilen mesafeyi 24 cm artırır. Boş vitrinde yeni sipariş için 240 TL ayrılır.

## Hızlı servis

Arabanın müşteri tarafında, servis noktasının 1,5 metre yakınında bekle. Arabanın yanındaki küçük sehpada maşa, simit tepsisi ve kese kâğıtları bulunur. Müşterinin başında sayaç belirdiğinde **F** ile maşayı kullan. Maşa tepsideki simidi alıp keseye bırakır. Paketleme 0,4 saniye sürer. Müşteriye yaklaş ve teslim uyarısını görünce **R** ile keseyi müşteriye ver. Maşa yerine döner, yeni kese ücretsiz açılır. Sıranın başına gelen müşteri **20 saniye** bekler. Gösterge yeşilden sarıya, sonra kırmızıya döner. Teslim anındaki bahşiş ilk 4 saniyede **5 TL** olur ve her 4 saniyede 1 TL azalır. Süre dolarsa müşteri ayrılır, simit stokta kalır ve sıradaki müşterinin kendi süresi başlar.

Arabadan uzaklaşırsan veya müşteri giderse hazırlık iptal olur. Yalnızca teslim ettiğin simit stoktan düşer. Yarım kalan hazırlık kayıt yüklenince veya gün değişince iptal olur. Kazandığın bahşiş kasada kalır ve o günün kârına eklenir.

## Gün döngüsü ve kayıt

![Gün sonu raporu](docs/Gun-Sonu.png)

Saat 07.00’de başlayan iş günü, dört dakika sonra 19.00’da biter. Güneş gün boyunca yön ve renk değiştirir. Akşam satışlar durur. Raporda satılan adet, ciro, satılan ürünlerin maliyeti, günlük kâr, kasa ve kalan stok görünür. Her simidin satış fiyatı 15 TL, maliyeti 10 TL’dir. Koli ücreti siparişte kasadan düşer. Kâr hesabına o gün satılan simitlerin maliyeti ve o gün yapılan vitrin harcaması girer.

Enter ile ertesi sabah arabaya dönersin. Günlük satış sayacı sıfırlanır. Kasa, stok, vitrin kademesi ve ödenmiş siparişler korunur. Gün sonu ekranından çıkarsan tekrar açtığında aynı rapora dönersin.

Windows sürümü ilerlemeyi otomatik olarak %LOCALAPPDATA%\HalicUE\Saved\SaveGames klasöründeki Halic-0.sav ve Halic-1.sav dosyalarına dönüşümlü kaydeder. Yedek alırken oyun kapalıyken iki dosyayı birlikte kopyala. Son kayıt okunamazsa oyun bir önceki sağlam kaydı yükler. Bu dosyalar GitHub’a gönderilmez. Tarayıcı sürümünün kayıtları ayrıdır.

## Kaynaktan derleme

Unreal Engine 5.8, uyumlu MSVC C++ derleyicisi ve Windows SDK gerekir. HalicUE.uproject dosyasından Visual Studio proje dosyalarını oluştur. Development Editor ve Win64 hedefleriyle derleyip projeyi aç. Başlangıç haritası /Game/Halic/SimitMeydani.

- Oyun mantığı ve arayüz — Source/HalicUE/HalicUE.cpp
- Işık ve gölge ayarları — Source/HalicUE/Morning.inl
- Gün, kayıt ve rapor ekranı — Source/HalicUE/Day.inl ve DayUI.inl
- Kurye animasyonu — Source/HalicUE/Delivery.inl
- Harita ve hareketler — Content/Halic

Windows için Shipping yapılandırmasını seçip projeyi paketle. Paketlenmiş oyunu -HalicKontrol parametresiyle çalıştırmak sipariş, teslimat ve ilk satış kontrolünü başlatır. Sonuç %LOCALAPPDATA%/HalicUE/Saved/HalicKontrol.txt dosyasına yazılır.

![Simit arabası](docs/Halic-Isik.png)

Unreal Engine ve projeyle gelen Epic Games şablon varlıkları kendi lisans koşullarına tabidir.
