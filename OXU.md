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
- Metro: hər stansiyanın öz zalı var. Zalların siyahısı və bəzəyi `metro_stations.js`, ümumi quruluşu `metro.js`, rəngləri `BakuMetro.cpp` (`Looks`) faylındadır. Yeni qatarı (81-765.B) `qatar.js` qurur. Sıra: `node metro.js ; node qatar.js`, sonra `autos.ps1 -mode prep`. Hamısı fotolara baxılıb qurulub, ölçülər təxminidir, divar şəkilləri sadə rəng ləkələridir.
- Küçə, rayon və yer adları, GPS: `BakuGuide.cpp`, məlumat `geo.js`. Metro: 27 stansiya, `BakuMetro.cpp`, `metro.js`.
- **Stadionlar:** `stadiums.js`, teksturalar `stadiumtextures.js`. Sürətli baxış: `node stad_try.js <fayl>.obj bahramov|olympic|heydar` və ya `moremarks.js`-dəki binanın nömrəsi ilə bölgəsi, sonra Blender ilə `malls_look.py`. Heydər Əliyev Mərkəzi: bina `heydar.js` (damın hündürlükləri `ROWS`, dalğaların xətləri `FOLD` cədvəlindədir), panel teksturası `hacSkin`, meydan `hacpark.js`. Küçədəki metro girişlərini oyun özü qoyur (`BakuMetro.cpp`), generatorda ayrıca köşk çəkilmir. Gənclik və Nərimanovun ağacları: `districts.js`.
- **Müasir binalar:** `modern.js` (hər binaya OSM nömrəsi ilə bir funksiya, sadə olanlar `data/modern.json`-da bir sətir). Baxış: `node stad_try.js <tam yol>.obj <nömrə,nömrə> <bölgə>`, sonra Blender ilə `malls_look.py`; `CULL=1` tərs üzləri göstərir (oyunda görünməzlər). Divardakı yazılar `mall_letters.ps1`-dədir. Hündür evlərin üzü `towers.js`, prospekt və həyət ağacları `districts.js` (`PLACES` cədvəli).
- Bölgələrdən sonra `node foot_data.js` işlədin: metro köşkləri yeraltı keçidlərin pillələrindən uzaq durur (`BakuData/kecid.txt`).
- Tunellər: `lows.js`, `under.js`. **Yeraltı piyada keçidləri:** `underpass.js` (yer, dəhliz, pillələr, girişlər, üzlüklər), `undertextures.js` (teksturalar). Sürətli baxış: `node under_try.js <fayl>.obj <keçidin nömrəsi>`, sonra Blender ilə `under_look.py`; o, divarlarda deşik axtarır. Əsl küçə ilə sınamaq üçün `BAKU_UNDER_DUMP=<yol>` ilə bölgəni bir dəfə işlədin (`build_city.js` faylları yazıb dayanır), sonra dəyişəni silin. Oyunda gəzinti yoxlaması: `-BakuWalk -BakuPath=<fayl>`, yollar bölgələrin `out/foot.json` faylındadır. Məscidlər, Atəşgah, qüllələr: `sacred.js`. Sea Breeze: `resort.js` (əsl şəkillərə görə).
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

## Avtobus modelləri və marşrutlar

- Modellər Blender 5.3 ilə yığılır, istifadəçinin verdiyi fotolara görə. Boya: `Generator/Tools/buses/boya.ps1`. Kuzov: `blender.exe -b -P Generator/Tools/buses/avtobus.py -- bakubus -yaz` (`faiqoglu`, `sade`). Şəkil: sonuna `ad.png` yazın, `BAX=sol,sag,arxa,ust`.
- Unreal-a köçürmə: `Baku/Scripts/import_bus.py`.
- Marşrutlar: `node --max-old-space-size=6000 Generator/Tools/bus.js` → `BakuData/bus.json`. Hansı nömrə hansı şirkətindir: `Generator/Tools/buses/dasiyicilar.json` (AYNA-nın rəsmi siyahısı, 27.12.2026). Sumqayıtın şəhər xətləri ayrıdır.
- Zavod nişanları (BMC, ISUZU) və real reklamlar bilərəkdən qoyulmayıb.

## Avtobus zolaqları və küçə hərəkəti

- Zolaqların yeri realdır: OpenStreetMap-də `lanes:bus`, `busway`, `bus:lanes` yazıları. `node --max-old-space-size=6000 Generator/Tools/busLanes.cjs` onları `BakuData/busLanes.json` faylına yazır (45 km). `world.js`-dən sonra yenidən işlədin.
- `BakuLanes.*`: zolağın çəkilməsi (Füzuli küçəsinin fotosuna görə: ağ bütöv xətt, BUS yazısı) və hər zolağın yeri (`Offset`). Maşınlar `Lane` 0-dan sola, avtobuslar `Lane` -1.
- Küçələrin istiqaməti xəritədəndir, 621 min hissə OSM ilə tutuşdurulub, uyğunsuzluq yoxdur.
- `CarLamps.inl`: arxa və ön işıqların yeri maşın modellərindən götürülüb.
- Yoxlama: `drive.ps1 -extra "-nullrhi -BakuTrafficLog -DriveAt=457_1330 -BakuClock=12:00"`: orta sürət, sərt dönmə, avtobus zolağına girən maşınların payı.

## Yoxlama və düzəliş alətləri

- **Yol və bina səhvləri (oyunu açmadan):** `BAKU_AUDIT=D:/BakuUnreal/Logs/audit BAKU_AUDIT_ONLY=1 BAKU_REGION=<bölgə> node Generator/Tools/build_city.js`: yola girən binalar, yoldakı dirək və qutular, bir-birinin içindəki evlər (`audit.js`).
- **Tək əşyanı köçürmək** (dayanacaq, skamya, dirək): `powershell -File try.ps1 -s import_prop.py -more "shelter"`. Model `Export/Prop_<ad>.gltf` faylından gəlir, materiallar olduğu kimi qalır.
- **Yolun üstündə qalan şeylər:** `node Generator/Tools/road_check.js <Export> <bölgə> <qovluq>`. Estakada və keçidlər siyahıya yanlış düşə bilər, əvvəl şəklə baxın.
- **Avtomatik düzəliş (`mend.js`):** dirəkləri və qutuları yolun kənarına çəkir, binanın içindən keçən yola tağ açır. `build_city.js` özü çağırır.
- **Mallar:** `malls.js` (Dəniz Mall), `portbaku.js` (Port Baku mall və üç qüllə), `portbaku2.js` (ikinci bina, Tower 1 və 2, arxadakı daş bina), `crescent.js` (Crescent Mall, iki qüllə, otel). Ümumi alətlər: `mallkit.js` (divar, pəncərə, balkon, əyri fasad, hərf, şüşə qüllə), teksturalar: `node malltextures.js`, hərflərin konturu: `mall_letters.ps1`. Tez baxış (təxminən 5 saniyə): `node malls_try.js out.obj <OSM nömrələri>`, sonra Blender ilə `malls_look.py -- out.obj ad x,h,z,hx,hh,hz,linza` (axşam: `NIGHT=1`).
- **Yeni üzlük materialı əlavə etmək:** adı `build_city.js` (`M`), `CityLoader.cs` (`MaterialNames`) və `export_gltf.js` (`OWN`) siyahılarına yazın. `far` uzaqdan görünən hazır şəkildir, `city` şüşədə ətraf binaların əksinin gücüdür (`surfaces.py`, `City`).
- **HUD və xəritə:** `BakuHUD.cpp`. Şəkilləri `ui_art.ps1`, xəritənin fonunu `map_ui.js`, binaların konturlarını `prints.js` (`BakuData/prints.bin`) hazırlayır, layihəyə `try.ps1 -s import_ui.py` gətirir. Bina dəyişəndə `prints.js`-i, `sky_full.js`-dən sonra `map_ui.js`-i yenidən işlədin.
- **`streetDetail.cjs`, `centerEdges.cjs`, `busLanes.cjs` layihənin əsas qovluğundan işlədilməlidir**, `Generator/Tools` içindən yox: orada faylı tapmır.
- **Bütün maşınların şəkli:** `shots.ps1 -list masin2 -extra "-BakuParade -QuickShots"`.
- **Çıxarılmış maşınlar:** siyahı `autos_data.js` faylının əvvəlindədir. `manbus` siyahıda qalmalıdır: avtobuslar onun təkərindən istifadə edir.

## Sea Breeze, dəniz və bulvar

- **Sea Breeze:** nəyin harada olduğu `seabreezePlan.js` faylındadır (oyun metrləri, hər sətir bir ev, hovuz və ya çətir cərgəsi), görünüşü `seabreeze.js` çəkir. Bölgələr: `29_94`, `49_94`. Tikilməmiş binalar beton karkas kimi qalır, xəritədə də belədir.
- **Çimərlik:** `beach.js` qumlu sahilin yerini suya doğru maili edir. Sea Breeze-də su xəritədəki sahil xəttindən geri çəkilib (`exports.retreat`).
- **Dəniz:** `BakuSea.*` kameranın altında su şəbəkəsi qurur, dalğanı və köpüyü `M_BakuWater` verir (`Baku/Scripts/sea.py`). Sahilə məsafə xəritəsi: `node --max-old-space-size=5000 Generator/Tools/sea_full.js`, sonra `try.ps1 -s sea.py`. Xəritədəki köhnə düz səthi oyun gizlədir.
- **Hava:** Esc menyusunda "Hava" (Günəşli, Yağışdan sonra) və "Sürətdə bulanıqlıq" seçilir. Buludlu səma şəkli öz hesablamamızdır: `node Generator/Tools/sky/server.js`, sonra brauzerdə `http://127.0.0.1:8791/?look=day&w=4096&h=1024&spp=10&tile=128&iso=.3&el=18&save=day` (axşam üçün `look=dusk&save=dusk`), sonra `node Generator/Tools/sky/exr.js day Export/Textures/skyRain.exr` (axşam: `dusk`, `skyRainDusk.exr`). Oyuna köçürmək: `try.ps1 -s rain.py -more "sky wet" -limit 540`. Yaş səth `surfaces.py` faylında `WET` hissəsidir. İşığın rəqəmləri `BakuTraffic.cpp`-də `KNOB` sətirlərindədir, oyunun konsolunda `Baku.Sun`, `Baku.Light` və başqaları ilə dərhal dəyişib baxmaq olur. Test üçün `-Hava=0` və `-Hava=1`.
- **Bulvar:** `boulevard.js` (Kiçik Venesiya, Mirvari, paraşüt qülləsi, fəvvarələr, karusellər, körpülər, suya enən pillələr), bölgə `m11_m23`.
- **Tez şəkil (oyunu açmadan):** görünüşləri `Logs/look.json` faylına yazın, sonra `try.ps1 -s sea_look.py`. Ağac, insan və fənər görünmür.

## Maşın sürüşü (Chaos Vehicles)

- W və ya RT qaz verir. S və ya LT əvvəl əyləci sıxır, dayanandan sonra basılı qalarsa geri ötürməyə keçir. Qeympadın sol çubuğu maşında yalnız sükanı idarə edir.
- Sol Shift və ya RB ilə geri ötürməyə keçmədən dayanmaq olur. Qazla eyni vaxtda basıldıqda əyləc üstünlük alır. Space və ya A əl əyləcidir.
- B düyməsini (qeympadda sağ üz düyməsini) basılı saxlayanda kamera arxaya baxır. V və ya sağ çubuğa basmaq yaxın, uzaq və kapot görünüşlərini dəyişir.


- `BakuDrive.*`: mühərrik, ötürücü, asqı, təkər tutuşu. Ölçülər modeldən gəlir (`BakuData/cars.json`: kütlə, güc, təkər, oxlar). Çəkən ox və ABS olmayan köhnə maşınlar faylın əvvəlindəki siyahılardadır.
- `BakuCar.*`: pedal, sükan, kamera, işıqlar. Maşın aktorunun burnu +X-dir, modellərin burnu +Y, çevirmə `ABakuCar::Stand`.
- Oyun maşında başlayır (`ABakuWalker::StartInCar`): sonuncu yer və sonuncu maşın yadda qalır. Piyada başlamaq: `-BakuOnFoot`, başqa maşın: `-StartCar=e90`.
- **İdarə:** W/S qaz və əyləc, A/D sükan, Space əl əyləci, V kamera (yaxın, uzaq, kapot), R boş yerə qoy, H siqnal, E düş.
- **Yoxlama:** `car.ps1 -model 29` (şəkilsiz, 0–100, əyləc, döngə, toqquşma), `start.ps1` (oyunun başlanğıcı), `drive.ps1 -extra "-nullrhi -DriveTime=55"` (trafikdə sürüş). Oynamaq: `Oyna.bat`.

## Yoxlama
- `blender -b -P Generator/Tools/look3d.py -- ad,x,hündürlük,z,hədəf_x,hədəf_h,hədəf_z`: hazır bölgənin şəkli, Unreal açmadan (`Shots/bax`).
- `metro.ps1`: metro səfəri və 27 zal. Yığılmış oyunda yalnız zallar: `-BakuMetroTest -MetroHalls` (`Shots/metro_h<n>a.png`, `metro_h<n>b.png`). Unreal-sız baxış: `metro_see.py`.
- `bash autos_all.sh` (`Generator/Tools`): bütün maşınları yenidən hazırlayır. `node autos_check.js`: hər maşının yaxın şəkli və təkərlə salonda qalan deşiklərin faizi. Təkərlərin protektoru, içi və əyləc diski `wheel_make.js` faylındadır, tək maşına aid düzəlişlər `data/cars/fix.js` faylında. `node Generator/Tools/stale.js`: layihədə artıq qalan parçalar.
- `node Generator/Tools/surface_check.js Export across <bölgə>`: yolda 5 sm-dən hündür pillələri sayır.
- `car.ps1 -model 10 -fps 60`: maşının sürülməsini ölçür (qaz, əyləc, döngə, səki). `drive.ps1 -extra "-DriveKmh=130"`: şəhərdə özü sürür.
- `shots.ps1 -list <ad>`: şəkil və sürət (`Shots/<ad>.txt`). `walk.ps1`: yer və divar. `drive.ps1`: sürmə. `node views.js <ad> "bravo@-46:-2412"`: mağaza qarşısında kamera.
- `bash step.sh [maşın,maşın]`: generatordan sonrakı bütün addımlar ardıcıl (`Logs/step.txt`). `metro_look.py`, `rooms_try.js`: zallara və otaqlara Unreal-sız baxış. Loglar `Logs` qovluğundadır. İşləyən idxalı `stop_mine.ps1` dayandırır.

### Sürət və video yaddaş

- Keyfiyyət səviyyələri: Aşağı, Orta, Yüksək, Ən yüksək, **Ultra**. Video yaddaşı 5,5 GB-dan çox olan kartda standart Ultra-dır: ekran 100 %, incə kölgə, SSGI (işıqlı vitrinlərin işığı yerə düşür), dəqiq əkslər, uzaqdan görünən ağaclar. Kart 60 kadrı saxlaya bilməyəndə ekran dəqiqliyi özü 70 %-ə qədər enir, yer açılanda qayıdır (`ABakuController::Fit`). RTX 3060 Laptop-da 1920×1080: Port Baku qarşısında gündüz 76, gecə 75–82 kadr. Sınaq üçün: `-BakuQuality=4`.
- Zəif kartda standart "Yüksək"dir (ekran 80 %). Yaddaşı 7,5 GB-dan az olan kartda "Ən yüksək" də 80 % ekranla və yüngül kölgə ilə çəkilir.
- Kart dolanda Windows resursları yavaş yaddaşa köçürür və kadr 100-dən 20-yə düşüb qalır. Buna görə oyun hər yarım saniyədə boş yerə baxır (`BakuVideo.cpp`, `ABakuController::Fit`): yer azalanda əvvəl teksturaları (300 MB-a qədər), sonra ekranı (60 %-ə qədər) kiçildir, yer açılanda qaytarır. `speed.txt` bu rəqəmləri yazır.
- Uzaq yerə keçəndə əvvəlki məhəllə kartdan əvvəl çıxarılır, sonra yenisi yüklənir (`BakuWorld.cpp`, `Rush`). Xırda detallar (karniz, məhəccər, lövhə) yalnız 340 m-dən yaxında yüklənir.
- Yığılmış oyunu ölçmək: `game.ps1 -list h7 -extra "-BakuQuality=3"` (gündüz, altı uzaq keçid), `h8` və `-BakuPart=2` (gecə).
- Maşınların rəngsiz hissələri (`M_AutoSolid`): saxlanan rəng ekran rəngidir, materialda `pow(C,2.2)` ilə çevrilir. Çevrilməyəndə təkər boz görünür.
- `drive.ps1 -extra "-DriveAt=330_1010 -DriveTo=genclik -DriveTime=80"`: GPS ilə sürür, qeyddə nəyə dəydiyini yazır (`BAKU hit`).

## Şəhər daxilində küçələr

Şəhərin dükanları və dirəkləri yenidən ixrac olunanda yığımdan əvvəl bu iki əmri layihənin kök qovluğundan işlədin.

- `node Generator/Tools/coreShops.cjs` yerli `fronts.json` və `Fine` həndəsəsində vitrinin üstünü tapır. Mövcud örtüyə rast gələndə həmin vitrini buraxır. Nəticələr `CoreShops.inl` və `UrbanZones.inl` fayllarıdır.
- `node Generator/Tools/coreLantern.cjs` qoşa küçə fənərinin hissələrini `CoreLantern.inl` faylına yazır. Fənərlərin yeri və ölçüsü oyun zamanı mövcud dirəklərdən götürülür.

`CoreLamp` qoşa fənərlərin yerini seçir. `Urban` daş dayaqları, yaşayış binalarının çərçivələrini və küçə mebelini şəhər daxilində məhdudlaşdırır. `center_street.py` materialların zonalar arasında tədricən keçidini hesablayır. Vitrinləri və sahə sərhədlərini yenilədikdən sonra aşağıdakı generatorları işə salın.

## Yaxın küçə detalları

Şəhəri yenidən ixrac etdikdən sonra layihənin kök qovluğunda işlədin.

1. `node Generator/Tools/centerEdges.cjs` mərkəzin bordürlərini, sahil haşiyəsini və Niyazi küçəsinin məhəccərlərini hesablayır.
2. `node Generator/Tools/streetDetail.cjs` yerli `Export/R` fayllarındakı şüşə, fasad, bordür və sahil səthlərindən `Baku/Content/BakuData/streetDetail.bin` yaradır. Mərkəzdə əvvəlki bordür və sahil hissələrini təkrarlamır. Bayılın ayrılmış sahəsi buraxılır.
   Fasadın tekstura koordinatları pəncərə altlıqlarının, tağların, lodjiya panellərinin və mərtəbə kəmərlərinin yerini müəyyən edir. `node Generator/Tools/streetDetail.cjs --audit` ikilik faylı dəyişmədən `Logs/CityCoverage.json` hesabatını yeniləyir. `steepArea` meyli 20%-dən çox olan asfalt üçbucaqlarının üfüqi proyeksiyasını kvadratmetrlə göstərir.
3. `node Generator/Tools/checkStreetDetail.cjs` hüceyrə ünvanlarını, koordinatları və ölçüləri yoxlayır.
   Şəhər daxilindəki detallar üçün ardıcıl olaraq `node Generator/Tools/urbanFurniture.cjs`, `node Generator/Tools/urbanGlazing.cjs` və `node Generator/Tools/checkUrban.cjs` əmrlərini işlədin. Vitrinləri və materialları yeniləyərkən eyni `urbanZones.json` faylından istifadə edilir. Bunlar vizual detallar üçün təxmini iş sahələridir. İnzibati sərhədləri göstərmir. İçərişəhərin daş haşiyələri `UrbanCoping.inl` faylında saxlanılır. Dəniz Mall və Park Bulvarın mövcud toru dəyişdikdə şüşə panellərin sırasını yenidən yoxlayın.
4. Avtomobil modelləri dəyişibsə, `node Generator/Tools/cityBrake.cjs` ilə əyləc işıqlarının mövqelərini yeniləyin. Sonra `build.ps1` ilə yığın.
5. Materialları yeniləmək üçün oyun bağlı ikən Unreal 5.9-un `UnrealEditor-Cmd.exe` proqramına layihənin yolunu, `-run=pythonscript`, `-script=` ilə `Generator/Tools/center_street.py` faylının tam yolunu və `-nullrhi -unattended` ötürün.

6. Mərkəzi bulvarın su materialını yeniləmək üçün skript yolunu `Baku/Scripts/bayil_water.py` ilə, `-nullrhi` parametrini isə `-AllowCommandletRendering -RenderOffscreen` ilə əvəz edib əmri təkrarlayın. Skript `Baku/Scripts/surfaces.py` faylından dəniz materialını oxuyur. Sahil xətti və dalğaların istiqaməti saxlanır.

Oyun yaxınlıqdakı 80 metrlik hüceyrələri oxuyur. Kodla birlikdə yenilənmiş materiallar və ikilik fayl da şəxsi BakuContent anbarından paylanmalıdır.

## Məlumat və lisenziya
- Xəritə © OpenStreetMap contributors (ODbL), oyunda göstərilməlidir. Digər mənbələr `Generator/README.md` faylındadır.
- Maşınlar CC BY 4.0 (`Generator/Assets/StreamingAssets/VehicleCredits.txt`), insanlar Microsoft Rocketbox (MIT).
- Mağaza və şəbəkə adları, rəngləri real ticarət nişanlarıdır. Oyunu satmazdan əvvəl icazə alın və ya `names.js` faylında `REAL_NAMES=false` edin.
- **Yeni material əlavə edəndə** mərkəz bölgəsini də ixrac edin (`BAKU_REGION=m11_m23`, `export_gltf.js`): materialların siyahısı (`Export/Data/materials.json`) yalnız onunla yazılır. Yoxsa yeni səthlər oyunda qara damalı görünür. Artıq köçürülmüş parçalar `Baku/Saved/World/part*.json` siyahısından silinməlidir ki, yenidən yığılsın.
