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
| `setup.ps1` | Git-də olmayan hər şeyi endirib yerinə qoyur: modellər, teksturalar, generatorun məlumatı, istinad fotoları. Yalnız oyunun modelləri üçün: `-YalnizOyun` |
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

- **`Baku/Content`** (təxminən 8 GB model və tekstura) və **`Generator/Tools/data`** (5 GB məlumat, maşın modelləri, istinad fotoları): private `BakuContent` anbarındadır, onları `setup.ps1` endirir.
- **CGTrader-dən alınmış model:** onu yaymaq olmaz. Buna görə 7 yer boş görünür: Alov Qüllələri, Kristal Zal, Bakı Gözü, Teleqüllə, Prezident Aparatı, Four Seasons, DTX. Şəhər generatoru da bu model olmadan sona qədər işləmir.
- Maşın və insanların ilkin modelləri, başqalarının fotoları və generatorun ağır aralıq faylları.

## Mənbələr və lisenziyalar

- Xəritə və avtobus marşrutları: © OpenStreetMap contributors, ODbL.
- Avtobus şirkətləri: hansı nömrəli marşrutun hansı şirkətə aid olması AYNA-nın rəsmi siyahısından (map.ayna.gov.az, 27.12.2026) əl ilə yazılıb. Saytda açıq lisenziya göstərilməyib, ona görə yalnız nömrələr götürülüb.
- Sea Breeze: binaların, hovuzların və çimərliklərin yeri kurortun öz xəritəsinə (pano.seabreezegeo.az, ortofoto © Sea Breeze Group) gözlə baxılaraq qeyd olunub, böyük binaların konturu OpenStreetMap-dəndir. Oradan şəkil, model və ya fayl götürülməyib. Satışdan əvvəl kurortun adı və görünüşü üçün Sea Breeze Group-dan icazə soruşulmalıdır.
- Dəniz Mall: kontur OpenStreetMap-dən, görünüş fotolara baxılaraq (Wikimedia Commons; e-architect.com, memar Chapman Taylor).
- Tofiq Bəhramov stadionu və Bakı Olimpiya Stadionu (`stadiums.js`): çöl konturu, damın içindəki boşluq və meydança OpenStreetMap-dən, görünüş fotolara gözlə baxılaraq (stadiumdb.com, Vikipediya, azertag.az, yapikatalogu.com, c3globe.com, idea.az). Hündürlüklər, tribuna sıralarının sayı və lövhədəki yazı təxminidir. Metropark və Gənclik Mall (`moremarks.js`): konturlar OpenStreetMap-dən, görünüş Yandex Xəritədəki istifadəçi fotolarına, adv.az və pashamalls.az səhifələrinə baxılaraq; Metropark-ın arxa və yan divarlarının fotosu tapılmadı, sadədir. Heydər Əliyev Mərkəzinin meydanı (`hacpark.js`): qazon və yolların forması OpenStreetMap-dən, ağ örtük havadan çəkilmiş fotolara baxılaraq. Heydər Əliyev Mərkəzinin binası (`heydar.js`) sıfırdan qurulub: yeri və istiqaməti OpenStreetMap-dən, hündürlüklər və əyrilər memarın dərc olunmuş fasad və kəsik çertyojlarından gözlə oxunub (ArchDaily, Domus; zirvə +74,10 m, ikinci təpə +42,20 m), görünüş Zaha Hadid Architects, ArchDaily, Architecture Lab və havadan çəkilmiş fotolara baxılaraq. Çertyoj və foto layihəyə daxil edilməyib, ölçülər bir-iki metr fərqlənə bilər, binanın içi yoxdur. Heç bir yerdən şəkil və ya model götürülməyib.
- Dərnəgüldən Həzi Aslanova qədər olan ərazilərin tanınmış binaları (`modern.js`): konturlar OpenStreetMap-dən, görünüş veb-də tapılan fotolara gözlə baxılaraq. ADA Universiteti (ada.edu.az, adafund.az, caspianpost.com), İdman Akademiyası (wsec.edu.az), Rəssamlıq Akademiyası (qebulol.az, photostock.az), Bravo hipermarketləri, Baku Mall, Bakı Tennis Akademiyası, Azərbaycanfilm, Milli Oftalmologiya Mərkəzi, Azərbaycan Texniki Universiteti, Xarici İşlər Nazirliyi, Bakı Dövlət Universiteti, Moskva Ticarət Mərkəzi, Xalqlar Dostluğu bazarı, Azərsu, Bakı Nəqliyyat Agentliyi, Koroğlu meydanının şüşə piramidası (yeri həm də peyk görüntüsündən) və avtobus mərkəzi. Foto, model və ya fayl götürülməyib, hündürlük və ölçülər təxminidir. Hündür yaşayış binalarının üzü (`towers.js`) həmin məhəllələrin fotolarındakı ümumi növlərə görədir, hər binanın öz fotosuna görə deyil. Fotosu tapılmayan yerlər sadə qalıb: Laçın TM (bazarın ümumi görünüşü verilib), Life Center, ABU Arena, Azqranata TM, MegaCity, Globus Center, Xəzər Universitetinin Neftçilər binası.
- Yeraltı piyada keçidləri: yerləri, pilləkənləri və uzunluqları OpenStreetMap-dən, görünüşü fotolara gözlə baxılaraq öz kodumuzla (`underpass.js`) qurulub. president.az açılış fotoları: Dəniz Vağzalı, Sahil metrosu, Azneft, Bayıl bulvarı, Şəfa stadionu, Babək prospekti, Heydər Əliyev prospekti ilə Zəki Məmmədov küçəsi. Kukla teatrı keçidi: tourweek.ru, Mərkəzi Park keçidi: oxu.az, Binəqədi keçidi: binegedi-ih.gov.az. Şəkil və fayl götürülməyib, daş teksturaları, Bayıl keçidinin divarındakı şəhər rəsmi və döşəmə naxışı `undertextures.js`-də çəkilir. Qalan keçidlərin öz fotosu tapılmadı, onlara Bakıda tez-tez rast gəlinən üç ümumi görünüş verilib. Zəki Məmmədov keçidi xəritədə yoxdur, yeri təxminidir (iki küçənin kəsişməsi). Azneft keçidinin günbəzli çıxışı qurulmayıb, çöldən görünüşünün fotosu tapılmadı.
- Port Baku (mall, üç yaşayış qülləsi, ikinci bina, Tower 1 və 2), Crescent Mall, onun arxasındakı iki qüllə və Crescent oteli: konturlar və bəzi hündürlüklər OpenStreetMap-dən, görünüş fotolara gözlə baxılaraq öz kodumuzla qurulub. Baxılan səhifələr: portbakumall.az, azerbaijan.travel, Wikimedia Commons, Broadway Malyan / Foreman Roberts, NW Construction, Chapman Taylor, Timothy Soar, pashamalls.az, president.az, 1news.az, area.az, Yandex Xəritədəki istifadəçi fotoları. Oradan şəkil, model və ya fayl götürülməyib, teksturalar `malltextures.js`-də çəkilir, divardakı böyük şəkil də özümüzündür. Təxmini olanlar: pillələrin dərinliyi, Tower 2-nin hündürlüyü (132 m), Crescent Mall-ın dəniz tərəfinin alçaq hissəsi (fotosu tapılmadı, sadə saxlanıb). Mağaza adları real ticarət nişanlarıdır, satışdan əvvəl icazə lazımdır.
- Metro: stansiyaların içi və 81-765.B qatarı Wikimedia Commons, mirmetro.net və urbanrail.net fotolarına baxılaraq öz kodumuzla çəkilib. Fotolar layihəyə daxil edilməyib, ölçülər təxminidir.
- Dənizkənarı bulvar: yerlər OpenStreetMap-dən, görünüş Wikimedia Commons fotolarına baxılaraq (Baku Boulevard, Venice of Baku, Baku Parachute Tower kateqoriyaları). Fotolar layihəyə daxil edilməyib.
- Binalar: Overture Maps Foundation, Microsoft ML Buildings (ODbL). Hündürlüklər: 3D-GloBFP (CC BY 4.0). Relyef: Mapzen Terrain Tiles.
- Ağacların yeri: Meta / WRI bitki hündürlüyü xəritəsi (CC BY 4.0).
- Maşınlar: CC BY 4.0, müəlliflər `Generator/Assets/StreamingAssets/VehicleCredits.txt` faylındadır. İnsanlar: Microsoft Rocketbox (MIT).
- `Generator/Tools/vendor`: meshoptimizer (MIT), Earcut (ISC).

**Layihənin özü: © 2026 Fransizko, bütün hüquqlar qorunur.** Koda baxmaq olar, amma onu yazılı icazəsiz köçürmək, başqa layihədə istifadə etmək, yaymaq və satmaq qadağandır. Tam mətn: [LICENSE](LICENSE).

### Şəxsi Bakı modelinin qoşulması

Baku_Seher_3D paketindəki Baku.glb və Binalar.json faylları Generator/Tools/data/bakuModel qovluğunda birlikdə saxlanılır. Onları Git-ə əlavə etməyin. Qovluq olmadıqda əvvəlki generator işləyir. Dəyişdirilmiş fayl aşkar edilərsə yığım dayanır.

Generator adi binaların konturunu, həyət boşluqlarını və hündürlüyünü modeldən alır. Hər iki kontur üzrə dözümlülük 1,5 metrdir. Oyun öz materiallarını və relyefini saxlayır. Yola çıxan, uyğun gəlməyən və xüsusi hazırlanmış binalar üçün mövcud qaydalar qalır. Şəhərin ikinci nüsxəsini səhnəyə idxal etməyin. Bayraq Meydanı mövcud generatorla qurulur.

Yoxlama üçün `node Generator/Tools/bakuModel.test.js` işlədin. `node Generator/Tools/bakuModel.js` bölgələri göstərir. OXU.md üzrə həmin bölgələri yenidən yığın və xəritəni idxal edin. Logs/r_*.txt daxilində “Baku.glb matches” sətri bölgədə tətbiq sayını göstərir. Qonşu bölgələrin sərhəd zolaqları üst-üstə düşür. Təkrarsız say üçün hər bölgənin `data/full/regions/<id>/bakuMatches.json` faylındakı nömrələri birləşdirin. Bu siyahı generatorun uyğunlaşdırdığı qeydləri göstərir.

Boş sahəyə bina əlavə olunmazdan əvvəl generator divarları və daxili sahəni yoxlayır. Hər konturun ilk nöqtəsinin aid olduğu bölgədə `bakuCoverage.json` yaranır. Oradakı `matched` uyğunlaşan, `added` yeni yerləşdirilən, `existing` və `touching` mövcud tikili sahəsi ilə kəsişən, `blocked` isə digər maneəyə rast gələn və ya nümunəsi çatmayan konturlardır. `consulate` əvvəlki girişin saxlandığını göstərir. Kəsişmə binanın eyniliyini təsdiq etmir.

Tam mənbə həndəsəsi üçün `node Generator/Tools/bakuSource.js` işlədin, sonra Unreal Engine 5.9-da `Baku/Scripts/baku_model.py` skriptini PythonScript commandlet ilə başladın. Skript bütün bina hissələrini `/Game/World/BakuModel` altında saxlayır. Bakı Kristal Zalı və Dəniz Mall ayrıca divar indeksləri olmadan öz GLB hissələrinə daxildir. Bu qovluq oyun paketinə daxil olur, lakin küçə xəritəsinə ikinci dəfə yerləşdirilmir. Model və çıxış faylları şəxsi iş qovluğunda qalmalıdır.

Mənbə istifadəçinin təqdim etdiyi şəxsi modeldir. Abşeron 1:1 © Bakhtiyar Hasanov, Tedroid. Xəritə © [OpenStreetMap contributors](https://www.openstreetmap.org/copyright) (ODbL 1.0), Overture Maps, 3D-GloBFP, Copernicus, NASA SRTM. Modelin açıq yayım icazəsi təsdiqlənməyib.
