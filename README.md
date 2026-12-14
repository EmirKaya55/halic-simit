# Haliç Simit

Haliç kıyısında geçen, birinci şahıs kameralı simitçilik oyunu. Pastaneden sipariş ver, kuryeden kolileri al ve meydandaki müşterilere simit sat.

![Haliç meydanı](docs/Halic-Meydan.png)

Meydanda kediler ve köpekler dolaşır, güvercinler yem arar. Martılar kıyı boyunca süzülür. Hayvanlar şehir animasyonuyla birlikte hareket eder ve oyuncunun yolunu kapatmaz.

## Şubeler ve üretim

**P → İşletme → Şubeler, maaşlar ve pastane** üzerinden araba satın al, çalışan işe al ve İskele, Meydan ya da Sahil tezgâhını aç. Her şube için bir araba ve bir çalışan gerekir. Şubeler mesai boyunca satış yapar. Kira, elektrik ve ödenmemiş maaşlar gün sonunda kasadan düşer. Yetersiz bakiye borç olarak devreder.

Pastaneyi açtıktan sonra vitrin boşken 144 TL karşılığında 24 simit üretip vitrinde **E** ile diz.

## Windows'ta oyna

[Releases](../../releases) bölümünden Windows x64 ZIP dosyasını indir. Arşivin tamamını çıkar ve HalicSimit klasöründeki **HalicUE.exe** dosyasını çalıştır. Engine ve HalicUE klasörlerini uygulamayla birlikte tut. Oynamak için Unreal Editor gerekmez.

Açılışta ana menü gelir. **Devam Et** son sağlam kaydın gününü, saatini ve bakiyeni gösterir. Kayıt yoksa **Yeni Oyun** seçilidir. Mevcut kaydın üzerine yazmadan önce onay istenir. **Ayarlar** ve **Çıkış** ana menüden de kullanılabilir.

**Online** menüsünden dört kişilik Steam lobisi kurup oyunda **F7** ile arkadaşını davet et. Misafir Steam davetini kabul ettikten sonra **Steam davetine katıl** seçeneğini kullanır. Yerel ağda **Yerel oda oluştur** davet kodunu panoya kopyalar. Arkadaşın kodu kopyalayıp **Kodla katıl** seçeneğini kullanabilir. Ev sahibinin kaydı kullanılır.

| Tuş | İşlev |
| --- | --- |
| WASD ve fare | Yürü ve etrafa bak |
| Space | Zıpla |
| E | Pastanede sipariş ver veya arabanın yanında teslim al |
| P | Telefonu aç veya kapat |
| Sol tık | Sağ alttaki telefonda Sipariş veya Geliştirme uygulamasını aç. İşlem düğmesine tıkla. Alt çubuktan geri dön veya kapat. |
| G | Arabanın önüne veya arkasına yaklaşarak tut. WASD ile it, tekrar G ile bırak. |
| F / R | Arabada müşteri için simit hazırla / teslim et |
| B | Tezgâhta mesaiyi başlat veya 19.00’da günü kapat |
| Enter | Gün sonu ekranından ertesi sabaha geç |
| Esc | Duraklat, alt menüden geri dön veya oyuna devam et |
| Yön tuşları ve Enter | Menüde gezin, ayarları değiştir ve seçimi onayla |

## Arkadaşlarla oyna (2–4 kişi)

### Steam test lobisi

1. Herkes kendi Steam hesabına giriş yapsın. Steam oyun içi arayüzünü etkinleştirin ve aynı sürümün **HalicUE.exe** dosyasını iki bilgisayarda da açın. Bu test sürümü App ID 480 kullandığından Steam'de Spacewar görünebilir. Daveti oyun açıkken kabul edin.
2. Ev sahibi meydanda **F6** ile dört kişilik arkadaş lobisi oluştursun. Hazır mesajından sonra **F7** ile Steam arkadaş listesini açıp davet göndersin.
   - **F5** doğrudan oyun içindeki Steam arkadaş seçicisini açar. Sol ve sağ oklarla çevrimiçi arkadaşını seçip **Enter** ile davet gönder. **F5** listeyi kapatır. Steam arayüzü devre dışıysa **F7** de bu listeyi açar.
3. Misafir başka bir odada değilken daveti Steam üzerinden kabul etsin. Bağlantı kurulunca oyuncu sayısı güncellenir. **F8** ile ayrılabilirsiniz. Ev sahibi ayrılırsa oturum sona erer.
4. İlk denemede oyuncu sayısının iki ekranda da 2/4 olduğunu, hareketleri ve bir satıştan sonra kasa ile stoğun eşleştiğini kontrol edin.

Steam oturumu Steam Networking Messages kullanır. Yerel ağ kodu veya Tailscale gerekmez. Kaynaktan derlerken Unreal Engine 5.8 Steamworks SDK'sını kullanın ve steam_api64.dll dosyasını Shipping EXE'sinin yanına koyun. App ID 480 yalnızca geliştirme testi içindir.

### Yerel ağ seçeneği

Herkes aynı Windows sürümünü açsın. Aynı yerel ağa bağlanın veya farklı evlerden oynarken Tailscale gibi ortak bir özel IPv4 ağı kullanın. Steam hesabı gerekmez. Oda UDP 27841 kullanır. Daveti yalnızca güvendiğin kişilerle paylaş. Yerel ağdaki oyun paketleri şifrelenmez.

1. Meydandayken **F10** ile oda aç. Panoya kopyalanan HALIC20 kodunu arkadaşlarına özel mesajla gönder.
2. Birden çok ağ varsa **F9** sonraki adresle yeni bir kod kopyalar. Ortak ağdaki adresi kullan. **F10** aynı daveti tekrar kopyalar.
3. Arkadaşların davet metnini kopyalayıp kendi oyunlarında **F11** tuşuna bassın. Ekranda bağlı oyuncu sayısı görünür.
4. Ev sahibi **F8** ile odayı kapatır ve tek başına devam eder. Misafir **F8** ile kendi kaydına döner. Bağlantı kurulurken aynı tuş denemeyi iptal eder. Oda kapanırsa veya bağlantı 10 saniye boyunca kesilirse misafirler kendi oyunlarına döner.

Ortak gün, kasa, stok ve yükseltmeler ev sahibinin kaydında kalır. Misafirin kendi kaydı ayrıdır. Telefon, ürün siparişleri, tezgâh taşıma, yükseltmeler ve ertesi güne geçme ev sahibindedir. Ev sahibi menüyü açınca servis durur.

Misafirler pastane tezgâhında **E** ile simit siparişi verebilir. Kuryede **E** ile teslim alıp vitrinde **E** tuşunu basılı tutarak simitleri diz. Tezgâhta **E** camı açıp kapatır. Misafir de ev sahibi gibi tezgâhın yanında **1** ile maşayı, **2** ile keseyi alır. Nesneye bakıp **E** de kullanabilirsin. İkisi de elinde olmadan **F** ile simit alamazsın. İlk simidi alan oyuncu paketi hazırlar ve **R** ile teslim eder. Ödemeyi aynı oyuncu veya başka biri alabilir. Kasa ya da POS’a yaklaşıp **E** ile işlemi üstlen. Nakit ödemede müşteriden **E** ile parayı alıp kasayı açmak da mümkün. İşlemi başlatan kişi tutarı onaylar ve nakitte **R** ile para üstünü verir. Diğer oyuncuların eline ürün veya para geçmez. Servis yapan misafir ayrılırsa teslim edilmemiş simitler vitrinde kalır, ödemeyi alan misafir ayrılırsa tamamlanmamış ödeme diğer oyunculara açılır. Tüm oyuncular aynı sürümü kullanmalı. **F** ile al, **sol tık** ile paketle ve adet tamamlanınca **R** ile ver. Nakit için **E** ile parayı al. Kasa yanında üst sıra rakamlarıyla para üstünü veya POS tutarını yazıp **Enter** ile onayla. **Backspace** son rakamı siler. Nakit para üstünü **R** ile ver.

## Duraklatma ve ayarlar

Esc ile menüyü açınca saat, şehir hareketleri, satışlar ve teslimatlar durur. **Devam et** veya tekrar Esc ile kaldığın yerden devam edebilirsin. **Kaydet ve çık** seçeneği önce onay ister. Vazgeçmek için Esc tuşuna bas.

**Ayarlar** bölümünde fareyle sürükleyerek veya sol ve sağ ok tuşlarıyla menü müziğini, oyun sesini ve fare hassasiyetini değiştir. Görüntü kalitesi için Düşük, Orta veya Yüksek seç. Tercihler otomatik olarak %LOCALAPPDATA%/HalicUE/Saved/HalicAyarlar.ini dosyasına kaydedilir.

300 TL ve boş vitrinle başlarsın. Pastanedeki çalışana yaklaş ve **E** ile 240 TL karşılığında 24 simit sipariş et. Kurye arabaya gelince yanına git ve **E** ile koliyi al. Vitrine yaklaş ve **E** tuşunu basılı tut. Elini tuştan çekince veya uzaklaşınca dizim durur. Kalan simitleri daha sonra dizebilirsin. Kolideki tüm simitleri yerleştirdiğinde servis başlar. Başlangıç fiyatıyla her simit kasaya 15 TL ekler. İlk partinin sonunda bahşiş ve yükseltme giderleri hariç bakiyen 420 TL olur.

Boş vitrin için pastanede **E** ile veya telefondan sipariş verebilirsin. Her simit 10 TL tutar. İki kanalda da bütçenin ve vitrinin izin verdiği en büyük koli gösterilir. Teslim almak için telefonu kapat ve arabanın yanında **E** tuşuna bas. Vitrin başlangıçta 192 cm genişliğindedir. İlk yükseltme 120 TL karşılığında vitrini 240 cm’ye, ikinci yükseltme 240 TL karşılığında 288 cm’ye çıkarır. Her kademede arabanın iki yanı 24’er cm uzar ve teslim mesafesi 24 cm artar. Mevcut stok korunur. Yükseltmeden önce ödediğin koli aynı miktarda teslim edilir. Arabayı genişletmeden önce iki ucunda boş yer bırak. Boş vitrinde yeni sipariş için en az 240 TL ayrılır.

| Kademe | Vitrin kapasitesi | Tam koli |
| --- | ---: | ---: |
| Başlangıç | 24 simit | 240 TL |
| 1 | 36 simit | 360 TL |
| 2 | 48 simit | 480 TL |

Örneğin ikinci kademede 400 TL varsa 36 simitlik koli 360 TL olarak gösterilir. Bakiyen 240 TL altındaysa sipariş verilmez. Vitrine dizmeye ara verirsen kayıt, ödediğin koli miktarını ve kaç simit dizdiğini saklar.

## Seviye puanları ve ürünler

Her 500 TL tamamlanmış satış için 1 puan kazanırsın. Bahşişler hariç tutulur. Harcamalar ve gün değişimi ilerlemeyi düşürmez. Eski kayıtlarda geçerli günün simit satışları hesaba katılır.

**P → Geliştirme** ekranından istediğin ürünü seçip 1 puanla aç. **P → Sipariş** ekranında açık bir ürün seçip altılı paket sipariş et. Kuryenin yanındayken **E** ile koliyi al. Poğaça üst rafa yerleşir. Ayran, su, meyve suyu ve kola için arabanın alt dolabına bak. **E** ile sürgülü kapağı aç veya kapat. Kapak açıkken her **F** basışında koliden bir içecek yerleştir. Kalan koli kaydedilir. Her ürün için raf kapasitesi 12 adettir.

| Ürün | 6 adet alış | Tek satış |
| --- | ---: | ---: |
| Poğaça | 72 TL | 20 TL |
| Ayran | 48 TL | 15 TL |
| Su | 24 TL | 10 TL |
| Meyve suyu | 72 TL | 20 TL |
| Kola | 90 TL | 25 TL |

Bazı müşteriler simit yanında stoktaki bir üründen bir adet ister. Simitleri paketledikten sonra içecek istenmişse açık dolaba bakıp **F** ile istenen içeceği al. **R** ile müşteriye keseyi ve içeceği birlikte ver. Poğaça keseyle birlikte verilir. Kasa ve POS toplamı ek ürünü içerir.

## Telefon uygulamaları

**P** ile telefonu aç. Sipariş ve Geliştirme yanında altı uygulama daha bulunur. Ortak oyunda telefonu ev sahibi yönetir. Tüm oyuncular aynı sürümü kullanmalı.

- **Banka** ile kasa ve banka arasında 50 TL aktar. Grafik bugünü ve kaydedilen son altı günü net kâr olarak gösterir. Banka transferleri gelir veya gider sayılmaz.
- **Yorumlar** son beş müşteri yorumunu ve genel yıldız ortalamasını gösterir. Servis süresi ve beklerken ayrılan müşteriler puanı etkiler.
- **Hava durumu** oyun içi sıcaklığı ve günün dört tahminini gösterir. Bulutluluk meydandaki ışığı değiştirir.
- **Görevler** ekranında 8 simit sat, 5 müşteriye hizmet ver ve 15 TL bahşiş kazan. Tamamlanan her görevden gün bitmeden bir kez 1 seviye puanı alabilirsin.
- **Fiyatlar** ile açılmış ürünlerin fiyatını 5 TL adımlarla değiştir. Simit 15–20 TL, su 5–35 TL ve diğer ek ürünler 10–35 TL aralığındadır. Bekleyen müşterinin hesabı değişmez.
- **İşletme** günlük tahsilat, alım ve yükseltme harcamaları, net kâr, stok ve satış adetlerini gösterir. Kârda yalnızca satılan ürünlerin maliyeti düşülür. Eski kayıtlarda alım takibi güncellemeden itibaren başlar.

## Tezgâh animasyonları ve sesler

- Tezgâhta **V** ile müşteriyi karşıla. Ödeme sırasında aynı tuşla afiyet dile. Müşteriler siparişlerini, ek ürünü ve ödeme biçimini seslendirir. Replikler Windows Türkçe Tolga sesiyle üretildi.
- Kapalı ön camdaki izleri silmek için tezgâha yaklaş ve **C** tuşunu basılı tut. Satışlarla yeni izler oluşur. Temizlik oyuncuya özel görsel bir etkileşimdir, kazancı etkilemez.
- Koliyi aldıktan sonra vitrinde **E** tuşunu basılı tut. Simitler elden rafa tek tek taşınır. Aşağı bakınca önlüğünü, pantolonunu ve adımlarını görebilirsin.
- Kasa ekranında seçtiğin banknotlar para üstüne doğru hareket eder. Kasa açılışı, para sayma, kese hışırtısı, POS onayı, temizlik, raf ve konuşma sesleri ayarlardaki oyun sesi düzeyini kullanır.

## Etkileşim ipuçları

Tezgâha veya etkileşimli bir nesneye yaklaştığında hafif altın renkli bir çerçeve ve kullanabileceğin tuş görünür. İpucu siparişin aşamasına göre değişir. Örneğin nakit ödemede önce banknotun, ardından kasanın üzerinde **E** belirir. Uzaklaşınca veya menü açınca ipuçları kaybolur.

## Hızlı servis

1. Vitrine yaklaş ve **E** ile yukarı kaydır. Aynı tuşla kapatabilirsin. Camın konumu kaydedilir.
2. Yan masadaki maşaya ve keseye sırayla bakıp **E** tuşuna bas. Masanın yakınında **1** ile sağ eline maşa, **2** ile sol eline kese alabilirsin. Aynı tuşlarla geri bırakabilirsin.
3. Müşterinin başının üstünde istediği adet (1, 2 veya 3), ödeme yöntemi, fiyat ve kese sayacı görünür. Açık vitrinin yanında **F** ile bir simit al ve **sol tık** ile keseye koy. İstenen adede ulaşana kadar aynı keseyle tekrarla. Müşteri stoktan fazlasını istemez.
4. Sayaç dolunca müşteriye yaklaş ve **R** ile teslim et. Eksik kese teslim edilemez. Başlangıçta her simit 15 TL getirir, süreye bağlı bahşiş sipariş başına bir kez eklenir. Bahşiş kese tesliminde sabitlenir. Ödeme sırasında müşteri beklerken sabır süresi işlemez.

### Kartla ödeme

Müşteri kartla ödeyecekse kasanın yanındaki POS cihazına yaklaşıp **E** tuşuna bas. Satış tutarını TL cinsinden klavyeyle veya cihazın ekranına tıklayarak gir. **Backspace** son rakamı siler. **Enter** veya **Onayla** ile tutarı kontrol et. Yanlış tutarda ücret alınmaz. Doğruysa müşteri kartını temassız okutur, satış ve bahşiş kasaya eklenir. Ödeme yöntemi ve girilen tutar kaydedilir.

### Nakit ödeme

1. Müşterinin uzattığı banknotu **E** ile al. Kese masasının karşısındaki sağ üst kasaya yaklaş ve **E** ile çekmeceyi aç.
2. Alınan nakitten satış tutarını çıkar. Ekrandaki banknotlara tıkla veya **1–5** ile sırasıyla 5, 10, 20, 50 ve 100 TL ekle. **Backspace** seçimi sıfırlar. **Enter** tutarı kontrol eder. Yanlışsa tekrar sayabilirsin.
3. Müşteriye yaklaş ve **R** ile para üstünü ver. Satış ve bahşiş kasaya bir kez eklenir. Ödeme sırasında oyunu kapatırsan müşteri, banknot ve seçtiğin tutar korunur. Sonraki müşteri için maşa ve yeni bir kese al.

Sıranın başına gelen müşteri **20 saniye** bekler. Gösterge yeşilden sarıya, sonra kırmızıya döner. Teslim anındaki bahşiş ilk 4 saniyede **5 TL** olur ve her 4 saniyede 1 TL azalır. Süre dolarsa müşteri ayrılır, simit stokta kalır ve sıradaki müşterinin kendi süresi başlar.

Keseyi teslim etmeden arabadan uzaklaşırsan veya müşteri giderse hazırlık iptal olur. Yalnızca teslim ettiğin simit stoktan düşer. Kayıt yüklenince müşteri aynı adedi ister ve kalan süresi korunur. Yarım kalan hazırlık kayıt yüklenince veya gün değişince iptal olur. Kazandığın bahşiş kasada kalır ve o günün kârına eklenir.

## Gün döngüsü ve kayıt

![Gün sonu raporu](docs/Gun-Sonu.png)

Hazırlık sırasında saat 07.00’de bekler. Tezgâhta **B** ile mesaiyi başlat. 10 dakikalık aktif oyun süresinin ardından saat 19.00’da durur. Son müşteriyi tamamla ve tezgâhta tekrar **B** ile raporu aç. Çevrim içi oyunda mesaiyi ev sahibi yönetir. Müşteriler arasında 15–30 saniyelik beklemeden sonra ilk uygun yaya alışveriş yapar. Güneş gün boyunca yön ve renk değiştirir. Akşam satışlar durur. Raporda satılan adet, ciro, satılan ürünlerin maliyeti, günlük kâr, kasa ve kalan stok görünür. Her simidin başlangıç satış fiyatı 15 TL, maliyeti 10 TL’dir. Koli ücreti siparişte kasadan düşer. Kâr hesabına o gün satılan simitlerin maliyeti ve o gün yapılan vitrin harcaması girer.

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
