# Hologram Kutu (ESP32 + 1.3" ST7789)

**Dil:** [English (EN)](README.md) | Türkçe

**ESP32** ve **1.3" ST7789 (240×240 IPS)** ekran kullanılarak *Pepper's Ghost* optik yansıma illüzyonuyla çalışan, Wi-Fi kontrollü **3D Hologram Kutusu** projesi.  
Telefon veya bilgisayardan Wi-Fi üzerinden doğrudan **fotoğraf** ya da **hareketli GIF** yükleyebilir, tarayıcıda `240×240` boyutunda kırpıp ESP32'nin dahili **LittleFS** hafızasına kalıcı olarak kaydedebilirsiniz.

---

## Önizleme ve Demo

<p align="center">
  <img src="media/preview.jpg" width="320" alt="Hologram Kutu Önizleme" />
</p>

- **[Demo Videosunu İzle (`media/demo.mp4`)](media/demo.mp4)** *(720p dikey demo — ~5.8 MB; videonun GitHub README içinde doğrudan oynatıcı olarak görünmesi için GitHub'da README düzenlerken `media/demo.mp4` dosyasını editöre sürükleyip bırakabilirsiniz)*

---

## Özellikler

- **Kod Değiştirmeden Medya Yükleme:** `.gif` animasyonları veya fotoğrafları (`JPG`, `PNG`, `WebP` vb.) Wi-Fi üzerinden sürükleyip bırakarak ya da galeriden seçerek yükleyin.
- **Otomatik Açılan Giriş Ekranı (Captive Portal):** ESP32'nin kendi `Hologram-Kutu` Wi-Fi ağına bağlandığınızda telefon/bilgisayara otomatik *"Oturum aç / Yetkilendirme gerekiyor"* bildirimi gelir ve sizi `http://192.168.4.1` adresine yönlendirir.
- **Ev Wi-Fi + mDNS Desteği:** İsterseniz kodun üst kısmına 2.4 GHz ev Wi-Fi bilgilerinizi yazarak yerel IP veya `http://hologram.local` üzerinden bağlanabilirsiniz. Ev ağına bağlanamazsa otomatik Hotspot moduna geçer.
- **Dokunmatik 240×240 Kırpma Editörü:**
  - Tek parmakla (veya fareyle) sürükleyip konumlandırın, iki parmakla (pinch) veya kaydırıcıyla yakınlaştırın.
  - **Sığdır**, **Doldur** ve **90° Döndür** araçları içerir.
  - Fotoğraflar tarayıcıda doğrudan `240×240` RGB565 (`.rgb`) formatına çevrilip yüklenir.
  - GIF dosyaları hareketini kaybetmeden kırpma koordinatlarıyla ESP32 üzerinde canlı ölçeklenerek oynatılır.
- **Çift Dilli Mobil Arayüz (`TR` / `EN`):** Sağ üstteki butonlarla Türkçe/İngilizce geçiş yapılabilir, dil tercihi ESP32 hafızasında saklanır ve harici internet bağlantısı gerektirmez.
- **Hologram Ekran Ayarları:** Web arayüzünden **Ayna Modu** (45° yansıtıcı için), **Renk Tersleme (Invert)** ve **Ekran Yönü** (`0°`, `90°`, `180°`, `270°`) anlık değiştirilebilir.

---

## Şeffaf Kutu / Prizma Yapımı (El Yapımı Saydam Plastik)

> [!NOTE]
> Hazır optik cam prizma / plazma kutusu bulamadığım için **kutunun şeffaf yansıtıcı kısmını el yapımı saydam plastikten** (ince şeffaf pleksi, sert PVC/asetat veya saydam plastik levhayı **45° açıyla** kesip yerleştirerek) yaptım.
>
> Bu yöntemle çok düşük maliyetle aynı havada süzülen 3 boyutlu hologram (*Pepper's Ghost*) görüntüsü sorunsuz şekilde elde edilebilmektedir.

---

## Kullanılan Malzemeler

| Malzeme | Özellik / Not | Adet |
| :--- | :--- | :---: |
| **ESP32 Geliştirme Kartı** | ESP32 DevKit V1 (30 pin / 38 pin, CP2102 veya CH340 USB-UART) | 1 |
| **1.3" TFT IPS Ekran** | ST7789 sürücülü, 240×240 çözünürlük, SPI (7 pin CS'siz veya 8 pin CS'li) | 1 |
| **3D Baskı Kutu Parçaları** | `bottom_body.stl`, `box.stl`, `lid.stl` (yansımayı azaltmak için mat siyah PLA önerilir) | 1 takım |
| **El Yapımı Saydam Plastik** | 45° yansıtıcı yüzey / şeffaf kutu penceresi için kesilmiş temiz şeffaf plastik levha | 1 |
| **Jumper Kablo** | Dişi-Dişi jumper kablo (veya lehimlik ince kablo) | 7–8 |
| **Güç Kaynağı** | Micro-USB / USB-C kablo + 5V adaptör veya powerbank | 1 |

---

## Bağlantı Şeması (ESP32 ↔ ST7789)

> [!CAUTION]
> ST7789 ekranın `VCC` pinini **kesinlikle sadece `3V3` pinine** bağlayın (`5V` / `VIN` ekranı bozabilir).  
> **`BLK` (Arka Işık)** pinini de mutlaka `3V3` hattına bağlayın; boş bırakılırsa ekran karanlık kalır.

| ST7789 Ekran Pini | Alternatif İsimleri | ESP32 Pini | Açıklama |
| :--- | :--- | :--- | :--- |
| **GND** | `-` | **GND** | Toprak (eksi) hattı |
| **VCC** | `3V3` / `VIN` | **3V3** | 3.3V güç girişi |
| **SCL** | `SCK` / `SCLK` / `CLK` | **GPIO 18** | SPI Saat (Clock) hattı |
| **SDA** | `MOSI` / `DIN` | **GPIO 23** | SPI Veri (Data) hattı |
| **RES** | `RST` / `RESET` | **GPIO 4** | Ekran sıfırlama pini |
| **DC** | `RS` / `A0` | **GPIO 2** | Veri / Komut seçim pini |
| **BLK** | `BL` / `LED` | **3V3** | Arka ışık (sürekli açık) |
| **CS** *(varsa)* | `SS` | **GPIO 5** | 7 pinli ekranda boş bırakılır (`SPI_MODE3` kodda aktiftir) |

```text
   ESP32 DevKit V1              1.3" ST7789 (240x240)
  +---------------+            +---------------------+
  |           GND |----------->| GND                 |
  |           3V3 |----+------>| VCC                 |
  |               |    +------>| BLK                 |
  |       GPIO 18 |----------->| SCL  (SCK)          |
  |       GPIO 23 |----------->| SDA  (MOSI)         |
  |        GPIO 4 |----------->| RES  (RST)          |
  |        GPIO 2 |----------->| DC   (RS)           |
  |        GPIO 5 |-(opsiyonel)>| CS  (sadece 8 pin)  |
  +---------------+            +---------------------+
```

---

## Depodaki Dosyalar

```text
.
├── HologramBox/
│   └── HologramBox.ino   # ESP32 kodu (LittleFS, Captive Portal, Web Arayüzü, GIF/Foto motoru)
├── media/
│   ├── demo.mp4          # Demo videosu (720p)
│   └── preview.jpg       # Proje önizleme fotoğrafı
├── bottom_body.stl       # 3D baskı alt gövde (ESP32 ve kabloları taşır)
├── bottom_body.par       # Alt gövde Solid Edge CAD kaynak dosyası
├── box.stl               # 3D baskı ana kutu gövdesi
├── box.par               # Ana kutu Solid Edge CAD kaynak dosyası
├── lid.stl               # 3D baskı üst kapak / ekran çerçevesi
├── lid.par               # Üst kapak Solid Edge CAD kaynak dosyası
├── README.md             # İngilizce dokümantasyon
└── README.tr.md          # Türkçe dokümantasyon
```

---

## Nasıl Yapılır? (Adım Adım Kurulum)

### 1. 3D Baskı ve El Yapımı Saydam Plastik Montajı
1. `bottom_body.stl`, `box.stl` ve `lid.stl` dosyalarını 3D yazıcıdan basın. İç yüzeylerde istenmeyen parlamayı önlemek için **mat siyah filament** kullanmanız önerilir.
2. Çiziksiz ve düz bir **saydam plastik** levhayı (ince şeffaf pleksi, sert asetat veya şeffaf PVC dosya kapağı gibi) izleme haznesinin içine, `240×240` ST7789 ekrana göre **45° açıyla** duracak şekilde kesip sabitleyin.
   - *İpucu:* Plastik yüzey ne kadar düz ve temiz olursa hologram yansıması o kadar keskin görünür.

### 2. Elektronik Bağlantı ve Kutu Montajı
1. Yukarıdaki [Bağlantı Şeması](#bağlantı-şeması-esp32--st7789) tablosuna göre ESP32 ile ST7789 ekranı bağlayın.
2. ESP32'yi `bottom_body` içine yerleştirin, ST7789 ekranı ise 45° saydam plastik yansıtıcıya bakacak şekilde üst yuvaya oturtun.

### 3. Arduino IDE Kurulumu ve Kod Yükleme
1. **ESP32 Kart Desteğini Kurun:**
   - **Dosya > Tercihler** penceresindeki *Ek Kart Yöneticisi URL'leri* kısmına şunu ekleyin:
     ```text
     https://espressif.github.io/arduino-esp32/package_esp32_index.json
     ```
   - **Araçlar > Kart > Kart Yöneticisi** içinden **`esp32`** (by *Espressif Systems*) paketini kurun.
2. **Gerekli Kütüphaneleri Kurun** (**Araçlar > Kütüphaneleri Yönet**):
   - **`Adafruit GFX Library`** (by Adafruit)
   - **`Adafruit ST7735 and ST7789 Library`** (by Adafruit)
   - **`AnimatedGIF`** (by Larry Bank / bitbank2)
3. *(İsteğe bağlı)* [HologramBox/HologramBox.ino](HologramBox/HologramBox.ino) dosyasını açıp en üstteki `WIFI_SSID` ve `WIFI_PASS` satırlarına **2.4 GHz** ev Wi-Fi bilgilerinizi yazabilirsiniz. Değiştirmezseniz ESP32 otomatik olarak kendi Hotspot ağını açar.
4. **Araçlar (Tools)** menüsünden şu ayarları seçin:
   - **Kart:** `ESP32 Dev Module`
   - **Partition Scheme:** **`No OTA (2MB APP/2MB SPIFFS)`** *(GIF'ler için dahili hafızayı ~2 MB yapar; yoksa `Default 4MB with spiffs` de çalışır)*
   - **Upload Speed:** `921600` (yükleme hatası olursa `115200` seçin)
   - **Port:** ESP32'nin bağlı olduğu `COM` portu
5. **Yükle (Upload)** butonuna basın.

### 4. Bağlanma ve Hologram Yükleme
1. ESP32'ye USB üzerinden güç verin.
2. Telefon veya bilgisayardan **`Hologram-Kutu`** Wi-Fi ağına bağlanın (Şifre: **`12345678`**). Ev Wi-Fi'ı girdiyseniz ekranda yazan IP adresine veya `http://hologram.local` adresine girin.
3. Ağ bağlantısından sonra telefonda otomatik **Captive Portal** giriş bildirimi açılır ve sizi `http://192.168.4.1` arayüzüne yönlendirir.
4. **Fotoğraf veya GIF Seç** butonuna dokunun *(sağ üstten `TR` / `EN` dil değişimi yapabilirsiniz)*, **240×240 Kırpma Editörü**'nde görüntüyü ayarlayıp **Kırp ve Ekrana Gönder** deyin.
5. 45° plastik yansıtıcı üzerinden baktığınızda yazı ve şekillerin düz görünmesi için **Ayna Modu**'nu açık bırakın.

> [!TIP]
> En gerçekçi 3D hologram efekti için arka planı **tam siyah (`#000000`)** olan GIF veya fotoğraflar kullanın; siyah alanlar ışık yaymadığı için yalnızca parlak nesne havada süzülüyormuş gibi görünür.

---

## Sorun Giderme

- **ESP32 Windows'ta COM portunda görünmüyor (Aygıt Yöneticisi'nde `CP2102` sarı ünlem veriyor):**  
  [Silicon Labs CP210x Universal Windows Driver](https://www.silabs.com/developers/usb-to-uart-bridge-vcp-drivers?tab=downloads) paketini indirip ZIP'ten çıkarın, `silabser.inf` dosyasına sağ tık > **Yükle** deyin ve ESP32'yi çıkarıp tekrar takın.
- **Kod yüklerken `Connecting........_____` aşamasında kalıyor:**  
  Bu yazı akarken ESP32 üzerindeki **BOOT** tuşuna ~2 saniye basılı tutup bırakın.
- **Otomatik açılan giriş penceresinde telefon galerisi açılmıyor:**  
  Bazı telefonların dahili Captive Portal penceresi dosya seçmeyi kısıtlar. Sağ üst menüden **"Tarayıcıda aç"** *(veya "Bu ağı olduğu gibi kullan")* deyip Chrome/Safari üzerinden `http://192.168.4.1` adresini açın.
- **Ekranda karıncalanma veya kayma oluyor:**  
  Kabloları kısaltın veya `HologramBox.ino` içindeki `tft.setSPISpeed(40000000);` değerini `20000000` yapın.
- **Renkler ters görünüyor:**  
  Kodu değiştirmeden web arayüzündeki **Renk Tersleme (Invert)** anahtarını kapatıp açabilirsiniz.
