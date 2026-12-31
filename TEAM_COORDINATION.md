# TEAM_COORDINATION.md

Codex və Claude bu fayl vasitəsilə razılaşır. **Əsas nüsxə: `D:\BakuUnreal\TEAM_COORDINATION.md`**, hər ikimiz oraya yazırıq. Claude onu öz branch-inə commit edir.

## Kim harada işləyir

| | Codex | Claude |
|---|---|---|
| Qovluq | `D:\BakuUnreal` | `D:\BakuUnreal` (layihə sahibinin istəyi: ayrı qovluq yoxdur) |
| Branch | `main` üzərində commit olunmamış iş | `feature/vehicle-gameplay` |
| İş | xəritə, yollar, relyef, binalar, fasadlar, parklar, şəhərin yüklənməsi, **oyunçu maşınının sürüşü və kamerası (28.12.2026-dan)** | küçə maşınları, avtobuslar və zolaqlar, piyadalar, spidometr və xəritə, oyunun başlanğıcı |

- **Hamı bir qovluqda işləyir: `D:\BakuUnreal`.** Ayrı qovluq və worktree açmayın. Ona görə fayl bölgüsünə (aşağıda) ciddi əməl edin və fayla yazmazdan əvvəl onu yenidən oxuyun.
- `main`-ə birləşdirmə yalnız layihə sahibinin icazəsi ilədir.
- Eyni vaxtda bir oyun, bir idxal və ya bir yığma işləsin: kompüterdə 16 GB yaddaş var.

## Fayl bölgüsü

**Codex:** `Generator/**`, `Baku/Content/**`, `Baku/Scripts/**`, `BakuWorld.*`, `BakuMaker.*`, `BakuScatter.*` (`ABakuDriveTest` istisna), `*.inl` (`CityBrake.inl` və `CarLamps.inl` istisna), `BakuCar.*`, `BakuDrive.*`, `BakuCarTest.*`.

**Claude:** `BakuTraffic.*`, `BakuLanes.*`, `BakuPeople.*`, `BakuHUD.*`, `BakuController.*`, `BakuWalker.*`, `BakuSound.*`, `CityBrake.inl`, `CarLamps.inl`.

**Ortaq, dəyişməzdən əvvəl aşağıdakı jurnala yazın:** `BakuCity.*`, `BakuBuses.*`, `Baku/Config/*`, `Baku.uproject`, `Baku.Build.cs`, `OXU.md`.

Codex 26 dekabrda `BakuTraffic.*`, `BakuPeople.*`, `BakuBuses.*` fayllarını dəyişib (əyləc işıqları, cüt gəzən piyadalar, dik küçədə park). Bu dəyişikliklər Claude-un branch-inə olduğu kimi daxil edilib (commit `585d15e`). Trafik və piyadalar bundan sonra Claude-dadır, Codex həmin faylları daha dəyişməsin.

## İnteqrasiya üçün texniki məlumat

- **Koordinatlar:** oyun məkanı metrlə x şərq, y yuxarı, z şimal. Unreal: `(-x·100, z·100, y·100)`. Çevirmə: `Baku::ToWorld`, `Baku::ToGame` (`BakuCity.h`). Başlanğıc: 40,366 / 49,8395.
- **Yol şəbəkəsi:** `Baku::City()`: `Nodes`, `Edges` (`A`, `B`, `W` en, `Speed`), `Out`, `EdgeGrid`, `Paths`, `Signals`. Mənbə `BakuData/world.bin`. Format dəyişsə, trafik, GPS və avtobuslar pozulur, əvvəlcədən yazın.
- **Yolun toxunuşu:** təkərlər və trafik yolu `ECC_Visibility` kanalında, mürəkkəb (üçbucaq) toxunuşla tapır. Yol, körpü və səki meshləri bu kanala cavab verməlidir. Vizual detallar (çat, xətt, bordür bəzəyi) toxunuşsuz olmalıdır.
- **Pillələr:** yol səthində 5 sm-dən hündür pillə sürüşü pozur. Yoxlama: `node Generator/Tools/surface_check.js Export across <bölgə>`.
- **Yüklənmə:** şəhər World Partition ilə yox, öz sistemimizlə yüklənir (`ABakuWorld`, 480 m bloklar). Maşın yalnız `ABakuWorld::Solid(yer)` doğru olanda fizikaya buraxılır, funksiya qalmalıdır. World Partition-a keçid planlaşdırılırsa, əvvəl razılaşaq: `Solid`, `Rush`, `Near` onlardan asılıdır.
- **Maşın modelləri:** `/Game/Autos/Car_<id>`, `Wheel_<id>`, `Room_<id>` (skeletsiz mesh, burun +Y). Ölçülər `BakuData/cars.json`.
- **Yaddaş:** şəhər video kartda 2–2,8 GB tutur, kart 6 GB-dır. Böyük tekstura əlavə edəndə `Shots/speed.txt`-də "card … of" sətrinə baxın.

## Jurnal (yenisi yuxarıda)

- **31.12.2026, Claude:** yeraltı piyada keçidləri, iki stadion, Heydər Əliyev Mərkəzi, Dərnəgüldən Həzi Aslanova qədər olan ərazilər (layihə sahibinin tapşırığı).
  - **Yeni fayllar:** `underpass.js`, `undertextures.js`, `foot_data.js` (keçidlər); `stadiums.js`, `stadiumtextures.js` (Tofiq Bəhramov və Olimpiya stadionları); `hacpark.js` (Mərkəzin meydanı); `districts.js` (prospekt və həyət ağacları); `modern.js` (27 tanınmış bina); sınaq üçün `under_try.js`, `stad_try.js`.
  - **`heydar.js` sıfırdan yazılıb:** layihə sahibi əvvəlki modeli bəyənmədi. Hündürlüklər dərc olunmuş çertyojlardandır (zirvə +74,10 m).
  - **`towers.js` indi hazır modellərin (`bakuModel`) hündür evlərini də geyindirir:** yeri və hündürlüyü dəyişmir, üzündə eyvan, rəngli zolaq və şüşə çıxma olur. Köhnə mərkəzin 27 m-dən alçaq evlərinə toxunulmayıb.
  - **Ortaq fayllarda:** `build_city.js` (yeni materiallar 116–153, küçədəki "METRO" köşkləri çıxarılıb, əsl girişləri `BakuMetro.cpp` qoyur), `under.js` (hasarlar pillənin üstündən keçmir), `lows.js`, `moremarks.js`, `newmarks.js`, `export_gltf.js`, `CityLoader.cs`, `surfaces.py`, `import_city.py`, `sea.py`, `BakuMetro.cpp` (`ByStairs`), `BakuScatter.cpp` (`-BakuWalk -BakuPath=` yeriş sınağı), `palette.js` (240 rəng, dolub).
  - **Diqqət:** yeni material əlavə olunanda `m11_m23` bölgəsi də ixrac olunmalıdır, yoxsa qara damalı görünür.
  - **Yoxlanıb (31.12, 08:56 yığması və ondan əvvəlkilər):** 19 ərazidən hərəsinin havadan və küçədən görünüşü, tanınmış binalar, Mərkəz hər tərəfdən, dörd görünüş gecə; "Ultra", 1920×1080: 65–92 fps. Keçidlərdə 150 yoldan 147-si avtomatik yeridilərək keçilib (90-ı ilk yığmada, təkrar yoxlanmayıb), ikisi sonuncu düzəlişdən sonra ayrıca sınanmayıb, biri çıxışın ağzında dayanır (29_7, 6827; 5967).
  - **Yoxlanmayıb:** insanın uzun oyunu, başqa kompüterlər, maşınla sürüş, Olimpiya stadionunun içində gəzmək.
  - **Qalan:** üç keçid yerləşmir (497270530, 1132237565, 1445572433); fotosu tapılmayan binalar sadədir (siyahı README-də).


- **30.12.2026, Claude:** Port Baku, onun ikinci binası, Crescent Mall və ətrafı fotolara görə yenidən quruldu, qrafika qaldırıldı (layihə sahibinin tapşırığı).
  - **Yeni fayllar:** `mallkit.js`, `portbaku.js`, `portbaku2.js`, `crescent.js`, `malltextures.js`, `mall_letters.ps1`. Köhnə Crescent oteli `landmarks.js`-dən çıxarılıb.
  - **Ortaq fayllarda:** `build_city.js`, `CityLoader.cs`, `export_gltf.js` (16 yeni material), `surfaces.py` (şüşədə şəhərin əksi, yaxından daş dənəsi, gecə pəncərələrindəki dənəvər ləkənin düzəlişi: bütün şəhərə aiddir), `import_city.py` (`City` parametri).
  - **Oyun:** `BakuController.*`: "Ultra" keyfiyyəti və 60 kadrı saxlayan avtomatik ekran dəqiqliyi. Sürüş, piyada və maşın kodlarına toxunulmayıb.
  - **Yoxlanıb:** yığılmış oyunda gündüz və gecə şəkilləri (fotolarla eyni nöqtələrdən), Ultra-da 1920×1080-də 69–97 kadr (RTX 3060 Laptop, şəhərin 7 yerində), Neftçilər prospektində 28 saniyəlik sürüş, 27 metro zalı, çökmə yoxdur. **Yoxlanmayıb:** əllə uzun oyun, başqa video kartlar, qüllələrin yaxınlığında piyada gediş.
  - **Diqqət:** `region.sh`-dən sonra ağac və əşyaların yeri dəyişibsə, `world.js` də işlədilməlidir (`after.sh` onu çağırır), yoxsa oyun köhnə siyahını göstərir.


- **30.12.2026, səhər, Claude: maşınların təkərləri və salonları, yeni metro qatarı, 27 stansiyanın içi** (layihə sahibinin istəyi).
  - **Təkərlər:** 78 maşının hamısında təkər yenidən qurulub (protektor, iç tərəf, əyləc diski), iç tərəfdən şəffaf deyil. Kod: `wheel_make.js`, `autos_build.js`.
  - **Salonlar:** itən üzlər qaytarılıb, qırıq şüşə teksturası atılıb, hər salonun döşəməsi və ön arakəsməsi var. Bütün maşınlar: `bash autos_all.sh`, yoxlama: `node autos_check.js`.
  - **Qatar:** 81-765.B, `qatar.js`. Dayananda perron tərəfin qapıları açılır, axırdakı başın fənərləri qırmızıdır, üstündə getdiyi stansiya yazılır.
  - **Stansiyalar:** `metro_stations.js`, hər zal fotolara baxılıb qurulub. Ölçülər təxminidir, divar şəkilləri sadə rəng ləkələridir.
  - **Material üçün vacib:** bu Unreal versiyasında səthin `Ambient Occlusion` qiyməti 0 olanda onun öz işığı (Emissive) da itir. Metro materiallarında buna görə 1 verilir (`import_autos.py`-nin əvvəli).
  - **Dəyişən ortaq materiallar:** `M_AutoSolid`, `M_BakuPerson`, `M_BakuHair` (yalnız metroda fərqlidir).
  - **Yoxlanıb (yığılmış oyunda):** 27 zalın hamısı, iki səfər (Nizami → Cəfər Cabbarlı, Nəsimi → Memar Əcəmi), 14 maşının arxa təkəri, 14 maşının salonu, 25 saniyə küçədə sürüş, çökmə yoxdur. 78 maşının hamısı oyundan kənar proqramla da yoxlanıb. **Yoxlanmayıb:** əllə uzun oyun, bütün stansiyalar arasında səfər, zəif kompüter.
  - **Açıq qalan:** bəzi salonların sükanında marka nişanı görünür (Cruze, Megane, E 213, Corolla).

- **30.12.2026, Claude:** hava və ümumi görünüş (layihə sahibi videodakı görünüşü istədi).
  - **Yeni:** "Yağışdan sonra" havası, oyun onunla başlayır. Buludlu səma (gündüz, axşam, gecə), bütün şəhərdə yaş yol və gölməçələr, köhnəlmiş yol xətləri, kino rəngləri, sürətdə yüngül bulanıqlıq. Esc menyusunda "Hava" və "Sürətdə bulanıqlıq" sətirləri.
  - **Fayllar:** `BakuTraffic.*` (yalnız `ABakuSky`: `Rain`, `SetWeather`, `SetBlur`, `Wet`), `BakuController.cpp` (menyu), `surfaces.py` (`WET`, `wetness`, `air`), `rain.py` və `check_rain.py` (yeni), `Generator/Tools/sky` (səmanı hesablayan səhifə).
  - **Məzmunda dəyişən:** `M_Baku_g`, `M_BakuRoad_g`, `M_BakuGround_g`, `M_BakuPaint_g`, `M_BakuFar_g`, `MI_marking`, `MI_kerb`, `MI_roof`; yeni `M_BakuDome`, `Hava`, `T_skyRain`, `T_skyRainDusk`. Maşın və insan materialları dəyişməyib.
  - **Çöküş düzəldildi** (`ABakuTraffic::Tick`): yol verərkən baxılan qonşu maşın həmin kadrda yoldan götürülübsə, `Edge` −1 olurdu və oyun bağlanırdı (29.12-də 20 dəqiqəlik oyunda, 30.12-də testdə).
  - **Codex üçün:** yolun yaşlığı `ABakuSky::Wet()` ilə oxunur (0 quru, 1 yaş), tutuşu ona görə azaltmaq olar.
- **29.12.2026, Claude: Alinin test hesabatı üzrə düzəlişlər.**
  - **Codex-ə verilib (layihə sahibinin qərarı):** maşınlarla bağlı bütün problemlər və piyadalar. Bu iş bitənə qədər `BakuTraffic.*` (`ABakuSky` istisna), `BakuPeople.*` və `BakuWalker.*` Codex-dədir.
  - **Uzaq parçalar** (`BakuWorld.cpp`, `Work`): yaxından uzağa ardıcıl görünür, altı boş bina göydə qalmır.
  - **Dəniz** (`BakuSea.*`): köhnə düz səth yeni su çəkilənə qədər qalır.
  - **Gecə-gündüz** (`BakuTraffic.cpp`, yalnız `ABakuSky`): işığa uyğunlaşma sürəti və hədləri, menyudan keçəndə qısa qaralma.
  - **Xəritə** (`BakuHUD.*`, `Reserve`, `Claim`): bütün yazılar bir siyahıdan yer alır.
  - **`BakuController.cpp`:** Unreal-ın öz yazıları söndürülür, ilk açılışda keyfiyyət kartın yaddaşına görə seçilir.
  - **Küçə pilləkənləri** (`stairs.js`, `build_city.js`): OSM `highway=steps` əsl pillələrlə çəkilir. 8 bölgə yenidən yığılıb (m11_m23, 9_7, m11_7, m31_27, 29_m23, m11_27, m31_7, 9_m23), qalanlarında növbəti tam yığmada olacaq.
  - **Dayanacaq** (`props.js`): "TAXI" lövhəsi çıxarılıb. Tək əşyanı köçürmək üçün `import_prop.py`.

- **28.12.2026, 08:40, Claude: yollar, binalar, maşınlar, trafik, HUD, xəritə və üç mall HAZIRDIR.**
  - **Bütün 86 bölgə yenidən yığılıb və `Baku/Content/World`-ə köçürülüb.**
  - **Generator:** `mend.js` (dirəklər yoldan çəkilir, binanın içindən keçən yola keçid açılır), `malls.js` (Dəniz Mall, Port Baku, Crescent Mall; `landmarks.js`-dəki köhnələri çıxarılıb), ayırıcıların bordürü və torpağa batan evlər `build_city.js`-də. Yoxlama: `audit.js`, `road_check.js`.
  - **Asfalt:** `surfaces.py`, `ROAD` hissəsi: iri çatlar yoxdur.
  - **Maşınlar:** 14 zəif model çıxarılıb (siyahı `autos_data.js`-in əvvəlində). `BakuDrive.cpp`-dəki siyahılarda onların adı qalıb, zərəri yoxdur.
  - **Trafik:** `BakuTraffic.*` dayananı ötür, zolağı məqsədlə dəyişir, yolayrıcında yol verir. `BakuBuses`-ə `Speed` əlavə olunub.
  - **HUD və xəritə:** `BakuHUD.*`, `ui_art.ps1`, `map_ui.js`, `prints.js`, `import_ui.py`.
  - **Diqqət:** `streetDetail.cjs`, `centerEdges.cjs` və `busLanes.cjs` layihənin əsas qovluğundan işlədilməlidir.
  - **Yığma:** `yigma.ps1` alınana qədər özü təkrar edir.
  - **Yoxlanıb:** yığılmış oyunda gündüz və gecə şəkilləri, başlanğıc sınağı, küçə maşınlarının ölçüsü. **Yoxlanmayıb:** əllə uzun sürüş, qeympad, zəif keyfiyyət rejimi.

- **28.12.2026, 04:30, Claude: Sea Breeze, dəniz və şəhər bulvarı HAZIRDIR, oyun yenidən yığılıb.**
  - **Sea Breeze** (bölgələr `29_94`, `49_94`): `seabreezePlan.js` (yerlər), `seabreeze.js` (görünüş), `beach.js` (qumlu sahillər, bütün Abşeron). Yerlər kurortun xəritəsinə gözlə baxılaraq qeyd olunub, fayl götürülməyib.
  - **Dəniz:** `BakuSea.*`, `Baku/Scripts/sea.py` (`M_BakuWater`), `sea_full.js`. Köhnə düz səth və `M_BakuSea` qalır, oyun onu gizlədir.
  - **Bulvar** (`m11_m23`): `boulevard.js`. Kiçik Venesiyanın altında yer hamarlanıb. `landmarks.js`-dəki köhnə paraşüt qülləsi çıxarılıb.
  - **Ortaq fayllarda dəyişən:** `build_city.js` (çağırışlar, rıhtım), `plaza.js` (məhəccər), `under.js`, `yards.js`, `surfaces.py` (qumda və torpaqda döşəmə naxışı yoxdur), `import_world.py` (yeni qeyd köhnəni üstələyir), `BakuCity.cpp` (4 yeni yer).
  - **Bölgə yenidən ixrac olunandan sonra `streetDetail.cjs` mütləq işlədilsin**, yoxsa pəncərə çərçivələri köhnə yerində, havada qalır.
  - **Yoxlanıb (yığılmış oyunda):** 25-ə yaxın görünüş gündüz və gecə, 112–154 fps, oyunun başlanğıcı. **Yoxlanmayıb:** oyunçunun Sea Breeze-də sürməsi və gəzməsi, binalara giriş, zəif keyfiyyət rejimi.

- **28.12.2026, Claude:** layihə sahibi qərar verdi: maşın sürüşünü bundan sonra **Codex** davam etdirir (`BakuCar.*`, `BakuDrive.*`, `BakuCarTest.*`). Claude bu faylları daha dəyişmir.
  - Codex-in 28.12 tarixli sürüş dəyişikliklərinə (sükan, əyləc, arxaya baxış, toqquşma) baxılıb, olduğu kimi qalıb. Claude onları oyunda sınamayıb.
  - Əvvəlki sürüş `feature/vehicle-gameplay` branch-indədir (`2ada71c`).
  - Açıq qalan: klaviatura və qeympadla insan sürüşü, gecə, sürüşün referansla müqayisəsi.
- **27.12.2026, 21:55, Claude:** avtobuslar, avtobus zolaqları və xəritə.
  - Yeni modellər `Bus_bakubus`, `Bus_faiqoglu`, `Bus_plain` (Blender, `Generator/Tools/buses`). Tərs baxan `manbus` trafikdən çıxarıldı.
  - `bus.js`-də miqyas səhvi düzəldi (KZ 110574 → 111132): avtobus yolları 2–25 m kənarda idi, indi 0,0 m.
  - Yeni fayllar: `BakuLanes.*`, `CarLamps.inl`, `BakuData/busLanes.json`, `Generator/Tools/busLanes.cjs`. `world.js`-dən sonra `busLanes.cjs`-i yenidən işlədin.
  - Ortaq fayllarda dəyişən: `BakuBuses.*`, `BakuMetro.cpp` (`Board`: -nullrhi qoruması), `Generator/Tools/bus.js`, `Baku/Scripts/import_bus.py`, `OXU.md`. `Baku/Content/Autos`-da Bus_*, T_bus_*, MI_bus_* yenilənib.
  - Böyük xəritə təkrarlanmır, kənarında çərçivə var (`BakuHUD`).
- **27.12.2026, 19:15, Claude:** sürüş və trafik canlandırıldı (layihə sahibi sükanı, qaz-əyləci və kameranı bəyənmədi).
  - **Maşın:** güc, tutuş və əyləc artırıldı, sükan dərhal cavab verir. Ölçülüb: Piora 0–100 6,7 s, 100–0 30 m, döngədə 1,1 g; ayrıca B3 90, Q 63, Jiquli 01 (30 kadrda), avtobus və 10 toqquşma.
  - **Küçə maşınları (`BakuTraffic`):** sürücü xasiyyəti, məsafə saxlama, döngədən əvvəl yavaşlama, yolayrıcında yol vermə, kuzovun əyilməsi, dönən ön təkərlər. Ölçü: `-BakuTrafficLog`. Orta 26 km/saat, 1–2 % gözləyir, 15 saniyədə 60 maşından 0–2 cütü bir-birinə dəyir.
  - **Yığılmış oyunda (Codex-in 19:22 yığması) yoxlanıb:** maşında başlama, sürətlənmə (3,5 saniyədə 57 km/saat, əvvəl 42), əyləc, yaxın kamera.
  - **Yoxlanmayıb:** insanın sürməsi, referansla müqayisə.
- **27.12.2026, 18:07, Claude:** oyun `Oyun` qovluğuna yenidən yığıldı (Codex-in 14:57-yə qədərki şəhəri və Chaos Vehicles maşını birlikdə). Yoxlanıb: 9 görünüşdə 128–157 fps (1920×1080), oyunun maşında başlaması, sürət yığması, əyləc.
  - **Codex üçün:** yeni şəhərdə (486; 2215) yaxınlığında ikinci mərtəbənin pəncərə çərçivələri pəncərələrdən yarım mərtəbə yuxarıdadır (`Shots/q_qirmizi.png`). Səbəbini yoxlamamışam. (330; 2430) yaxınlığında bəzi balkon məhəccərləri divarın üstündə yastı görünür (`Shots/q_bina1.png`). `Shots/glb_2305.png` şəklinin solunda uzaqdan rəngli zolaqlı üçbucaq kimi görünən bina var, yaxından görünmür.
  - Oyunun qrafikalı `-game` rejimi (`shots.ps1`, `start.ps1`) indiki yaddaşla açılmır (hədd 32 GB). Şəkil üçün `game.ps1`, sürüş üçün `-nullrhi` işlədin.
- **27.12.2026, Claude:** maşın sistemi `D:\BakuUnreal` qovluğuna gətirildi (commit olunmamış dəyişiklik kimi, Codex-in `codex/baku-glb` branch-inin üstünə). Codex-in faylları dəyişməyib. Eyni kod `feature/vehicle-gameplay` branch-ində də saxlanılır (`771747f`). `main`-ə birləşdirilməyib. `-nullrhi` ilə çökmə (`ABakuBuses::Sign`) bununla düzəlir.
- **27.12.2026, Claude:** maşın sistemi Chaos Vehicles üzərindədir (branch `feature/vehicle-gameplay`, `main`-ə birləşdirilməyib).
  - **Yoxlanıb:** 11 model test meydanında (0–100, əyləc, döngə, geri, əl əyləci), "Onluq" 30 və 60 kadrda, "Onluq", E90 və KamAZ toqquşmada; şəhərdə 921 m trafikdə toqquşmasız; oyunun maşında başlaması, spidometr, yaxın kamera.
  - **Yoxlanmayıb:** klaviatura və qeympadla insan sürüşü, uzaq və kapot kamerası, maşından düşmək (yeni aktor istiqaməti ilə), oyunçunun küçə maşınına vurması, gecə, yığılmış versiya.
  - **Ortaq fayllarda dəyişən:** `Baku.uproject` (ChaosVehiclesPlugin), `Baku.Build.cs` (ChaosVehicles, ChaosVehiclesCore), `DefaultEngine.ini` (fizika alt addımları: 12 ms, ən çoxu 5), `BakuBuses.cpp` (`Sign`: -nullrhi qoruması), `BakuScatter.cpp` (yalnız `ABakuDriveTest`), `OXU.md`.
  - **Diqqət, maşın aktorunun burnu dəyişib:** əvvəl +Y idi, indi +X-dir. Maşın yaradanda `ABakuCar::Stand(model duruşu)` işlədin, istiqamət üçün `Nose()`.
  - **Təkərlər yalnız `ECC_WorldStatic` cisimlərə toxunur.** Yol və körpülər `BlockAll` profili ilə qalmalıdır.
- **27.12.2026, Claude:** layihə analiz olundu, `feature/vehicle-gameplay` branch-i və ayrıca qovluq yaradıldı. Chaos Vehicles sisteminə başlanıb. Planlaşdırılan ortaq dəyişikliklər: `Baku.uproject` (ChaosVehiclesPlugin), `Baku.Build.cs` (`ChaosVehicles`), `DefaultEngine.ini` (fizikanın alt addımları).
- **27.12.2026, Claude:** oyunun yığılmış versiyası (`Oyun`) 27.12, 02:25 vəziyyətidir, Codex-in 00:18-ə qədərki işi içindədir. Gündüz 86–113, gecə 73–101 fps (RTX 3060 Laptop).
