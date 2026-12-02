# GULYABANİ Remake

Orijinal web/Electron oyununun C++17 + raylib ile yeniden yazımı.

## GitHub Actions ile derleme
1. Boş bir depo aç ve bu klasörün **içindekileri** yükle (`.github` klasörü dahil).
2. **Actions → build → Run workflow** (push edince de çalışır).
3. İş bitince **Artifacts** bölümünden indir:
   - `GULYABANI-windows`: zip'i aç, `GULYABANI.exe` çalıştır (`game` klasörü yanında kalmalı).
   - `GULYABANI-store-msix`: Partner Center'a yüklenecek paket. İmzasızdır; Store imzalar.

Resim, ses ve videolar depoda yoktur: derleme sırasında orijinal oyunun GitHub release zip'inden
indirilip dönüştürülür (`tools/prepare_assets.py` içindeki `ZIP_URL`). O release'i silme.

Store sürüm numarası `packaging/AppxManifest.xml` içinde (`2.0.0.0`); her yeni gönderimde artır.

## Yenilikler
- GPU raycaster: piksel başına ışık, duvar lambaları, köşe gölgeleri, ay ve yıldızlı gece göğü.
- Gulyabani: kaçış yönünü tahmin eder, saklanma yerlerini yoklar (sık kullandığını daha çok),
  saklandığını görürse seni oradan çıkarır, vakit geçirdiğin bölgelerde devriye gezer.
- Saklanırken yoklanıyorsan koşma tuşuyla **nefesini tut**.
- Tuş atama, gamepad, çözünürlük ölçeği, FOV, parlaklık, FPS sınırı, ses ayarları.
- Gizli bir easter egg.

## Korku atmosferi
- Gulyabani'nin artık arkası da var: sana dönükse yüzünü, sırtı dönükse sarık kuyruğunu, uzun beyaz
  saçını ve cübbesinin arkasını görürsün. Sırtı dönükken gözleri parlamaz.
- Yaklaştıkça lamba teklemeye, duvar lambaları sönmeye başlar; kalp atışıyla ekran daralır.
- Ara sıra: kapı vurulması, arkandan gelen ayak sesleri, fısıltı, ani karartma ve uzakta duran bir siluet
  (bu olaylar zarar vermez).
- Duvarlarda el izleri, tırnak izleri, akan kan ve gözleri karanlıkta parlayan portreler.
- Daha karanlık ışık, daha yoğun sis, bahçede yer sisi, yeni yakalanma sahnesi.
- **Işığa duyarlılık:** yanıp sönen efektler Görüntü ayarlarındaki "Ani ışık parlamaları" ile kapatılabilir.

Arka görünüm çizimleri `data/sprites/` içindedir. Ön çizimlerden yeniden üretmek için:
`python tools/make_back.py <ön sprite klasörü> data/sprites`

## 3B Gulyabani, açık mezar ve açılış uyarısı
- Gulyabani gerçek 3B modeldir (kodla üretilir, `src/model3d.h`): başı seni takip eder, çenesi açılır,
  kovalarken kollarını uzatır. Görüntü ayarlarındaki **Gulyabani görünümü** ile eski 2B çizime dönülebilir.
- Türbe yerine toprağı oyulmuş, kavuklu mezar taşlı bir mezar var. 2. bölümde ilk yaklaştığında
  Gulyabani mezardan hortlar (sahne zararsızdır, 2. saniyeden sonra geçilebilir).
- Açılıştaki video uyarısı yerine oyunun kendi çizdiği uyarı ekranı var; yanıp sönen efektler oradan kapatılabilir.
  Metinler `data/lang/extra_*.tsv` dosyalarındaki `disc_*` satırlarıdır.

## Orijinalden farklar
- Tuzaklar ve pusu odası sistemi, geliştirici konsolu/hileler, Supabase/EmailJS bağlantıları ve
  güncelleme ekranı taşınmadı. Eski kayıtlar aktarılmaz.
- Gaz lambası daha yavaş tükenir; denge değerleri yeniden ayarlandı.
- Düşman artık sakinken arkasını göremez.
- Yeni ayar metinleri yalnızca Türkçe ve İngilizcedir (diğer dillerde İngilizce görünür).
  Kapı adları ve anahtar deliği açıklamaları orijinaldeki gibi Türkçedir.

## Easter egg (spoiler)
1. bölümde haritanın sağ tarafındaki çıkmazda (hücre 34,12) kuzey duvarına dön. Lambayı söndür,
   çömel ve 3 saniye kıpırdamadan bak. Açıldıktan sonra ana menüde de "Soğuk Dosya" görünür.
İpucu oyunun jenerik sonunda yazar.

## Yerelde derleme
    python tools/prepare_assets.py --out dist/game
    cmake -S . -B build && cmake --build build --config Release
Çalıştırılabilir dosya `game` klasörünün yanında durmalıdır. `--selftest` mantık testidir.

## Remake ile gelenler
- 5 bölüm (konak, bahçe, orman, terk edilmiş köy, Gulyabani'nin ini), 10 son, 22 başarım
- 3D gaz lambaları, çekmece/dolap/sandık/saklanma dolapları (bakarak etkileşim)
- Robalien sırrı (gizli)
