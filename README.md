# Haliç Simit

Haliç kıyısında simit arabanı işlet. Tek başına veya arkadaşlarınla simit ve içecek sat, çalışan işe al ve kendi dükkânını aç. Oyun birinci şahıs kamerasıyla oynanır ve en fazla dört oyuncuyu destekler.

**[Windows x64 için indir · v0.29.0](https://github.com/EmirKaya55/halic-simit/releases/download/v0.29.0/Halic-Simit-Windows-x64-v0.29.0.zip)** · [Sürüm notları ve SHA-256](https://github.com/EmirKaya55/halic-simit/releases/tag/v0.29.0)

![Haliç meydanı](docs/Halic-Meydan.png)

Meydanda kediler ve köpekler dolaşır, güvercinler yem arar. Martılar kıyı boyunca süzülür. Hayvanlar şehir animasyonuyla birlikte hareket eder ve oyuncunun yolunu kapatmaz. Besleme başına vitrinden bir simit düşer. Müşterinin siparişi ve yeni koli bütçesi korunur. Aynı anda bir hayvan etkileşimi yapılabilir.

## Meydan olayları

Mesai sırasında olaylar rastgele sırayla gelir. Belediyenin otomatik kapısından gir. İçerideki memura yaklaşıp **E** ile 10 TL karşılığında ruhsat al. Ücret ortak kasadan bir kez düşer. Önceden alınan ruhsatlar geçerlidir. Ruhsat ortak işletme için kalıcıdır. Ruhsatsız denetimde 50 TL ceza kesilir. Eksik tutar borca eklenir. Ruhsatın varsa zabıta geldiğinde 32 saniye içinde tezgâhta **L** tuşuna bas. Süreyi kaçırırsan 18 saniye yeni müşteri alınmaz. Rakip tezgâh müşteri aralıklarını uzatır. Maç çıkışı ve ünlü şef Ece’nin oyun içi paylaşımı talebi artırır. Paylaşım için Ece’nin siparişini tamamla. Kurye %25 olasılıkla 10–20 saniye gecikir.

## Windows'ta oyna

ZIP arşivinin tamamını çıkar ve **HalicSimit/HalicUE.exe** dosyasını çalıştır. Engine ve HalicUE klasörlerini uygulamayla birlikte tut. Oynamak için Unreal Editor gerekmez.

Açılışta ana menü gelir. **Devam Et** son sağlam kaydın gününü, saatini ve bakiyeni gösterir. Kayıt yoksa **Yeni Oyun** seçilidir. Mevcut kaydın üzerine yazmadan önce onay istenir. **Ayarlar** ve **Çıkış** ana menüden de kullanılabilir.

## İlk satış

1. **P → Sipariş** üzerinden simit siparişi ver. Kurye geldiğinde **E** ile koliyi al.
2. Vitrine yaklaş ve simitleri dizmek için **E** tuşunu basılı tut. Hazır olduğunda **B** ile mesaiyi başlat.
3. Ön camı **E** ile aç. Yan masadan **1** ile maşayı, **2** ile keseyi al.
4. Her simidi **F** ile alıp **sol tık** ile keseye koy. İçecek istenmişse açık alt dolaba bakıp **F** ile içeceği al.
5. **R** ile siparişi teslim et. Ödemeyi [kartla](#kartla-ödeme) veya [nakit](#nakit-ödeme) tamamla.

## Kontroller

| Tuş | İşlev |
| --- | --- |
| WASD ve fare | Yürü ve etrafa bak |
| Space | Zıpla |
| E | Camı veya dolabı açıp kapat, kuryeden koli al ya da kasayı kullan |
| E basılı | Simit kolisini vitrine diz |
| 1 / 2 | Yan masadan maşa / kese al veya geri bırak |
| F | Simit al, dolaba bir içecek diz veya siparişteki içeceği al |
| Sol tık | Simidi keseye koy veya telefonda seçim yap |
| R | Siparişi teslim et veya para üstünü ver |
| P | Telefonu aç veya kapat |
| L | Tezgâhta zabıtaya ruhsat göster |
| K / H | Yakındaki kedi veya köpeğe bakıp K ile sev, H ile simit ver |
| T | Açık zemine simit at, martılar gelip yesin |
| G | Arabayı tut veya bırak. Tutarken WASD ile it. |
| B | Tezgâhta mesaiyi başlat veya 19.00’da günü kapat |
| Enter | Gün sonu ekranından ertesi sabaha geç |
| Esc | Duraklat, alt menüden geri dön veya oyuna devam et |
| Yön tuşları ve Enter | Menüde gezin, ayarları değiştir ve seçimi onayla |

## Arkadaşlarla oyna (2–4 kişi)

Ana menüde **Online** bölümünden Steam davetine katılabilir veya yerel ağ koduyla oda açıp arkadaşlarını davet edebilirsin.

### Steam test lobisi

1. Herkes kendi Steam hesabına giriş yapsın. Steam oyun içi arayüzünü etkinleştirin ve aynı sürümün **HalicUE.exe** dosyasını iki bilgisayarda da açın. Bu test sürümü App ID 480 kullandığından Steam'de Spacewar görünebilir. Daveti oyun açıkken kabul edin.
2. Ev sahibi meydanda **Esc → Steam lobisi oluştur** veya **F6** ile dört kişilik arkadaş lobisi oluştursun. Hazır mesajından sonra **Esc → Lobi · Oyuncular → Arkadaş davet et** veya **F7** ile Steam arkadaş listesini açıp davet göndersin.
   - **F5** doğrudan oyun içindeki Steam arkadaş seçicisini açar. Sol ve sağ oklarla çevrimiçi arkadaşını seçip **Enter** ile davet gönder. **F5** listeyi kapatır. Steam arayüzü devre dışıysa **F7** de bu listeyi açar.
3. Misafir başka bir odada değilken daveti Steam üzerinden kabul etsin. Bağlantı kurulunca oyuncu sayısı güncellenir. Diğer oyuncuların başlarının üzerinde Steam adları görünür. Yerel ağda veya isim henüz yüklenmediyse oyuncu numarası gösterilir. **Esc → Lobi · Oyuncular** ekranında Steam adları (yerel ağda oyuncu numaraları), ev sahibi ve boş yerler görünür. Misafir **Lobiden ayrıl** ile kendi oyununa döner. Ev sahibi **Lobiyi kapat ve ayrıl** ile oturumu herkes için sonlandırır. Yalnızca ev sahibi bir misafirin satırını seçip **Oyuncuyu at** işlemini onaylayabilir. Bu işlem kalıcı yasaklama değildir.
4. İlk denemede oyuncu sayısının iki ekranda da 2/4 olduğunu, hareketleri ve bir satıştan sonra kasa ile stoğun eşleştiğini kontrol edin.

Steam oturumu Steam Networking Messages kullanır. Yerel ağ kodu veya Tailscale gerekmez. Kaynaktan derlerken Unreal Engine 5.8 Steamworks SDK'sını kullanın ve steam_api64.dll dosyasını Shipping EXE'sinin yanına koyun. App ID 480 yalnızca geliştirme testi içindir.

### Yerel ağ seçeneği

Herkes oyunun aynı Windows sürümünü açsın. Aynı yerel ağa bağlanın veya farklı evlerden oynarken Tailscale gibi ortak bir özel IPv4 ağı kullanın. Steam hesabı gerekmez. Oda UDP 27841 kullanır. Daveti yalnızca güvendiğin kişilerle paylaş. Yerel ağdaki oyun paketleri şifrelenmez.

1. Meydandayken **F10** ile oda aç. Panoya kopyalanan HALIC24 kodunu arkadaşlarına özel mesajla gönder.
2. Birden çok ağ varsa **F9** sonraki adresle yeni bir kod kopyalar. Ortak ağdaki adresi kullan. **F10** aynı daveti tekrar kopyalar.
3. Arkadaşların davet metnini kopyalayıp kendi oyunlarında **F11** tuşuna bassın. Ekranda bağlı oyuncu sayısı görünür.
4. Ev sahibi **F8** ile odayı kapatır ve tek başına devam eder. Misafir **F8** ile kendi kaydına döner. Bağlantı kurulurken aynı tuş denemeyi iptal eder. Oda kapanırsa veya bağlantı 10 saniye boyunca kesilirse misafirler kendi oyunlarına döner.

### Ortak servis

Herkes aynı oyun sürümünü kullanmalı. Gün, kasa, dolap, stok ve şubeler ev sahibinin kaydında tutulur. Misafirlerin kişisel kayıtları ayrı kalır.

- **Ev sahibi** tezgâhın yerini ve gün geçişini yönetir. Menüyü açtığında servis durur.
- **Tüm oyuncular** kendi telefonundan veya dükkânın dışındaki terminalden simit siparişi verebilir, kuryeden koli alabilir, vitrini ve içecek dolabını doldurabilir.
- Diğer oyuncular elindeki maşayı ve kese kâğıdını görebilir.
- **İlk simidi alan oyuncu** keseyi hazırlar, varsa içeceği alır ve siparişi teslim eder. Teslimden önce ayrılırsa ürünler stokta kalır.
- **Ödemeyi başka bir oyuncu devralabilir.** Kasa veya POS yanında **E** ile işlemi üstlen. Ödemeyi alan oyuncu ayrılırsa kalan işlemi bir başkası tamamlayabilir.

## Duraklatma ve ayarlar

Yükseltmeleri denemek için **Esc → Admin Paneli** yolunu kullan. Her seçimde 500, 5.000 veya 50.000 TL ekleyebilirsin. Değişiklik hemen kaydedilir. Satış sayısı ve günlük kâr değişmez. Çevrim içi oyunda paneli yalnızca oda sahibi açabilir ve para ortak kasaya eklenir.

Esc ile menüyü açınca saat, şehir hareketleri, satışlar ve teslimatlar durur. **Devam et** veya tekrar Esc ile kaldığın yerden devam edebilirsin. **Kaydet ve çık** seçeneği önce onay ister. Vazgeçmek için Esc tuşuna bas.

**Ayarlar** bölümünde fareyle sürükleyerek veya sol ve sağ ok tuşlarıyla menü müziğini, oyun sesini ve fare hassasiyetini değiştir. Görüntü kalitesi için Düşük, Orta veya Yüksek seç. Tercihler otomatik olarak %LOCALAPPDATA%/HalicUE/Saved/HalicAyarlar.ini dosyasına kaydedilir.

300 TL ve boş vitrinle başlarsın. Dükkânın dışındaki sipariş terminaline yaklaş ve **E** ile 240 TL karşılığında 24 simit sipariş et. Kurye arabaya gelince yanına git ve **E** ile koliyi al. Vitrine yaklaş ve **E** tuşunu basılı tut. Elini tuştan çekince veya uzaklaşınca dizim durur. Kalan simitleri daha sonra dizebilirsin. Kolideki tüm simitleri yerleştirdiğinde servis başlar. Başlangıç fiyatıyla her simit kasaya 15 TL ekler. İlk partinin sonunda bahşiş ve yükseltme giderleri hariç bakiyen 420 TL olur.

Boş vitrin için dış terminalde **E** ile veya **P → Sipariş** ekranından sipariş verebilirsin. Her simit 10 TL tutar. Bütçenin ve vitrinin izin verdiği en büyük koli gönderilir. Teslim almak için telefonu kapat ve arabanın yanında **E** tuşuna bas. Vitrin başlangıçta 192 cm genişliğindedir. İlk yükseltme 120 TL karşılığında vitrini 240 cm’ye, ikinci yükseltme 240 TL karşılığında 288 cm’ye çıkarır. Her kademede arabanın iki yanı 24’er cm uzar ve teslim mesafesi 24 cm artar. Mevcut stok korunur. Yükseltmeden önce ödediğin koli aynı miktarda teslim edilir. Arabayı genişletmeden önce iki ucunda boş yer bırak. Boş vitrinde yeni sipariş için en az 240 TL ayrılır.

| Kademe | Vitrin kapasitesi | Tam koli |
| --- | ---: | ---: |
| Başlangıç | 24 simit | 240 TL |
| 1 | 36 simit | 360 TL |
| 2 | 48 simit | 480 TL |

Örneğin ikinci kademede 400 TL varsa 36 simitlik koli 360 TL olarak gösterilir. Bakiyen 240 TL altındaysa sipariş verilmez. Vitrine dizmeye ara verirsen kayıt, ödediğin koli miktarını ve kaç simit dizdiğini saklar.

## Toptancı ve yük scooter’ı

Belediye ve toptancı, caminin yanındaki binaların sahil yoluna bakan cephesinde. Kurye toptancıdan çıkıp teslimattan sonra oraya döner.

Tezgâhın yanında üç tekerlekli elektrikli bir yük scooter’ı var. Kurye siparişi yerine ürünleri kendin taşıyabilirsin.

1. Scooter’a yaklaş, **J** ile bin. **WASD** ile sür, fareyle yön ver. Soldaki yön ve mesafe göstergesini takip ederek turuncu tenteli **TOPTANCI** tezgâhına git.
2. Araçtan inmeden **I** ile ürünü, **O** ile paket boyunu seç. Simit için boş vitrin gerekir. Diğer ürünleri önce telefondan aç. Kurye görevdeyken veya önceki teslimat sürerken yeni yük alamazsın.
3. Fiyatı ve tasarrufu kontrol et. **U** ile satın al. Tutar ortak kasadan hemen düşer. Bir seferde tek ürün çeşidi taşınır.
4. Simit arabasına dönüp **U** ile boşalt. Simitleri vitrinde **E** basılı tutarak diz. Diğer ürünler doğrudan rafa veya dolaba geçer.
5. **J** ile aracı park edebilirsin. Park yeri ve yük kaydedilir. Online oyunda herkes aynı aracı sırayla kullanır. Sürücü ayrılırsa başkası koliyi teslim edebilir.

| Paket | İndirim | Örnek toplam |
| --- | --- | --- |
| 6 ek ürün | %10 | 6 poğaça 65 TL |
| 12 ek ürün | %15 | 12 ayran 82 TL |
| 24, 36 veya 48 simit | %20 | 192, 288 veya 384 TL |

Fiyat tam TL’ye yuvarlanır. Simit paketleri vitrin kapasitesiyle açılır. İndirimli alış maliyeti ürün satıldıkça günlük kâr hesabına yansır.

## Seviye puanları ve ürünler

Her 500 TL tamamlanmış satış için 1 puan kazanırsın. Bahşişler hariç tutulur. Harcamalar ve gün değişimi ilerlemeyi düşürmez. Eski kayıtlarda geçerli günün simit satışları hesaba katılır.

**P → Geliştirme** ekranında 1 seviye puanıyla bir ürün aç. **P → Sipariş** üzerinden altılı paket sipariş et. Kurye geldiğinde **E** ile koliyi al. Poğaça üst rafa yerleşir. Her ek üründen en fazla 12 adet saklayabilirsin.

| Ürün | 6 adet alış | Başlangıç satış fiyatı |
| --- | ---: | ---: |
| Poğaça | 72 TL | 20 TL |
| Ayran | 48 TL | 15 TL |
| Su | 24 TL | 10 TL |
| Meyve suyu | 72 TL | 20 TL |
| Kola | 90 TL | 25 TL |

### İçecek dolabı

| Kapalı | Açık |
| --- | --- |
| ![Arabanın altındaki sürgülü kapak](docs/Dolap-Kapali.png) | ![Üst rafta meyve suyu ve kola, alt rafta ayran ve su](docs/Dolap-Acik.png) |

1. Arabanın servis tarafında aşağı bak. **E** ile kapağı aç.
2. Her **F** basışında koliden bir içeceği rafa yerleştir. Yeni bir içecek kolisi sipariş etmeden önce elindekini bitir.
3. Müşteri içecek isterse önce simitleri paketle. Açık dolaba bakıp **F** ile istenen içeceği al. **R** ile kese ve içeceği birlikte teslim et. Poğaça keseyle birlikte verilir.
4. **E** ile kapağı kapat. Kapak konumu ve kolide kalan içecek sayısı kaydedilir.

## Meydan dükkânı

Eski pastanenin **SATILIK** tabelasını bul. Kapıda **E** veya içeride orta koridorda **M** ile yönetimi aç. Ev sahibi 1.200 TL karşılığında dükkânı satın alabilir. **Dükkân adını değiştir** seçeneğinden ekran klavyesiyle en fazla 16 karakter yazıp **Tabelaya uygula** düğmesine bas. İsim, dükkân ve eşyalar ortak kayıtta kalır. **P** ile ekranı kapat.

Dükkânda gelir elde etmek için masalara servis yap. İki masa, sandalye takımı ve en az bir makine gerekir. Tezgâhta **B** ile mesaiyi başlat. Müşteriler dükkâna yürüyüp temiz ve boş masalara oturur. Yalnızca mevcut makinelerden sipariş verirler.

1. Masaya yaklaş ve **E** ile siparişi al. M1 ve M2 hangi masaya servis yapacağını gösterir.
2. İlgili makinede **E** ile çay doldur (2 saniye) veya tost pişir (5 saniye).
3. Hazır ürünü **E** ile al. İlgili masaya dön ve **E** ile servis et. Çay 10 TL, tost 25 TL tutar. Gelir ve malzeme gideri ödeme tamamlandığında kaydedilir.
4. Müşteri yiyip içtikten sonra dükkân kasasına gelir. Önceki müşteri ödeme yapıyorsa masasında bekler. Tezgâhın ortasına yaklaş ve **E** ile ödemeyi al.
   - **Nakit** için banknotlara tıkla veya **1–5** ile para üstünü seç. **Enter** ile onayla, sonra **R** ile müşteriye ver.
   - **Kart** için POS'a satış tutarını gir ve **Enter** ile onayla. Müşteri kartını okuttuğunda ödeme tamamlanır.
   - **Backspace** ile seçimi düzelt. **E** ile işlemi bırakabilirsin. Başka bir oyuncu kasayı devralabilir.
5. Müşteri masadan kalkınca **E** ile boş çay bardağını veya tost tabağını topla. **C** tuşunu yaklaşık 1,65 saniye basılı tutarak kırıntıları bezle sil. Tuşu bırakırsan veya uzaklaşırsan silmeye baştan başlarsın. Bir oyuncu kasayla ilgilenirken diğeri masayı temizleyebilir.
6. Günü kapatmadan önce servis ettiğin tüm yemeklerin hesabını al. Simit arabasının kasası ve dükkân kasası aynı anda kullanılabilir.

Aynı anda bir ürün taşıyabilirsin. Dükkândan çıkarsan ürün makineye döner. Ortak oyunda herkes sipariş alabilir, hazırlayabilir ve teslim edebilir. Ev sahibi orta koridorda **M** ile yönetimi açabilir. Yarım kalan siparişler kaydedilir. Kirli masalar kayıt yüklediğinde ve ertesi gün de kirli kalır. Masayı silmeden yeni müşteri oturmaz.

| Eşya | Fiyat | Etki |
|---|---:|---|
| İki masa ve dört sandalye | 120 ve 100 TL | İkisi birlikte masa servisini açar |
| Bitkiler ve tablolar | 150 TL | Masaların yeniden dolma süresini 19 saniyeden 10 saniyeye indirir |
| Çay makinesi | 240 TL | Sipariş başına 7 TL ek kazanç |
| Tost makinesi | 350 TL | Sipariş başına 13 TL ek kazanç |
| Teras 1 | 750 TL | İki masa ve dört sandalye ekler. Toplam dört masa olur. |
| Teras 2 | 1.250 TL | Terası meydana doğru uzatır. Toplam altı masa olur. |

Ev sahibi, iç mekân için masa ve sandalye aldıktan sonra girişte **M** ile yönetimi açıp terasları sırayla satın alabilir. Her bölümde tente, korkuluk ve lamba bulunur. M3–M6 masalarına iç mekândaki makinelerden servis yapılır. Hesaplar içerideki ortak kasada sırayla ödenir. Eski kayıtlar iki masayla açılır. Birlikte oynamak için herkes v0.45.0 sürümüne geçmeli.

## Şubeler ve üretim

**P → İşletme → Şubeler, maaşlar ve fırın** ekranından bir araba satın al, çalışan işe al ve şubeni seç. İskele, Meydan ve Sahil tezgâhlarının her biri için bir araba ve bir çalışan gerekir. Açılan şubeler mesai boyunca otomatik satış yapar.

| Kalem | Tek seferlik ödeme | Günlük gider |
| --- | ---: | ---: |
| Ana tezgâh | — | 15 TL kira + 5 TL elektrik |
| Ek simit arabası | 240 TL | — |
| Çalışan başına | — | 35 TL maaş |
| Açık şube başına | — | 10 TL kira + 5 TL elektrik |
| Üretim fırını | 600 TL | 20 TL kira + 10 TL elektrik |

Maaşları gün içinde ödeyebilirsin. Gün sonunda kira, elektrik ve kalan maaşlar kasadan düşer. Kasadaki para yetmezse borç ertesi güne devreder.

**Kendi simidini üretmek için** üretim fırınını aç, vitrini boşalt ve teslimatın tamamlanmasını bekle. **24 simit üret** seçeneğiyle 144 TL karşılığında bir koli hazırla. Vitrinde **E** tuşunu basılı tutarak simitleri diz. Fırın açıldığında şubelerin simit maliyeti de adet başına 10 TL’den 6 TL’ye düşer.

## Telefon uygulamaları

**P** ile telefonu aç. Sipariş ve Geliştirme yanında altı uygulama daha bulunur. Ortak oyunda misafirler de **P** ile telefonlarını kullanabilir. Siparişler, banka, fiyatlar, görevler, ürün ve şube işlemleri ortak işletmeyi etkiler. Tüm oyuncular aynı sürümü kullanmalı.

- **Banka** ile kasa ve banka arasında 50 TL aktar. Grafik bugünü ve kaydedilen son altı günü net kâr olarak gösterir. Banka transferleri gelir veya gider sayılmaz.
- **Yorumlar** son beş müşteri yorumunu ve genel yıldız ortalamasını gösterir. Servis süresi ve beklerken ayrılan müşteriler puanı etkiler.
- **Hava durumu** oyun içi sıcaklığı ve günün dört tahminini gösterir. Bulutluluk meydandaki ışığı değiştirir.
- **Görevler** ekranında 8 simit sat, 5 müşteriye hizmet ver ve 15 TL bahşiş kazan. Tamamlanan her görevden gün bitmeden bir kez 1 seviye puanı alabilirsin.
- **Fiyatlar** ile açılmış ürünlerin fiyatını 5 TL adımlarla değiştir. Simit 15–20 TL, su 5–35 TL ve diğer ek ürünler 10–35 TL aralığındadır. Bekleyen müşterinin hesabı değişmez.
- **İşletme** ekranında satışları, bahşişleri, giderleri, günlük net kârı ve ana tezgâhtaki ürün adetlerini incele. Şube satışlarını görmek için **Şubeler, maaşlar ve fırın** bölümünü aç.

## Vapur yolcuları

Altı iskelede her yanaşmada inecek ve binecek yolcu sayıları ayrı ayrı 0–8 arasında rastgele seçilir. İskelede bekleyenler, son yolcu indikten sonra sırayla vapura biner. Bazı seferlerde yalnızca iniş veya yalnızca biniş olabilir. Meydan iskelesinden inen bir yolcu, mesai açıksa ve tezgâhta stok varsa simit almaya gelebilir.

## Meydanda günlük hayat

İskele çevresinde balıkçılar ve fotoğraf çeken turistler, meydanda saz çalan bir müzisyen var. Kestane, mısır, dondurma ve balık ekmek tezgâhları dekor amaçlıdır. Akşam çarşıda bazı dükkânlar kepenk indirir. Baharatçı, kahveci ve lokumcu ışıklı tabelalarıyla açık kalır.

Oyun takvimi 60 günde bir tekrarlanır. İlk beş gün Ramazan'dır. İftar yoğunluğu 17.00'de başlar, 18.21'de biter. Bu sırada satışlar arasındaki hedef bekleme 1–4 saniyeye iner. Müşterinin yürümesi ayrıca zaman alır. Gerçek dünyadaki takvim ve namaz vakitleri kullanılmaz.

Oyun saatiyle 12.30, 15.30 ve 18.00'de ezan duyulur. Saz ezan sırasında susar. İki ses de oyun sesi ayarına ve mesafeye bağlıdır. Ezan kaynağı [Aishatu98, Adhan.ogg](https://commons.wikimedia.org/wiki/File:Adhan.ogg) (CC0), oyun için mono 16 kHz biçimine dönüştürüldü ve yankı eklendi. Saz melodisi oyun için üretildi.

## Görsel ayrıntılar

Meydanın taşları, cepheler, ağaç kabukları, yapraklar, ten ve kumaş için yüzey dokusu, pürüzlülük ve normal ayrıntıları kullanılır. Meydanda ve sahil boyunca iki farklı ağaç modeli, kıyıda kaya grupları ve çarşı vitrinlerinin yanında toprak saksılar kullanılır. Ağaçların çarpışma alanları haritadaki konumlarını korur.

Çevre modelleri [Poly Haven](https://polyhaven.com/license) üzerinden CC0 kapsamında alındı. Oyunda 2K dokular ve sadeleştirilmiş geometri kullanılıyor.

- [Tree Small 02](https://polyhaven.com/a/tree_small_02) ve [Jacaranda Tree](https://polyhaven.com/a/jacaranda_tree) — Rico Cilliers, Jacaranda için Rob Tuytel katkısıyla
- [Coast Rocks 02](https://polyhaven.com/a/coast_rocks_02) — Rob Tuytel ve Rico Cilliers
- [Planter Pot Clay](https://polyhaven.com/a/planter_pot_clay) — Amal Kumar

Güncelleme yaparken ZIP içindeki Windows klasörünün tamamını çıkar. Kaynaktan derlerken içerik paketlerini de yeniden oluştur. Eski paketlerde yeni malzeme ve ağaç verileri bulunmaz.

## Eminönü meydanı ve çarşı

İskeleye giderken taş zemindeki sekiz köşeli motifleri, meydanın ağaçlı tarafındaki balık ekmek büfesini ve tepedeki Yeni Cami’den esinlenen silüeti görebilirsin. Toptancıdan sahil yolu boyunca ilerleyince baharatçı, kahveci, lokumcu, sahaf, kumaşçı ve bakırcı vitrinleri sıralanır. Bu vitrinler ve büfe dekor amaçlıdır. Satın alınabilir dükkân, toptancı ve belediye mevcut konumlarında çalışır. Harita Eminönü’nün oyun için yorumlanmış hâlidir.

## Kıyı ve müşteri yolları

Simit arabasının bulunduğu iskeleden karşıya baktığında Galata Kulesi’ni, iki vapur hattı arasındaki adacıkta Kız Kulesi’ni görebilirsin. Kulelerin konumları oyun haritasına göre uyarlandı.

Meydan müşterileri yürürken tezgâhı, yan sehpayı, binaları ve açık şubeleri dolaşır. Tezgâhı hareket ettirdiğinde veya genişlettiğinde yaklaşma yollarını yeniden hesaplarlar.

## Haliç'te gün batımı

Sabah saatlerinde kıyıda pus görülür. Oyunda saat 17.21 ile 18.09 arasında sokak lambaları kademeli olarak yanar. Vitrin ışığı gün batımında güçlenir. Simitler satıldıkça vitrindeki buhar azalır. Vapurlar dalgaların üzerinde hızlarına ve dönüşlerine göre köpüklü izler bırakır.

## Tezgâh animasyonları ve sesler

- Yürürken maşa ve kese kâğıdı adımlarına eşlik eder. Müşteriler masada çaylarını veya tostlarını kaldırırken tabak masada kalır.

- Tezgâhta **V** ile müşteriyi karşıla. Ödeme sırasında aynı tuşla afiyet dile. Müşteriler siparişlerini, ek ürünü ve ödeme biçimini seslendirir. Tezgâhtaki 12 müşteri modeli ve dükkândaki iki müşteri modeli farklı ses profilleri kullanır. Dükkânda sipariş alırken, kasada ve ödeme sonrasında müşterileri duyabilirsin. Türkçe replikler Windows Tolga sesiyle üretildi. Karakterlere göre tını, perde ve konuşma hızı ayarlandı. Sesler çevrim dışı çalışır. Konuşan müşterinin ağzı sesin şiddetine ve frekans içeriğine göre hareket eder. Sessiz aralarda ve oyun sesini kapattığında ağız hareketi durur.
- Kapalı ön camdaki izleri silmek için tezgâha yaklaş ve **C** tuşunu basılı tut. Satışlarla yeni izler oluşur. Temizlik oyuncuya özel görsel bir etkileşimdir, kazancı etkilemez.
- Koliyi aldıktan sonra vitrinde **E** tuşunu basılı tut. Simitler elden rafa tek tek taşınır. Aşağı bakınca önlüğünü, pantolonunu ve adımlarını görebilirsin.
- Kasa ekranında seçtiğin banknotlar para üstüne doğru hareket eder. Kasa açılışı, para sayma, kese hışırtısı, POS onayı, temizlik, raf ve konuşma sesleri ayarlardaki oyun sesi düzeyini kullanır.

## Etkileşim ipuçları

Tezgâha veya etkileşimli bir nesneye yaklaştığında hafif altın renkli bir çerçeve ve kullanabileceğin tuş görünür. İpucu siparişin aşamasına göre değişir. Örneğin nakit ödemede önce banknotun, ardından kasanın üzerinde **E** belirir. Uzaklaşınca veya menü açınca ipuçları kaybolur.

## Hızlı servis

1. Vitrine yaklaş ve **E** ile yukarı kaydır. Aynı tuşla kapatabilirsin. Camın konumu kaydedilir.
2. Yan masadaki maşaya ve keseye sırayla bakıp **E** tuşuna bas. Masanın yakınında **1** ile sağ eline maşa, **2** ile sol eline kese alabilirsin. Aynı tuşlarla geri bırakabilirsin.
3. Müşterinin başının üstünde istediği adet (1, 2 veya 3), ödeme yöntemi, fiyat ve kese sayacı görünür. Açık vitrinin yanında **F** ile bir simit al ve **sol tık** ile keseye koy. İstenen adede ulaşana kadar aynı keseyle tekrarla. Müşteri stoktan fazlasını istemez.
4. Sayaç dolunca siparişteki içeceği açık dolaptan **F** ile al. İçecek yoksa bu adımı atla.
5. Müşteriye yaklaş ve **R** ile teslim et. Eksik kese teslim edilemez. Başlangıçta her simit 15 TL getirir, süreye bağlı bahşiş sipariş başına bir kez eklenir. Bahşiş kese tesliminde sabitlenir. Ödeme sırasında müşteri beklerken sabır süresi işlemez.

### Kartla ödeme

Müşteri kartla ödeyecekse kasanın yanındaki POS cihazına yaklaşıp **E** tuşuna bas. Satış tutarını TL cinsinden klavyeyle veya cihazın ekranına tıklayarak gir. **Backspace** son rakamı siler. **Enter** veya **Onayla** ile tutarı kontrol et. Yanlış tutarda ücret alınmaz. Doğruysa müşteri kartını temassız okutur, satış ve bahşiş kasaya eklenir. Ödeme yöntemi ve girilen tutar kaydedilir.

### Nakit ödeme

1. Müşterinin uzattığı banknotu **E** ile al. Kese masasının karşısındaki sağ üst kasaya yaklaş ve **E** ile çekmeceyi aç.
2. Alınan nakitten satış tutarını çıkar. Ekrandaki banknotlara tıkla veya **1–5** ile sırasıyla 5, 10, 20, 50 ve 100 TL ekle. **Backspace** seçimi sıfırlar. **Enter** tutarı kontrol eder. Yanlışsa tekrar sayabilirsin.
3. Müşteriye yaklaş ve **R** ile para üstünü ver. Satış ve bahşiş kasaya bir kez eklenir. Ödeme sırasında oyunu kapatırsan müşteri, banknot ve seçtiğin tutar korunur. Sonraki müşteri için maşa ve yeni bir kese al.

Sıranın başına gelen müşteri **20 saniye** bekler. Gösterge yeşilden sarıya, sonra kırmızıya döner. Teslim anındaki bahşiş ilk 4 saniyede **5 TL** olur ve her 4 saniyede 1 TL azalır. Süre dolarsa müşteri ayrılır, simit stokta kalır ve sıradaki müşterinin kendi süresi başlar.

Keseyi teslim etmeden arabadan uzaklaşırsan veya müşteri giderse hazırlık iptal olur. Ödeme tamamlandığında simit ve varsa ek ürün stoktan düşer. Kayıt yüklenince müşteri aynı adedi ister ve kalan süresi korunur. Yarım kalan hazırlık kayıt yüklenince veya gün değişince iptal olur. Kazandığın bahşiş kasada kalır ve o günün kârına eklenir.

## Gün döngüsü ve kayıt

![Gün sonu raporu](docs/Gun-Sonu.png)

Hazırlık sırasında saat 07.00’de bekler. Tezgâhta **B** ile mesaiyi başlat. 10 dakikalık aktif oyun süresinin ardından saat 19.00’da durur. Son müşteriyi tamamla ve tezgâhta tekrar **B** ile raporu aç. Çevrim içi oyunda mesaiyi ev sahibi yönetir. Müşteriler arasında 15–30 saniyelik beklemeden sonra ilk uygun yaya alışveriş yapar. Güneş gün boyunca yön ve renk değiştirir. Akşam satışlar durur. Raporda satılan adet, ciro, satılan ürünlerin maliyeti, günlük kâr, kasa ve kalan stok görünür. Simidin başlangıç satış fiyatı 15 TL’dir. Koli ücreti siparişte kasadan düşer. Günlük net kâr hesaplanırken satış ve bahşiş toplamından satılan ürünlerin maliyeti, yatırımlar, vitrin yükseltmeleri, kira, elektrik ve maaşlar çıkarılır.

Enter ile ertesi sabah arabaya dönersin. Günlük satış sayacı sıfırlanır. Kasa, stok, vitrin kademesi ve ödenmiş siparişler korunur. Gün sonu ekranından çıkarsan tekrar açtığında aynı rapora dönersin.

Windows sürümü ilerlemeyi otomatik olarak %LOCALAPPDATA%\HalicUE\Saved\SaveGames klasöründeki Halic-0.sav ve Halic-1.sav dosyalarına dönüşümlü kaydeder. Yedek alırken oyun kapalıyken iki dosyayı birlikte kopyala. Son kayıt okunamazsa oyun bir önceki sağlam kaydı yükler. Bu dosyalar GitHub’a gönderilmez. Tarayıcı sürümünün kayıtları ayrıdır.

## Kaynaktan derleme

Unreal Engine 5.8, uyumlu MSVC C++ derleyicisi ve Windows SDK gerekir. HalicUE.uproject dosyasından Visual Studio proje dosyalarını oluştur. Development Editor ve Win64 hedefleriyle derleyip projeyi aç. Başlangıç haritası /Game/Halic/SimitMeydani.

- Oyun mantığı ve arayüz — Source/HalicUE/HalicUE.cpp
- Işık, atmosfer ve deniz — Source/HalicUE/Morning.inl ve Waterfront.inl
- Gün, kayıt ve rapor ekranı — Source/HalicUE/Day.inl ve DayUI.inl
- Kurye animasyonu — Source/HalicUE/Delivery.inl
- Harita ve hareketler — Content/Halic

Windows için Shipping yapılandırmasını seçip projeyi paketle. Paketlenmiş oyunu -HalicKontrol parametresiyle çalıştırmak sipariş, teslimat ve ilk satış kontrolünü başlatır. Sonuç %LOCALAPPDATA%/HalicUE/Saved/HalicKontrol.txt dosyasına yazılır.

![Simit arabası](docs/Halic-Isik.png)

Unreal Engine ve projeyle gelen Epic Games şablon varlıkları kendi lisans koşullarına tabidir.
