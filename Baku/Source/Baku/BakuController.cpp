#include "BakuController.h"
#include "RHI.h"
#include "Misc/CommandLine.h"
#include "RHIStats.h"
#include "BakuVideo.h"
#include "BakuCar.h"
#include "BakuCity.h"
#include "BakuHUD.h"
#include "BakuMetro.h"
#include "BakuRooms.h"
#include "BakuTraffic.h"
#include "BakuWalker.h"
#include "BakuWorld.h"
#include "Components/InputComponent.h"
#include "GameFramework/GameUserSettings.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"

static const TCHAR* Levels[] = { TEXT("Aşağı"), TEXT("Orta"), TEXT("Yüksək"), TEXT("Ən yüksək"), TEXT("Ultra") }; static const TCHAR* Times[] = { TEXT("Gündüz"), TEXT("Axşam"), TEXT("Gecə") }; static const TCHAR* Skies[] = { TEXT("Günəşli"), TEXT("Yağışdan sonra") };
void ABakuController::BeginPlay() { Super::BeginPlay(); if (!GIsEditor) ConsoleCommand(TEXT("DisableAllScreenMessages")); /* "Preparing Shaders" və başqaları xəritənin üstünə düşürdü */ if (!GConfig || !GConfig->GetInt(TEXT("Baku"), TEXT("Quality"), Quality, GGameUserSettingsIni)) { /* ilk açılış: prosessorun içindəki kartda (öz yaddaşı azdır) oyun aşağı keyfiyyətlə başlayır */ FTextureMemoryStats St; RHIGetTextureMemoryStats(St); const double Mb = St.DedicatedVideoMemory / 1048576.; if (Mb > 0) Quality = Best(Mb); } int32 Look = 0; if (GConfig && (!GConfig->GetInt(TEXT("Baku"), TEXT("Qrafika"), Look, GGameUserSettingsIni) || Look < 1)) { /* Ultra əlavə olunandan sonra ilk açılış: güclü kartda bir dəfə qaldırılır, sonra oyunçunun seçdiyi qalır */ FTextureMemoryStats St; RHIGetTextureMemoryStats(St); const int32 B = Best(St.DedicatedVideoMemory / 1048576.); if (Quality >= 2 && B > Quality) Quality = B; GConfig->SetInt(TEXT("Baku"), TEXT("Qrafika"), 1, GGameUserSettingsIni); GConfig->SetInt(TEXT("Baku"), TEXT("Quality"), Quality, GGameUserSettingsIni); }
	FString F; if (FParse::Value(FCommandLine::Get(), TEXT("BakuQuality="), Quality)) Apply(false); else if (!FParse::Value(FCommandLine::Get(), TEXT("BakuShots="), F)) Apply(false); else Quality = 3; if (FParse::Param(FCommandLine::Get(), TEXT("BakuMenu"))) bMenu = true; }
int32 ABakuController::Best(double Mb) { return Mb < 2500 ? 0 : Mb < 4500 ? 1 : Mb < 5500 ? 2 : 4; }
void ABakuController::Apply(bool bSave)
{
	Quality = FMath::Clamp(Quality, 0, 4); const bool bUltra = Quality == 4; if (auto* S = UGameUserSettings::GetGameUserSettings()) { S->SetOverallScalabilityLevel(FMath::Min(Quality, 3)); S->ApplyNonResolutionSettings(); } const float Screen[] = { 55, 67, 80, 100, 100 };
	// Ultra: işıqlı divarların işığı yerə və maşınlara düşür (SSGI), əkslər və kölgələr daha incədir, ağaclar və fənərlər daha uzaqdan görünür
	for (const TCHAR* K : { bUltra ? TEXT("r.DynamicGlobalIlluminationMethod 2") : TEXT("r.DynamicGlobalIlluminationMethod 0"), bUltra ? TEXT("r.SSGI.Quality 3") : TEXT("r.SSGI.Quality 1"), bUltra ? TEXT("r.SSR.Quality 4") : TEXT("r.SSR.Quality 3"), bUltra ? TEXT("r.TSR.History.ScreenPercentage 200") : TEXT("r.TSR.History.ScreenPercentage 100"), bUltra ? TEXT("r.MaxAnisotropy 16") : TEXT("r.MaxAnisotropy 8"), bUltra ? TEXT("r.ViewDistanceScale 1.35") : TEXT("r.ViewDistanceScale 1"), Quality >= 2 ? TEXT("r.Tonemapper.Sharpen .45") : TEXT("r.Tonemapper.Sharpen 0") }) if (bUltra || Quality >= 2 || FCString::Strstr(K, TEXT("Global")) || FCString::Strstr(K, TEXT("Sharpen"))) ConsoleCommand(K);
	SlowFor = FastFor = 0;  ConsoleCommand(FString::Printf(TEXT("r.VolumetricCloud %d"), Quality > 0)); { FTextureMemoryStats St; RHIGetTextureMemoryStats(St); const double Mb = St.DedicatedVideoMemory > 0 ? St.DedicatedVideoMemory / 1048576. : 6000; /* a 6 GB card overflows at full size: 19 frames instead of 100 */ const bool bSmall = Quality == 3 && Mb < 7500; if (bSmall) { ConsoleCommand(TEXT("sg.ShadowQuality 2")); ConsoleCommand(TEXT("sg.TextureQuality 2")); } ScreenBase = ScreenNow = bSmall ? 80.f : Screen[Quality]; ConsoleCommand(FString::Printf(TEXT("r.ScreenPercentage %.0f"), ScreenNow)); ConsoleCommand(TEXT("r.Streaming.LimitPoolSizeToVRAM 1")); PoolBase = PoolNow = FMath::Clamp(int32((Mb - 3000) * .33), 600, 4000); Tight = 0; Calm = 0; ConsoleCommand(FString::Printf(TEXT("r.Streaming.PoolSize %d"), PoolNow)); /* without a limit the pictures of places left behind fill the card after a few far jumps: 25 instead of 100 frames */ }
	if (bSave && GConfig) { GConfig->SetInt(TEXT("Baku"), TEXT("Quality"), Quality, GGameUserSettingsIni); GConfig->Flush(false, GGameUserSettingsIni); }
}
FString ABakuController::Video() { const auto V = FBakuVideo::Get(); return FString::Printf(TEXT("card %d of %d MB, game %d of %d"), V.All, V.Card, V.Mine, V.Budget); }
void ABakuController::Tick(float Delta) { Super::Tick(Delta); if ((NextLook -= Delta) < 0) { NextLook = .5f; Fit(); } if ((NextKeep -= Delta) < 0) { NextKeep = 15; Keep(); } }
bool ABakuController::Testing() { const TCHAR* L = FCommandLine::Get(); for (const TCHAR* K : { TEXT("BakuShots="), TEXT("BakuDrive"), TEXT("BakuWalk"), TEXT("BakuMetroTest"), TEXT("BakuCarTest"), TEXT("BakuParade"), TEXT("BakuFresh"), TEXT("BakuStartTest"), TEXT("BakuStreetShots"), TEXT("BayilPreview"), TEXT("MerkezPreview") }) if (FCString::Stristr(L, K)) return true; return false; }
void ABakuController::EndPlay(const EEndPlayReason::Type Why) { Keep(); Super::EndPlay(Why); }
void ABakuController::Keep()
{
	const APawn* P = GetPawn(); if (!P || !GConfig || Testing() || P->GetActorLocation().Z > 60000) return; if (auto* R = ABakuRooms::Get(this); R && R->Now) return; if (auto* G = ABakuWorld::Get(this); !G || !G->Solid(P->GetActorLocation())) return;
	if (const auto* C = Cast<ABakuCar>(P)) GConfig->SetString(TEXT("Baku"), TEXT("LastCar"), *Baku::City().Cars[C->ModelIndex].Id, GGameUserSettingsIni);
	GConfig->SetVector(TEXT("Baku"), TEXT("LastPlace"), P->GetActorLocation(), GGameUserSettingsIni); GConfig->Flush(false, GGameUserSettingsIni);
}
bool ABakuController::Last(FVector& Out)
{
    if (FParse::Param(FCommandLine::Get(), TEXT("MerkezPreview"))) { Out=Baku::ToWorld(157,4,302); return true; }
    if (FParse::Param(FCommandLine::Get(), TEXT("BayilPreview")))
    {
        Out = Baku::ToWorld(-823, 4, -3152);
        return true;
    }
    return GConfig && !Testing() && GConfig->GetVector(TEXT("Baku"), TEXT("LastPlace"), Out, GGameUserSettingsIni) && !Out.IsNearlyZero();
}
// When the card is full Windows moves whatever it likes to slow memory and brings it back very late: 100 frames become 20 and stay there.
// So some room is always kept free: first the textures give way, then the picture is drawn a little smaller; both return when there is room.
void ABakuController::Fit()
{
	const auto V = FBakuVideo::Get(); if (!V.Card) return; const int32 Free = V.Free(); const int32 Pool = PoolNow; const float Size = ScreenNow;
	if (Free < 180) { Calm = 0; Tight++; PoolNow = FMath::Max(300, PoolNow - 200); if (PoolNow == 300 && Tight > 8 && Tight % 6 == 0) ScreenNow = FMath::Max(FMath::Min(ScreenBase, 60.f), ScreenNow - 5); }
	if (Quality == 4) { const float Gpu = FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles()); if (Gpu > 1 && !bMenu) { SlowFor = Gpu > 16.4f ? SlowFor + .5f : 0; FastFor = Gpu < 12.f ? FastFor + .5f : 0; if (SlowFor >= 2 && ScreenBase > 70) { ScreenBase -= 5; ScreenNow = FMath::Min(ScreenNow, ScreenBase); SlowFor = 0; } else if (FastFor >= 8 && ScreenBase < 100) { ScreenBase += 5; FastFor = 4; } } }
	if (Free < 180) {} else if (Free > 500) { Tight = 0; if ((Calm += .5f) > 5) { Calm = 3; if (ScreenNow < ScreenBase) ScreenNow = FMath::Min(ScreenBase, ScreenNow + 5); else PoolNow = FMath::Min(PoolBase, PoolNow + 50); } }
	if (Pool != PoolNow) ConsoleCommand(FString::Printf(TEXT("r.Streaming.PoolSize %d"), PoolNow)); if (Size != ScreenNow) ConsoleCommand(FString::Printf(TEXT("r.ScreenPercentage %.0f"), ScreenNow));
}
void ABakuController::SetupInputComponent()
{
	Super::SetupInputComponent(); auto Bind = [this](const FKey& K, void (ABakuController::*F)()) { FInputKeyBinding B(FInputChord(K), IE_Pressed); B.bExecuteWhenPaused = true; B.bConsumeInput = false; B.KeyDelegate.GetDelegateForManualSet().BindUObject(this, F); InputComponent->KeyBindings.Add(B); };
	Bind(EKeys::Escape, &ABakuController::Menu); Bind(EKeys::Up, &ABakuController::Up); Bind(EKeys::Down, &ABakuController::Down); Bind(EKeys::W, &ABakuController::Up); Bind(EKeys::S, &ABakuController::Down); Bind(EKeys::Enter, &ABakuController::Ok); Bind(EKeys::SpaceBar, &ABakuController::Ok); Bind(EKeys::Left, &ABakuController::Left); Bind(EKeys::Right, &ABakuController::Right); Bind(EKeys::A, &ABakuController::Left); Bind(EKeys::D, &ABakuController::Right);
}
TArray<FString> ABakuController::Rows() const
{
	const auto* S = Cast<ABakuSky>(UGameplayStatics::GetActorOfClass(this, ABakuSky::StaticClass())); TArray<FString> L = { TEXT("Davam et"), FString(TEXT("Keyfiyyət:  ‹ ")) + Levels[Quality] + TEXT(" ›"), FString(TEXT("Vaxt:  ‹ ")) + Times[S ? FMath::Clamp(S->Part, 0, 2) : 0] + TEXT(" ›"), FString(TEXT("Hava:  ‹ ")) + Skies[S ? FMath::Clamp(S->Weather, 0, 1) : 0] + TEXT(" ›"), FString(TEXT("Sürətdə bulanıqlıq:  ‹ ")) + (S && S->bBlur ? TEXT("Var") : TEXT("Yox")) + TEXT(" ›"), TEXT("Oyundan çıx") }; for (const auto& P : Baku::City().Places) L.Add(TEXT("Get:  ") + P.Name); return L;
}
void ABakuController::Menu() { if (auto* H = GetHUD<ABakuHUD>(); H && H->bMap) { H->Open(false); return; } bMenu = !bMenu; Row = 0; SetPause(bMenu); }
void ABakuController::Up() { if (bMenu) Row = (Row + Rows().Num() - 1) % Rows().Num(); }
void ABakuController::Down() { if (bMenu) Row = (Row + 1) % Rows().Num(); }
void ABakuController::Side(int32 D) { if (!bMenu) return; if (Row == 1) { Quality = (Quality + D + 5) % 5; Apply(true); } if (Row == 2) if (auto* S = Cast<ABakuSky>(UGameplayStatics::GetActorOfClass(this, ABakuSky::StaticClass()))) S->Set((S->Part + D + 3) % 3, true); if (Row == 3 || Row == 4) if (auto* S = Cast<ABakuSky>(UGameplayStatics::GetActorOfClass(this, ABakuSky::StaticClass()))) { if (Row == 3) S->SetWeather(1 - S->Weather); else S->SetBlur(!S->bBlur); } }
void ABakuController::Ok()
{
	if (!bMenu) return; if (Row >= 1 && Row <= 4) { Side(1); return; } if (Row == 5) { UKismetSystemLibrary::QuitGame(this, this, EQuitPreference::Quit, false); return; } const int32 I = Row - 6; const auto& L = Baku::City().Places; Menu(); if (L.IsValidIndex(I)) Travel(L[I].At);
}
void ABakuController::Travel(const FVector& To)
{
	if (auto* C = Cast<ABakuCar>(GetPawn())) { if (!C->Driver) return; auto* D = C->Driver.Get(); C->Driver = nullptr; D->GetOut(C); } auto* W = Cast<ABakuWalker>(GetPawn()); if (!W) return; if (auto* Mt = ABakuMetro::Get(this); Mt && Mt->Station >= 0) Mt->Out(W); if (auto* R = ABakuRooms::Get(this)) if (R->Now) R->Leave(W);
	const auto& C = Baku::City(); int32 Best = -1; double BD = 1e18; for (int32 I = 0; I < C.Paths.Num(); I++) { const double D = FVector::DistSquared2D(C.Paths[I], To); if (D < BD && D > 2.5e5) { BD = D; Best = I; } } if (Best < 0) return; FVector P = C.Paths[Best]; if (auto* G = ABakuWorld::Get(this)) { G->Rush(P); W->Hold(false); }
	W->SetActorLocation(P + FVector(0, 0, W->GetSimpleCollisionHalfHeight() + 25), false, nullptr, ETeleportType::TeleportPhysics); SetControlRotation(FRotator(-4, FMath::RadiansToDegrees(FMath::Atan2(To.Y - P.Y, To.X - P.X)), 0));
}
