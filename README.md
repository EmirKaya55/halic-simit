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
| Esc | Çık |

300 TL ve boş vitrinle başlarsın. Pastanedeki çalışana yaklaş ve **E** ile 240 TL karşılığında 24 simit sipariş et. Kurye arabanın yanına ulaşınca tekrar **E** tuşuna bas. Arabaya yaklaşan her müşteri bir simit alır ve kasaya 15 TL eklenir. Tüm parti satıldığında bakiyen 420 TL olur.

Bu sürümde ilerleme oturumla sınırlıdır. NPC ve ulaşım rotaları döngüsel animasyonlarla çalışır.

## Kaynaktan derleme

Unreal Engine 5.8, uyumlu MSVC C++ derleyicisi ve Windows SDK gerekir. HalicUE.uproject dosyasından Visual Studio proje dosyalarını oluştur. Development Editor ve Win64 hedefleriyle derleyip projeyi aç. Başlangıç haritası /Game/Halic/SimitMeydani.

- Oyun mantığı ve arayüz — Source/HalicUE/HalicUE.cpp
- Işık ve gölge ayarları — Source/HalicUE/Morning.inl
- Kurye animasyonu — Source/HalicUE/Delivery.inl
- Harita ve hareketler — Content/Halic

Windows için Shipping yapılandırmasını seçip projeyi paketle. Paketlenmiş oyunu -HalicKontrol parametresiyle çalıştırmak sipariş, teslimat ve ilk satış kontrolünü başlatır. Sonuç %LOCALAPPDATA%/HalicUE/Saved/HalicKontrol.txt dosyasına yazılır.

![Simit arabası](docs/Halic-Isik.png)

Unreal Engine ve projeyle gelen Epic Games şablon varlıkları kendi lisans koşullarına tabidir.
