# Baku

Unity 6000.7.1f1, URP. İlk açılışda səhnə və materiallar avtomatik yaradılır (`Baku > Setup project` ilə təkrarlamaq olar). Sonra `Assets/Baku/Baku.unity` səhnəsində Play.

**İdarə:** WASD / oxlar, siçan, Shift qaçmaq, Space tullanmaq / əl əyləci, E maşına min-düş və qapıdan gir-çıx, R yola qayıt, N gündüz / axşam / gecə, Esc siçanı burax.

**Yenidən qurmaq (Node.js lazımdır, `Tools` qovluğunda):**
- `node build_city.js` şəhər, `node textures.js` fasadlar, `node import-cars.mjs` maşınlar, `node props.js` ağac, lampa və skamyalar
- `data/signs/make.ps1` mağaza lövhələri və nömrə nişanları
- `node names.js`, sonra `data/signs/names.ps1`: xəritədəki real adlardan lövhələr
- Sonra Unity-də `Baku > Refresh assets`

**Windows üçün yığmaq:** `Baku > Build Windows` → `Build/Baku.exe`

## Məlumat mənbələri
- Xəritə: © OpenStreetMap contributors, ODbL (https://www.openstreetmap.org/copyright). Oyunda göstərilməlidir. Dəyişdirilmiş xəritə bazasını yayarkən ODbL şərtlərinə baxın.
- Relyef: Mapzen Terrain Tiles (AWS Open Data). Mənbələrin siyahısı: https://github.com/tilezen/joerd/blob/master/docs/attribution.md
- Binalar: Overture Maps Foundation, Microsoft ML Buildings (ODbL), buraxılış 2026-12-16.0. Peyk şəklindən çıxarılmış binaların hündürlüyü və fasadı təxminidir.
- Məşhur binaların modelləri `Tools/landmarks.js` faylındadır, formaları sadələşdirilib.
- Bina hündürlükləri: 3D-GloBFP (Che və b., 2024), CC BY 4.0, https://doi.org/10.5281/zenodo.15487006. Peyk əsaslı təxmindir, burada mərtəbə sayı məlum binalara görə azaldılıb. Mənbə göstərilməlidir.
- İnsan modelləri və animasiyalar: Microsoft Rocketbox, MIT (`Assets/Baku/People/LICENSE-Microsoft-Rocketbox.txt`)
- Asfalt, daş, ot və səma: Poly Haven, CC0
- Ağaclar və fasadlar layihə üçün yaradılıb. Avtomobil modellərinin müəllifləri, CC BY 4.0 mənbələri və dəyişikliklər `Assets/StreamingAssets/VehicleCredits.txt` faylındadır. Bu faylı oyunla birlikdə saxlayın.
- GLB oxumaq və poliqon sayını azaltmaq üçün meshoptimizer (MIT), damları üçbucaqlara bölmək üçün Earcut 2.2.4 (ISC) istifadə edilir. Lisenziyalar `Tools/vendor` qovluğundadır.

## Xəritə və nəqliyyat

Başlanğıc maşını BMW M4 Competition-dır. Škoda Octavia Combi, Chevrolet Caprice Classic və Aston Martin DB5 də idarə olunur. Mercedes-Benz Citaro II avtobusu trafikdədir. Maşına yaxınlaşın və E düyməsinə basın. Düşmək üçün maşını saxlayın və E düyməsinə basın.

Xəritə 40.322–40.382° şimal, 49.809–49.8655° şərq sərhədlərini əhatə edir. Yol örtüyü, sürət, səkilər və zolaqlar üçün mövcud OSM teqləri əsas götürülür. Məlumat olmayan yerlərdə təxmini material və ölçülər seçilir. Körpü və tunellərin şaquli profili, bina fasadları və bəzi yolayrıcları sadələşdirilib.

İstifadəsinə icazə verilən ortofotoları əlavə etmək üçün `Tools/data/ortho` qovluğuna şimal yuxarı olmaqla EPSG:4326 sistemində 8 bitlik RGB və ya RGBA PNG yerləşdirin. Hər PNG üçün eyni adlı JSON faylında sərhədləri cənub, qərb, şimal, şərq sırası ilə göstərin. Nümunə aşağıdadır.

```json
{"bounds":[40.322,49.809,40.382,49.8655],"source":"Mənbə və lisenziya"}
```

`node Tools/build_city.js` şəkilləri ad sırası ilə yer teksturasına və mini xəritəyə yerləşdirir. Şəffaf piksel əvvəlki örtüyü saxlayır. Bu üsul şaquli fasad fotoşəkillərini əvəz etmir. Foto mənbəyinin tələb etdiyi müəllif məlumatlarını oyunun kreditlərinə əlavə edin.

Layihə qovluğunda `node Tools/verify.mjs` ilə modelləri, yol şəbəkəsini və tekstura koordinatlarını yoxlayın.

## Alınan modeldən binalar

Alov Qüllələri, Kristal Zal, Bakı Gözü, Teleqüllə, Prezident Aparatı, Four Seasons və Dövlət Təhlükəsizliyi Xidməti CGTrader-dən alınmış "baku-3d-map" modelindəndir. Ölçü və yerləri OSM konturlarına uyğunlaşdırılıb. Hazır obyekt `Assets/Baku/Resources/Landmarks.prefab` faylıdır, `Baku > Rebuild purchased landmarks` onu `Tools/data/purchased` qovluğundan yenidən yaradır.

`Tools/purchased.js` siyahısı generatorun bu binaları ikinci dəfə qurmasının qarşısını alır. Milli Məclis, Dəniz Mall və Su İdmanı Sarayı alınan modeldən deyil, `Tools/landmarks.js` faylında qurulur.

## Yer və yollar

- `Tools/grade.js` yolların altını eninə düz edir, uzununa mailliyi hamarlayır. Yollar, səkilər və binalar bu yerə oturur.
- `Tools/pads.js` böyük binaların altını düzləyir. Yolun eni real binalar arasındakı məsafədən çox olmur.
- `Tools/flagsquare.js` Dövlət Bayrağı Meydanını qurur: plan OSM-dəndir, hündürlüklər foto və kölgələrə görə təxminidir. Hərflərin forması `Tools/data/signs/letters.ps1`, daş teksturası `Tools/flagtextures.js` ilə yaradılır.

## Gecə rejimi

`Assets/Baku/Scripts/DayNight.cs` səmanı, pəncərələri, küçə lampalarını, faraları və məşhur binaların işığını idarə edir. Şeyderlər `Assets/Baku/Resources/Night` qovluğundadır. Yeni işıqlanan material əlavə etsəniz, `Baku > Prepare night materials` işlədin ki, exe-də də yansın.

## Binalar, meydanlar və girişlər

- `Tools/sites.js` Hökumət Evi, Kukla Teatrı, Filarmoniya və Park Bulvarı həndəsə kimi qurur. Planlar OSM-dəndir, fasad detalları fotolara görə təxminidir.
- `Tools/plaza.js` Fəvvarələr meydanını, piyada Nizami küçəsini, bulvarı və Alov Qüllələrinin girişlərini qurur. Naxışlı daş, şüşə və gül teksturaları `Tools/sitetextures.js` ilə yaranır.
- Yoxuşdakı binaların birinci mərtəbəsi yanındakı ən hündür küçənin səviyyəsindədir (`streetLevel`, `Tools/build_city.js`), aşağı tərəfdə daş kürsü görünür.
- `Assets/Baku/Scripts/Doors.cs`: qapıda E içəri, çıxışda E çölə. Qapıların siyahısı `cityinfo.json` faylındakı `doors` hissəsidir.
- Yol, bina və yarpaq şeyderləri `Assets/Baku/Shaders` qovluğundadır.

## Neftçilər prospekti və işıq

- `Tools/avenue.js` Four Seasons ilə Hilton arasındakı evləri ev nömrəsinə görə qurur. Planlar OSM-dən, fasadlar Wikimedia Commons fotolarına baxaraq təxminidir. Fotoların özü oyunda istifadə olunmur.
- `Tools/skylight.js` göy işığını şəhər üçün qabaqcadan hesablayır. `build_city.js`-dən sonra həmişə onu da işə salın: `node skylight.js`.
- Rənglər və parıltı `Assets/Baku/Editor/BakuGraphics.cs` faylındadır.
- Azadlıq meydanındakı müvəqqəti Formula 1 tikililəri qəsdən qurulmur (`PITS`, `Tools/build_city.js`).

## Bayıl, otellər və mərkəz (24 dekabr)

- `Tools/streetModels.js`, `innerBayil.js`, `bakuDetails.js`: Real Market, Bublik, Sabah Residence, Qafur Məmmədov parkı, 28 May metrosu, 28 Mall, vağzal.
- `Tools/hotels.js`: JW Marriott, Hilton və Sabah-ın dalğalı balkonları. `Tools/civic.js`: İsmailiyyə, Opera, Sabunçu vağzalı, Şəhər İcra Hakimiyyəti.
- `Tools/dress.js`: mərkəzdəki adi evlərin həcmli fasadı, digər rayonlarda balkonlar və blok girişləri. Bunlar ümumi üslubdadır, hər evin dəqiq surəti deyil.
- `Tools/props.js`: ağaclar. 8 Eldar şamı, 9 zeytun. Google Xəritə və Wikimedia şəkillərinə yalnız baxılıb, oyunda istifadə olunmayıb.

## Satışdan əvvəl yoxlayın
- **Alınan model:** CGTrader lisenziyasının oyunda satışa icazə verdiyini və modelin teksturalarının mənbəyini yoxlayın.
- **Real adlar:** lövhələrdəki mağaza, otel və bank adları OpenStreetMap-dəndir. Əmtəə nişanı olan adlar üçün hüquqi məsləhət alın. Ümumi sözlərə keçmək üçün `Tools/names.js` faylında `REAL_NAMES=false` yazın.
- Avtomobil modelləri üçün müəllif qeydlərini və marka istifadəsini nəşrdən əvvəl nəzərdən keçirin.
- Xəritə mənbəyi: Geofabrik Azərbaycan arxivi (© OpenStreetMap contributors, ODbL).
