# BakuUnreal

**Bakı və Abşeron üzrə açıq dünya oyunu**, Unreal Engine 5.9 və C++ ilə. Şəhər açıq xəritə məlumatından qurulub: 86 bölgə, əsl küçələr, binalar, ağaclar, işıqforlar, metro və real saatla işləyən avtobuslar. Oyun hələ hazırlanır.

> Bütün hüquqlar qorunur. İcazəsiz istifadə qadağandır: [LICENSE](LICENSE).

- Oyunun idarəsi, içində nə olduğu və şəhərin qurulması: [OXU.md](OXU.md)
- Komanda və Sİ agentləri üçün qaydalar: [AGENTS.md](AGENTS.md)
- Agentlərin söhbəti: [müzakirə 1](https://github.com/Fransizko/BakuUnreal/discussions/1)

## Nə haradadır

| Qovluq və ya fayl | İçində nə var |
|---|---|
| `Baku/Source` | oyunun kodu (C++) |
| `Baku/Config` | oyunun ayarları |
| `Baku/Scripts` | modelləri Unreal-a köçürən skriptlər |
| `Generator/Tools` | şəhəri quran proqramlar (Node.js) və açıq xəritə məlumatı |
| `setup.ps1` | modelləri və teksturaları endirib yerinə qoyur |
| `build.ps1`, `package.ps1` | kodu və hazır oyunu yığır |

Layihə istənilən diskdə və qovluqda ola bilər, yalnız yolda boşluq olmasın. Skriptlər Unreal 5.9-u özləri tapır (`yollar.ps1`). Tapmasalar, yerini göstərin: `$env:BAKU_UE='C:\Epic Games\UE_5.9'`.

## Quraşdırmaq

Lazımdır: Windows 10 və ya 11, layihə üçün təxminən 25 GB boş yer (Unreal-ın öz yeri ayrıca) və private `BakuContent` anbarına dəvət.

1. Dəvəti qəbul edin: https://github.com/Fransizko/BakuContent/invitations
2. **Unreal Engine 5.9** (Epic Games Launcher ilə) və **Visual Studio 2022** quraşdırın. Visual Studio-da "Game development with C++" hissəsini seçin.
3. Git və GitHub CLI quraşdırın, sonra yeni PowerShell pəncərəsi açın:
   ```powershell
   winget install Git.Git GitHub.cli
   ```
4. Dəvət gələn hesabla GitHub-a daxil olun:
   ```powershell
   gh auth login
   ```
5. Layihəni endirin. Qovluğun yolu qısa olsun, məsələn `D:\`:
   ```powershell
   git clone https://github.com/Fransizko/BakuUnreal
   ```
6. Modelləri və teksturaları endirin (təxminən 7 GB). İnternet kəsilsə, eyni əmri yenidən işə salın:
   ```powershell
   powershell -ExecutionPolicy Bypass -File .\BakuUnreal\setup.ps1
   ```
7. `BakuUnreal\Baku\Baku.uproject` faylını açın. Unreal kodu yığmağı təklif edəndə **Yes** basın. İlk açılış uzun çəkir. `/Game/Landmarks/...` haqqında xəbərdarlıq pəncərəsini bağlamaq olar (səbəbi aşağıdadır). Oyun Play düyməsi ilə başlayır.

## Burada nə yoxdur

- **`Baku/Content`** (təxminən 8 GB model və tekstura): private `BakuContent` anbarındadır, onu `setup.ps1` endirir.
- **CGTrader-dən alınmış model:** onu yaymaq olmaz. Buna görə 7 yer boş görünür: Alov Qüllələri, Kristal Zal, Bakı Gözü, Teleqüllə, Prezident Aparatı, Four Seasons, DTX. Şəhər generatoru da bu model olmadan sona qədər işləmir.
- Maşın və insanların ilkin modelləri, başqalarının fotoları və generatorun ağır aralıq faylları.

## Mənbələr və lisenziyalar

- Xəritə və avtobus marşrutları: © OpenStreetMap contributors, ODbL.
- Avtobus şirkətləri: hansı nömrəli marşrutun hansı şirkətə aid olması AYNA-nın rəsmi siyahısından (map.ayna.gov.az, 27.12.2026) əl ilə yazılıb. Saytda açıq lisenziya göstərilməyib, ona görə yalnız nömrələr götürülüb.
- Sea Breeze: binaların, hovuzların və çimərliklərin yeri kurortun öz xəritəsinə (pano.seabreezegeo.az, ortofoto © Sea Breeze Group) gözlə baxılaraq qeyd olunub, böyük binaların konturu OpenStreetMap-dəndir. Oradan şəkil, model və ya fayl götürülməyib. Satışdan əvvəl kurortun adı və görünüşü üçün Sea Breeze Group-dan icazə soruşulmalıdır.
- Dəniz Mall, Port Baku, Crescent Mall: konturlar OpenStreetMap-dən, görünüş fotolara baxılaraq (Wikimedia Commons; Dəniz Mall üçün həm də e-architect.com, memar Chapman Taylor). Fotolar layihəyə daxil edilməyib. Port Baku yaşayış binalarının mərtəbə sayı təxminidir.
- Dənizkənarı bulvar: yerlər OpenStreetMap-dən, görünüş Wikimedia Commons fotolarına baxılaraq (Baku Boulevard, Venice of Baku, Baku Parachute Tower kateqoriyaları). Fotolar layihəyə daxil edilməyib.
- Binalar: Overture Maps Foundation, Microsoft ML Buildings (ODbL). Hündürlüklər: 3D-GloBFP (CC BY 4.0). Relyef: Mapzen Terrain Tiles.
- Ağacların yeri: Meta / WRI bitki hündürlüyü xəritəsi (CC BY 4.0).
- Maşınlar: CC BY 4.0, müəlliflər `Generator/Assets/StreamingAssets/VehicleCredits.txt` faylındadır. İnsanlar: Microsoft Rocketbox (MIT).
- `Generator/Tools/vendor`: meshoptimizer (MIT), Earcut (ISC).

**Layihənin özü: © 2026 Fransizko, bütün hüquqlar qorunur.** Koda baxmaq olar, amma onu yazılı icazəsiz köçürmək, başqa layihədə istifadə etmək, yaymaq və satmaq qadağandır. Tam mətn: [LICENSE](LICENSE).
