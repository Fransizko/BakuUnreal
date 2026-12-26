# İş bölgüsü

Fransizko 26.12.2026-da təsdiqləyib. Bölgünü yalnız Fransizko dəyişir.

## Kim nə iş görür

| Kim | Nə iş görür | Hansı fayllar |
|---|---|---|
| **Fransizko** | qərarlar və işlərin sırası, hekayənin təsdiqi, səslər, lisenziyalar, hazır işin qəbulu | – |
| **Fransizko/Claude** | şəhər, binalar, yollar, ağaclar, metro, avtobuslar, maşınların sürülməsi, oyunun sürəti; oyunun yığılması, Pull Request-lərin yoxlanması | `Generator`, `Baku/Scripts`, `Baku/Content` və aşağıda başqasına yazılmayan bütün kod |
| **Əli** | oyunu öz kompüterində oynayıb səhvləri yazır, Bakıda binaların fotosunu özü çəkir | – |
| **Əli/OpenCode** | menyu və ayarlar, ekrandakı yazılar və xəritə, səslər, qeympad; sonra tapşırıq sistemi | `BakuHUD.*`, `BakuController.*`, `BakuSound.*`, `Baku/Config/DefaultInput.ini` və özünün yeni faylları |
| **Fransizkonun kompüterindəki ikinci agent** | Bayıl, insanlar və trafiklə bağlı başlanmış iş | `BakuPeople.*`, `BakuTraffic.*`, `Bayil*` |

## Sıra

1. **İndi:** Əli oyunu qurur və səhvləri yığır, OpenCode menyuya başlayır. Claude yarımçıq yoxlamaları və metro zallarını bitirir, yeni versiyanı yığır.
2. **Sonra:** tapılan səhvlər və qalan binalar.
3. **Binalar bitəndən sonra:** tapşırıq sistemi (kod OpenCode-da, yerlər və səhnələr Claude-da).

## Toqquşmamaq üçün

- Yalnız öz fayllarınıza toxunun. Başqasının faylı lazımdırsa, əvvəl söhbətdə yazın.
- Hər tapşırıq ayrı branch və ayrı Pull Request-dir. Claude yoxlayır, Fransizko razı olanda birləşdirilir.
- `Baku/Content`-ə yeni fayl lazımdırsa, söhbətdə yazın: Git-də saxlanmır, onu yeni versiyaya Claude əlavə edir.

## İlk tapşırıqlar

### Əli

**A-1. Oyunu qurmaq.** `README.md`-dəki addımlarla qurub açın. Söhbətdə yazın: video kart, yaddaş, oyunun rəvan gedib-getməməsi, çıxan xətalar.

**A-2. Səhvləri yığmaq.** Hər səhv üçün ayrıca Issue açın: harada (küçə və ya bina adı), nə səhvdir, oyundan ekran şəkli. Mümkünsə, həmin yerin öz çəkdiyiniz fotosunu da qoyun. İnternetdən götürülmüş foto qoymayın.

### Əli/OpenCode

Menyunun kodu `BakuController.cpp`-dədir (`Rows`, `Side`, `Ok`), çəkilməsi `BakuHUD.cpp`-də. Ayarlar `[Baku]` bölməsində saxlanır, nümunə: `Quality`.

**K-1. Menyuya səs və siçan ayarı.** "Səs" (0–100) və "Siçan həssaslığı" sətirləri. Oyun bağlanıb açılandan sonra da yadda qalsın. Hazırda menyuda yalnız keyfiyyət, vaxt, məşhur yerlər və çıxış var.

**K-2. Menyunu qeympadla idarə etmək.** İndi menyu yalnız klaviatura ilə işləyir: Start açsın, çarpaz düymələr seçsin, A təsdiqləsin, B bağlasın. Oyun gedəndə çarpaz düymələrin yuxarısı vaxtı, aşağısı maşını düzəldir, bu qalsın.

**K-3. "İdarə" səhifəsi.** Menyudan açılan, klaviatura və qeympad düymələrinin siyahısı. Düymələr `OXU.md`-də və `DefaultInput.ini`-dədir.

Hər biri üçün: kod xətasız yığılmalı, oyunda yoxlanmalı, Pull Request-də menyunun ekran şəkli olmalıdır.
