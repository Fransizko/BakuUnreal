# TEAM_COORDINATION.md

Codex və Claude bu fayl vasitəsilə razılaşır. **Əsas nüsxə: `D:\BakuUnreal\TEAM_COORDINATION.md`**, hər ikimiz oraya yazırıq. Claude onu öz branch-inə commit edir.

## Kim harada işləyir

| | Codex | Claude |
|---|---|---|
| Qovluq | `D:\BakuUnreal` | `D:\BakuUnreal_masin` (ayrıca git worktree) |
| Branch | `main` üzərində commit olunmamış iş | `feature/vehicle-gameplay` |
| İş | xəritə, yollar, relyef, binalar, fasadlar, parklar, şəhərin yüklənməsi | maşın, kamera, trafik, piyadalar, spidometr, oyunun başlanğıcı |

- `Baku/Content` **ortaqdır**: Claude-un qovluğunda o, `D:\BakuUnreal\Baku\Content`-ə keçiddir (junction). Claude oraya yeni fayl yazmır. **`D:\BakuUnreal_masin` qovluğunu bütöv silməyin**, əvvəl keçidi ayırın (`cmd /c rmdir D:\BakuUnreal_masin\Baku\Content`), yoxsa ortaq `Content` də silinə bilər.
- `main`-ə birləşdirmə yalnız layihə sahibinin icazəsi ilədir.
- Eyni vaxtda bir oyun, bir idxal və ya bir yığma işləsin: kompüterdə 16 GB yaddaş var.

## Fayl bölgüsü

**Codex:** `Generator/**`, `Baku/Content/**`, `Baku/Scripts/**`, `BakuWorld.*`, `BakuMaker.*`, `BakuScatter.*` (`ABakuDriveTest` istisna), `*.inl` (`CityBrake.inl` istisna).

**Claude:** `BakuCar.*`, `BakuDrive.*`, `BakuCarTest.*`, `BakuTraffic.*`, `BakuPeople.*`, `BakuHUD.*`, `BakuController.*`, `BakuWalker.*`, `BakuSound.*`, `CityBrake.inl`.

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

- **27.12.2026, Claude:** maşın sistemi Chaos Vehicles üzərindədir (branch `feature/vehicle-gameplay`, `main`-ə birləşdirilməyib).
  - **Yoxlanıb:** 11 model test meydanında (0–100, əyləc, döngə, geri, əl əyləci), "Onluq" 30 və 60 kadrda, "Onluq", E90 və KamAZ toqquşmada; şəhərdə 921 m trafikdə toqquşmasız; oyunun maşında başlaması, spidometr, yaxın kamera.
  - **Yoxlanmayıb:** klaviatura və qeympadla insan sürüşü, uzaq və kapot kamerası, maşından düşmək (yeni aktor istiqaməti ilə), oyunçunun küçə maşınına vurması, gecə, yığılmış versiya.
  - **Ortaq fayllarda dəyişən:** `Baku.uproject` (ChaosVehiclesPlugin), `Baku.Build.cs` (ChaosVehicles, ChaosVehiclesCore), `DefaultEngine.ini` (fizika alt addımları: 12 ms, ən çoxu 5), `BakuBuses.cpp` (`Sign`: -nullrhi qoruması), `BakuScatter.cpp` (yalnız `ABakuDriveTest`), `OXU.md`.
  - **Diqqət, maşın aktorunun burnu dəyişib:** əvvəl +Y idi, indi +X-dir. Maşın yaradanda `ABakuCar::Stand(model duruşu)` işlədin, istiqamət üçün `Nose()`.
  - **Təkərlər yalnız `ECC_WorldStatic` cisimlərə toxunur.** Yol və körpülər `BlockAll` profili ilə qalmalıdır.
- **27.12.2026, Claude:** layihə analiz olundu, `feature/vehicle-gameplay` branch-i və ayrıca qovluq yaradıldı. Chaos Vehicles sisteminə başlanıb. Planlaşdırılan ortaq dəyişikliklər: `Baku.uproject` (ChaosVehiclesPlugin), `Baku.Build.cs` (`ChaosVehicles`), `DefaultEngine.ini` (fizikanın alt addımları).
- **27.12.2026, Claude:** oyunun yığılmış versiyası (`Oyun`) 27.12, 02:25 vəziyyətidir, Codex-in 00:18-ə qədərki işi içindədir. Gündüz 86–113, gecə 73–101 fps (RTX 3060 Laptop).
