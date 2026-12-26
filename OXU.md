# Bakı: Unreal versiyası

Oynamaq: `Oyna.bat` (hazır oyunu açır: `Oyun\Windows\Baku.exe`).

**İdarə:** WASD hərəkət, Shift qaçış, Space tullanma / əl əyləci, E maşına min-düş və qapıdan gir-çıx, V görünüş, N gündüz / axşam / gecə, M böyük xəritə (F axtarış, klik GPS yolu, sağ klik ləğv, C mən), R maşını düzəlt, Esc menyu (keyfiyyət, vaxt, məşhur yerlərə keçid, çıxış). Qeympad: RT qaz, LT əyləc, sol çubuq sükan, A əl əyləci, Y maşına min-düş, Select xəritə.

## İçində nə var
- **Bakı və Abşeron:** Lökbatan və Xırdalandan Mərdəkan, Pirallahı və Sea Breeze-ə qədər (en 40,285–40,61, uzunluq 49,66–50,36). 86 bölgə, siyahı: `data/full/regions.json`.
- Oyunçunun ətrafındakı 480 m-lik bloklar tam detalla, 8 km-ə qədər uzaqlar yüngül modellə yüklənir (`BakuWorld.cpp`).
- Şəbəkə mağazalarının görünüşü `brands.js` faylındadır, yerlər OSM-dəndir. Mərkəzdən kənar məşhur binalar: `newmarks.js`.
- 15 növ otaq (`rooms.js`): mağazalar, mənzil, həyət evi, məktəb, klinika, ofis, məscid. Hər binanın qapısı: `doors.js`. 92 maşın (`autos.js`, mənbələr: `MASINLAR_MENBE.md`), 14 insan, işıqforlar, gecə işıqları.
- Mərkəzin fasadları: `fronts.js`. Fotoya baxılıb yazılmış evlər bir sətirlə `data/facades/specs.json` faylındadır (OSM nömrəsi ilə), fotosu olmayanlar oradakı küçələrin adi tiplərindəndir. Foto siyahısı: `facade_photos.js`, `facade_match.js` (küçə və nömrə ilə tapır), `facade_refs.js`. Tez baxış: `fronts_try.js` + `fronts_look.py`.
- Mərkəzdən kənar bloklar: `towers.js`, həyət hasarları və darvazalar: `yards.js`, Dəniz Vağzalı və Ağ Şəhər ofisi: `specials.js`.
- Metro: hər stansiyanın öz zalı var (`metro.js`, sonundakı siyahı), rəngləri `BakuMetro.cpp` faylındadır. Memar Əcəmi (yaşıl xətt) üçün foto tapılmadı, sadə qalıb.
- Küçə, rayon və yer adları, GPS: `BakuGuide.cpp`, məlumat `geo.js`. Metro: 27 stansiya, `BakuMetro.cpp`, `metro.js`.
- Tunellər və yeraltı keçidlər: `lows.js`, `under.js`. Məscidlər, Atəşgah, qüllələr: `sacred.js`. Sea Breeze: `resort.js` (əsl şəkillərə görə).
- Uydurma yoxdur: ada ayrıca model verməzdən əvvəl əsl şəkli tapın, tapılmasa sadə bina qalsın.

## Şəhəri dəyişmək
    cd Generator/Tools
    node fetch_full.js dem / osm          (xəritə məlumatı, yalnız təzələmək üçün)
    node --max-old-space-size=9000 merge_full.js     (86 bölgəyə bölür)
    node bridges.js                       (hansı yollar körpüdür, rampaların hündürlüyü)
    node lows.js ; node geo.js            (tunellər, adlar və metro)
    node --max-old-space-size=12000 terrain.js       (bütün şəhərin yeri və yol yataqları, təxminən 6 dəqiqə)
    cd ../..
    bash region.sh <bölgə>                (tək bölgə; hamısı: bash build_all.sh 2)
    bash signs.sh <bölgə>                 (lövhələr)
    bash after.sh                          (adlar, küçə məlumatı, səma işığı, böyük xəritə)
    powershell -File run_import.ps1 -mode prep       (materiallar dəyişibsə)
    powershell -File import_world.ps1     (yalnız dəyişən parçalar; yarımçıq qalsa yenidən işlədin)
    powershell -File run_import.ps1 -mode map
    powershell -File build.ps1 ; powershell -File package.ps1
İdxal gedəndə oyunu açmayın: yaddaş çatmır.

Layihənin və Unreal-ın yerini `yollar.ps1` tapır, skriptlərə sabit yol (`D:\...`) yazmayın. Unreal başqa yerdədirsə: `$env:BAKU_UE`. Blender üçün (`autos.sh`): `BLENDER`.
`Generator` qovluğu Unity layihəsinin nüsxəsidir. `D:\BakuGame` dəyişmir.

## Yoxlama
- `blender -b -P Generator/Tools/look3d.py -- ad,x,hündürlük,z,hədəf_x,hədəf_h,hədəf_z`: hazır bölgənin şəkli, Unreal açmadan (`Shots/bax`).
- `metro.ps1`: metro səfəri və 27 zal. `node Generator/Tools/stale.js`: layihədə artıq qalan parçalar.
- `node Generator/Tools/surface_check.js Export across <bölgə>`: yolda 5 sm-dən hündür pillələri sayır.
- `car.ps1 -model 10 -fps 60`: maşının sürülməsini ölçür (qaz, əyləc, döngə, səki). `drive.ps1 -extra "-DriveKmh=130"`: şəhərdə özü sürür.
- `shots.ps1 -list <ad>`: şəkil və sürət (`Shots/<ad>.txt`). `walk.ps1`: yer və divar. `drive.ps1`: sürmə. `node views.js <ad> "bravo@-46:-2412"`: mağaza qarşısında kamera.
- `bash step.sh [maşın,maşın]`: generatordan sonrakı bütün addımlar ardıcıl (`Logs/step.txt`). `metro_look.py`, `rooms_try.js`: zallara və otaqlara Unreal-sız baxış. Loglar `Logs` qovluğundadır. İşləyən idxalı `stop_mine.ps1` dayandırır.

### Sürət və video yaddaş

- Oyunun standart keyfiyyəti "Yüksək"dir (ekran 80 %). Yaddaşı 7,5 GB-dan az olan kartda "Ən yüksək" də 80 % ekranla və yüngül kölgə ilə çəkilir.
- Kart dolanda Windows resursları yavaş yaddaşa köçürür və kadr 100-dən 20-yə düşüb qalır. Buna görə oyun hər yarım saniyədə boş yerə baxır (`BakuVideo.cpp`, `ABakuController::Fit`): yer azalanda əvvəl teksturaları (300 MB-a qədər), sonra ekranı (60 %-ə qədər) kiçildir, yer açılanda qaytarır. `speed.txt` bu rəqəmləri yazır.
- Uzaq yerə keçəndə əvvəlki məhəllə kartdan əvvəl çıxarılır, sonra yenisi yüklənir (`BakuWorld.cpp`, `Rush`). Xırda detallar (karniz, məhəccər, lövhə) yalnız 340 m-dən yaxında yüklənir.
- Yığılmış oyunu ölçmək: `game.ps1 -list h7 -extra "-BakuQuality=3"` (gündüz, altı uzaq keçid), `h8` və `-BakuPart=2` (gecə).
- Maşınların rəngsiz hissələri (`M_AutoSolid`): saxlanan rəng ekran rəngidir, materialda `pow(C,2.2)` ilə çevrilir. Çevrilməyəndə təkər boz görünür.
- `drive.ps1 -extra "-DriveAt=330_1010 -DriveTo=genclik -DriveTime=80"`: GPS ilə sürür, qeyddə nəyə dəydiyini yazır (`BAKU hit`).

## Məlumat və lisenziya
- Xəritə © OpenStreetMap contributors (ODbL), oyunda göstərilməlidir. Digər mənbələr `Generator/README.md` faylındadır.
- Maşınlar CC BY 4.0 (`Generator/Assets/StreamingAssets/VehicleCredits.txt`), insanlar Microsoft Rocketbox (MIT).
- Mağaza və şəbəkə adları, rəngləri real ticarət nişanlarıdır. Oyunu satmazdan əvvəl icazə alın və ya `names.js` faylında `REAL_NAMES=false` edin.
