# VORKUTA: ESCAPE — PSP / PPSSPP prototype

Bu proje, Call of Duty: Black Ops'taki Vorkuta bölümünün atmosferinden esinlenen,
ancak kendi basit çizimleri ve koduyla hazırlanmış bağımsız bir PSP prototipidir.
Orijinal oyunun haritası, modelleri, sesleri veya dosyaları kullanılmaz.

## Özellikler
- PSP için C dili ve PSPSDK hedefi
- PPSSPP uyumlu EBOOT.PBP çıktısı
- Birinci şahıs hissi veren koridor görünümü
- Açılan çıkış kapısı animasyonu
- Dış alanda hareketli kar parçacıkları
- Koşma/yürüme hız farkı ve kamera salınımı
- Ses dosyası ve ses oynatma kodu yok

## Kontroller
- D-pad yukarı: İlerle
- D-pad aşağı: Geri git
- D-pad sol/sağ: Yana hareket hissi
- X: Koşarak ilerle
- START: Bölüm tamamlandıktan sonra yeniden başlat

## Derleme
PSPSDK kurulu bir ortamda proje klasörüne girip:

    make

Komutundan sonra `EBOOT.PBP` dosyası oluşturulur. Bu dosyayı PPSSPP'de çalıştırabilirsin.

## Not
Bu ilk oynanabilir iskelettir. Gerçek 3D karakter modelleri, ayrıntılı haritalar,
düşman yapay zekâsı ve ara sahneler sonraki geliştirme aşamalarında eklenebilir.
