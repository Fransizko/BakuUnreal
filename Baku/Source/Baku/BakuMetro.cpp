#include "BakuMetro.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/App.h"
#include "BakuCity.h"
#include "BakuGuide.h"
#include "BakuPeople.h"
#include "BakuTraffic.h"
#include "BakuWalker.h"
#include "BakuWorld.h"
#include "CanvasItem.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Canvas.h"
#include "Engine/StaticMesh.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "HAL/PlatformMisc.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "UnrealClient.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetRenderingLibrary.h"
#include "Materials/MaterialInstanceDynamic.h"

float ABakuMetro::Rumble = 0;
static const FVector HallAt(0, 60000, 130000), CoachAt(0, -60000, 130000);
// how the halls look: kind of hall, walls, columns, floor, accent; read by eye from photographs of the stations
struct FLook { const TCHAR* Name; int32 Kind; uint32 Wall, Column, Floor, Accent; };
static const FLook Looks[] = {   // in the order of the stations; the shapes come from metro.js, one hall each
	{ TEXT("İçərişəhər"), 1, 0xd9c79c, 0xd6c59a, 0x56565a, 0x1c1b1a },
	{ TEXT("Sahil"), 1, 0xcbb596, 0xc9b597, 0xa08c74, 0x6b5a4c },
	{ TEXT("28 May"), 1, 0xe2d4b0, 0xe8dcba, 0x57544f, 0x26241f },
	{ TEXT("Gənclik"), 0, 0xd3c196, 0xcbbd98, 0x877d70, 0x1f1d1b },
	{ TEXT("Nəriman Nərimanov"), 0, 0xe8e4d8, 0xc3a03a, 0x8e7a6e, 0x17161a },
	{ TEXT("Bakmil"), 3, 0xdcdedf, 0xcfcac0, 0x94928e, 0x4a4c50 },
	{ TEXT("Ulduz"), 0, 0xa68f60, 0xd0cec6, 0x74767a, 0x1d1d1f },
	{ TEXT("Koroğlu"), 0, 0xa2a49c, 0x7e847f, 0xb6b8bc, 0x17181a },
	{ TEXT("Qara Qarayev"), 0, 0xc4c8cb, 0x9c8a62, 0x5c5854, 0x121214 },
	{ TEXT("Neftçilər"), 0, 0xe8e3d1, 0xa89a76, 0x8f6a58, 0x171513 },
	{ TEXT("Xalqlar Dostluğu"), 0, 0xd9dbd7, 0xd9d2bf, 0xa39684, 0x1a1a1c },
	{ TEXT("Əhmədli"), 0, 0xcfcdc2, 0xc8c8c2, 0x8f8d89, 0x17171a },
	{ TEXT("Həzi Aslanov"), 0, 0xd2cdac, 0x565055, 0xb3a992, 0x1d1c1c },
	{ TEXT("Dərnəgül"), 2, 0xe4dcc6, 0x3a2f28, 0xe6dfcc, 0x3a1e18 },
	{ TEXT("Azadlıq prospekti"), 2, 0xe2d6b6, 0x8a3a22, 0xe6dcc4, 0x2a2320 },
	{ TEXT("Nəsimi"), 0, 0xdcc48e, 0xd8d8dc, 0x9a5a48, 0x3a1c1c },
	{ TEXT("Memar Əcəmi"), 0, 0xcdb690, 0x8a8680, 0x5f564e, 0x1a1817 },
	{ TEXT("20 Yanvar"), 0, 0xcfa062, 0xcf9f60, 0x9a9488, 0x1c1a18 },
	{ TEXT("İnşaatçılar"), 0, 0xb8b7b0, 0xd2c49c, 0x7d7873, 0x26221f },
	{ TEXT("Elmlər Akademiyası"), 1, 0xdcd2b6, 0xe0d5b8, 0x8d8168, 0x2b2622 },
	{ TEXT("Nizami"), 1, 0xe6e0d0, 0xe8e2d2, 0x5a504c, 0x1d1a19 },
	{ TEXT("Cəfər Cabbarlı"), 1, 0xd2cfc4, 0xd6d2c6, 0x776959, 0x7a4a2c },
	{ TEXT("Şah İsmayıl Xətai"), 1, 0xeceef0, 0xeef0f0, 0x9d9488, 0x7d7368 },
	{ TEXT("Xocəsən"), 3, 0xefece2, 0xefece2, 0x3a3835, 0x4a3a32 },
	{ TEXT("Avtovağzal"), 2, 0xc8a872, 0x8a2a28, 0xc9cdcf, 0x6e2a20 },
	{ TEXT("Memar Əcəmi"), 2, 0xdad5c6, 0xc8c4b8, 0xcbb48e, 0x2a2626 },
	{ TEXT("8 Noyabr"), 2, 0x645044, 0x645044, 0xb0946c, 0x5a4a40 }, };
static const FLook& LookOf(int32 S, const FString& N) { if (S >= 0 && S < UE_ARRAY_COUNT(Looks) && N == Looks[S].Name) return Looks[S]; for (const auto& L : Looks) if (N == L.Name) return L; return Looks[0]; }
// Bir ucu bağlı zallar (metro_stations.js-də end) və bir yolu olan açıq stansiya
static bool OneEnd(int32 S) { return S == 0 || S == 20 || S == 22; } static bool OneTrack(int32 S) { return S == 23; }
// FString::ToUpper yalnız latın hərflərini böyüdür
static FString Upper(const FString& T) { FString R; for (TCHAR C : T) { static const TCHAR A[] = TEXT("əçşğöüıi"), B[] = TEXT("ƏÇŞĞÖÜIİ"); int32 K = 0; while (A[K] && A[K] != C) K++; R.AppendChar(A[K] ? B[K] : FChar::ToUpper(C)); } return R; }
static FLinearColor Tone(uint32 H) { return FLinearColor(FColor(H >> 16 & 255, H >> 8 & 255, H & 255)); }
static UStaticMesh* Shape(const TCHAR* N) { UStaticMesh* M = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Metro/%s.%s"), N, N)); if (!M) UE_LOG(LogTemp, Error, TEXT("BAKU no metro shape %s"), N); return M; }

ABakuMetro::ABakuMetro()
{
	PrimaryActorTick.bCanEverTick = true; RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root")); auto Make = [this](const FString& N) { auto* C = CreateDefaultSubobject<UStaticMeshComponent>(*N); C->SetupAttachment(RootComponent); C->SetMobility(EComponentMobility::Movable); C->SetCastShadow(false); C->SetVisibility(false); return C; };
	Hall = Make(TEXT("Hall")); Coach = Make(TEXT("Coach")); for (int32 I = 0; I < 8; I++) { auto* C = Make(FString::Printf(TEXT("Wagon%d"), I)); C->SetCollisionEnabled(ECollisionEnabled::NoCollision); Cars.Add(C); }
	for (int32 I = 0; I < 4; I++) { auto* D = CreateDefaultSubobject<UInstancedStaticMeshComponent>(*FString::Printf(TEXT("Leaf%d"), I)); D->SetupAttachment(RootComponent); D->SetMobility(EComponentMobility::Movable); D->SetCollisionEnabled(ECollisionEnabled::NoCollision); D->SetCastShadow(false); D->SetVisibility(false); Leaves.Add(D); }
	for (int32 I = 0; I < 14; I++) { auto* L = CreateDefaultSubobject<UPointLightComponent>(*FString::Printf(TEXT("Lamp%d"), I)); L->SetupAttachment(RootComponent); L->SetIntensityUnits(ELightUnits::Candelas); L->SetIntensity(0); L->SetAttenuationRadius(1500); L->SetSourceRadius(40); L->SetCastShadows(false); L->SpecularScale = 0; L->SetLightColor(FLinearColor(1, .95f, .87f)); Lamps.Add(L); }
	for (int32 I = 0; I < 12; I++) { auto* P = CreateDefaultSubobject<USkeletalMeshComponent>(*FString::Printf(TEXT("Folk%d"), I)); P->SetupAttachment(RootComponent); P->SetCollisionProfileName(TEXT("NoCollision")); P->SetVisibility(false); Folk.Add(P); }
}
// stairs of the foot tunnels (BakuData/kecid.txt, foot_data.js): a pavilion must not stand on them
namespace Baku { static bool ByStairs(const FVector& At) { static TArray<FVector2D> P; static bool bRead = false; if (!bRead) { bRead = true; TArray<FString> L; FFileHelper::LoadFileToStringArray(L, *(FPaths::ProjectContentDir() / TEXT("BakuData/kecid.txt"))); for (const FString& Q : L) { FString A, B; if (Q.Split(TEXT(","), &A, &B)) { const FVector W = ToWorld(FCString::Atof(*A), 0, FCString::Atof(*B)); P.Add(FVector2D(W.X, W.Y)); } } } for (const FVector2D& Q : P) if (FVector2D::DistSquared(Q, FVector2D(At.X, At.Y)) < 640. * 640.) return true; return false; } }
ABakuMetro* ABakuMetro::Get(const UObject* O) { static TWeakObjectPtr<ABakuMetro> G; UWorld* W = O ? O->GetWorld() : nullptr; if (!W) return nullptr; if (!G.IsValid() || G->GetWorld() != W) { TActorIterator<ABakuMetro> I(W); G = I ? *I : nullptr; } return G.Get(); }
void ABakuMetro::BeginPlay() { Super::BeginPlay(); Coach->SetStaticMesh(Shape(TEXT("Coach"))); Coach->SetWorldLocation(CoachAt); Coach->SetCollisionProfileName(TEXT("BlockAll")); /* 81-765.B: baş, iki ara, tərsinə baş (Generator/Tools/qatar.js) */ for (int32 I = 0; I < Cars.Num(); I++) Cars[I]->SetStaticMesh(Shape(I % 4 == 0 || I % 4 == 3 ? TEXT("Train_head") : TEXT("Train_mid"))); for (int32 I = 0; I < 4; I++) { Leaves[I]->SetStaticMesh(Shape(I % 2 ? TEXT("Train_doorB") : TEXT("Train_door"))); for (int32 K = 0; K < 32; K++) Leaves[I]->AddInstance(FTransform::Identity); } }
bool ABakuMetro::Below(const UObject* W, FVector& Door) { auto* M = Get(W); auto* G = M ? ABakuGuide::Get(W) : nullptr; if (!G || M->Station < 0) return false; const auto& S = G->Stations[M->Station]; Door = S.Doors[FMath::Clamp(M->Exit, 0, S.Doors.Num() - 1)]; for (const auto& D : M->Doors) if (D.Station == M->Station && D.Door == M->Exit) Door = D.At.GetLocation(); return true; }
FVector ABakuMetro::Home() const { return HallAt; }

// ---- pictures with words
UTextureRenderTarget2D* ABakuMetro::Board(const FString& Text, const FLinearColor& Back, int32 W, int32 H, bool bMetro, const FLinearColor& Ink)
{
	auto* T = UKismetRenderingLibrary::CreateRenderTarget2D(this, W, H, RTF_RGBA8, Back, false); Keep.Add(T); if (!FApp::CanEverRender()) return T; UCanvas* C; FVector2D Size; FDrawToRenderTargetContext X; UKismetRenderingLibrary::BeginDrawCanvasToRenderTarget(this, T, C, Size, X); FCanvasTileItem B(FVector2D(0, 0), FVector2D(W, H), Back); B.BlendMode = SE_BLEND_Opaque; C->DrawItem(B); float Left = 0; if (bMetro) { FCanvasTileItem R(FVector2D(H * .12, H * .12), FVector2D(H * .76, H * .76), FLinearColor(.75f, .02f, .02f)); C->DrawItem(R); FCanvasTextItem M(FVector2D(H * .5, H * .5), FText::FromString(TEXT("M")), ABakuGuide::Letters(true, H * .42f), FLinearColor::White); M.bCentreX = M.bCentreY = true; C->DrawItem(M); Left = H * .9f; }
	const float Room = W - Left - H * .3f; const int32 Px = FMath::FloorToInt(FMath::Min(H * .5f, Room / FMath::Max(1, Text.Len()) / .58f)); FCanvasTextItem I(FVector2D(Left + (W - Left) / 2, H / 2), FText::FromString(Text), ABakuGuide::Letters(true, Px * .85f), Ink); I.bCentreX = I.bCentreY = true; C->DrawItem(I); UKismetRenderingLibrary::EndDrawCanvasToRenderTarget(this, X); return T;
}
UTextureRenderTarget2D* ABakuMetro::NameBoard(int32 S) { if (auto* T = Boards.Find(S)) return *T; auto* T = Board(ABakuGuide::Get(this)->Stations[S].Name, FLinearColor(.006f, .035f, .2f), 1024, 128, true); Boards.Add(S, T); return T; }
UTextureRenderTarget2D* ABakuMetro::Scheme(int32 L, int32 At)
{
	auto* G = ABakuGuide::Get(this); const auto& Q = G->Lines[L]; auto* T = UKismetRenderingLibrary::CreateRenderTarget2D(this, 2048, 128, RTF_RGBA8, FLinearColor(.8f, .8f, .78f), false); Keep.Add(T); UCanvas* C; FVector2D Size; FDrawToRenderTargetContext X; UKismetRenderingLibrary::BeginDrawCanvasToRenderTarget(this, T, C, Size, X); FCanvasTileItem B(FVector2D(0, 0), FVector2D(2048, 128), FLinearColor(.8f, .8f, .78f)); B.BlendMode = SE_BLEND_Opaque; C->DrawItem(B); const float D = 1900.f / FMath::Max(1, Q.Stops.Num() - 1); FCanvasTileItem R(FVector2D(74, 40), FVector2D(1900, 12), Q.Color); C->DrawItem(R);
	for (int32 I = 0; I < Q.Stops.Num(); I++) { const float P = 74 + I * D; const bool b = Q.Stops[I] == At; const float Z = b ? 22 : 14; FCanvasTileItem O(FVector2D(P - Z, 46 - Z), FVector2D(Z * 2, Z * 2), b ? FLinearColor(.02f, .02f, .02f) : Q.Color); C->DrawItem(O); TArray<FString> W; G->Stations[Q.Stops[I]].Name.ParseIntoArray(W, TEXT(" ")); for (int32 K = 0; K < W.Num(); K++) { FCanvasTextItem N(FVector2D(FMath::Clamp(P, 60.f, 1988.f), 70 + K * 24), FText::FromString(W[K]), ABakuGuide::Letters(b, 14), FLinearColor(.02f, .02f, .03f)); N.bCentreX = true; C->DrawItem(N); } } UKismetRenderingLibrary::EndDrawCanvasToRenderTarget(this, X); return T;
}
FString ABakuMetro::Towards(int32 Side) const { auto* G = ABakuGuide::Get(this); const auto& L = G->Lines[G->Stations[Station].Line].Stops; const int32 I = L.IndexOfByKey(Station), To = Side == 0 ? L.Num() - 1 : 0; return I == To ? FString() : G->Stations[L[To]].Name; }
// Divardakı qırmızı, yaşıl və bənövşəyi lövhəciklər: xəttin stansiyaları bir cərgədə
UTextureRenderTarget2D* ABakuMetro::Plates(int32 S)
{
	auto* G = ABakuGuide::Get(this); const auto& Q = G->Lines[G->Stations[S].Line]; const int32 N = Q.Stops.Num(); auto* T = UKismetRenderingLibrary::CreateRenderTarget2D(this, 2048, 104, RTF_RGBA8, FLinearColor::Black, false); Keep.Add(T); if (!FApp::CanEverRender()) return T; UCanvas* C; FVector2D Size; FDrawToRenderTargetContext X; UKismetRenderingLibrary::BeginDrawCanvasToRenderTarget(this, T, C, Size, X); FCanvasTileItem B(FVector2D(0, 0), FVector2D(2048, 104), FLinearColor::Black); B.BlendMode = SE_BLEND_Opaque; C->DrawItem(B);
	const float W = 2048.f / FMath::Max(N, 8), L0 = (2048 - W * N) / 2; for (int32 I = 0; I < N; I++) { const bool b = Q.Stops[I] == S; FCanvasTileItem P(FVector2D(L0 + I * W + 5, 8), FVector2D(W - 10, 88), b ? Q.Color * .42f : Q.Color * .85f); P.BlendMode = SE_BLEND_Opaque; C->DrawItem(P); TArray<FString> A; Upper(G->Stations[Q.Stops[I]].Name).ParseIntoArray(A, TEXT(" ")); for (int32 J = 0; J < A.Num(); J++) { FCanvasTextItem M(FVector2D(L0 + (I + .5f) * W, 52 + (J - (A.Num() - 1) * .5f) * 24), FText::FromString(A[J]), ABakuGuide::Letters(true, FMath::Min(15.f, (W - 18) / FMath::Max(1, A[J].Len()) * 1.28f)), FLinearColor(.9f, .88f, .82f)); M.bCentreX = M.bCentreY = true; C->DrawItem(M); } }
	UKismetRenderingLibrary::EndDrawCanvasToRenderTarget(this, X); return T;
}
// Tavandan asılan ekran: stansiya, xətt və hər iki istiqamət
UTextureRenderTarget2D* ABakuMetro::Screen(int32 S)
{
	auto* G = ABakuGuide::Get(this); const auto& Q = G->Lines[G->Stations[S].Line]; auto* T = UKismetRenderingLibrary::CreateRenderTarget2D(this, 640, 358, RTF_RGBA8, FLinearColor(.75f, .77f, .8f), false); Keep.Add(T); if (!FApp::CanEverRender()) return T; UCanvas* C; FVector2D Size; FDrawToRenderTargetContext X; UKismetRenderingLibrary::BeginDrawCanvasToRenderTarget(this, T, C, Size, X); auto Box = [&](float A, float B, float W, float H, const FLinearColor& K) { FCanvasTileItem R(FVector2D(A, B), FVector2D(W, H), K); R.BlendMode = SE_BLEND_Opaque; C->DrawItem(R); }; auto Put = [&](const FString& W, float A, float B, int32 Px, const FLinearColor& K) { FCanvasTextItem I(FVector2D(A, B), FText::FromString(W), ABakuGuide::Letters(true, Px), K); I.bCentreX = I.bCentreY = true; C->DrawItem(I); };
	Box(0, 0, 640, 358, FLinearColor(.75f, .77f, .8f)); Put(TEXT("Qatarlara minik"), 320, 34, 17, FLinearColor(.05f, .06f, .08f)); Put(G->Stations[S].Name, 320, 92, 30, FLinearColor(.03f, .04f, .08f)); const int32 N = Q.Stops.Num(); const float D = 560.f / FMath::Max(1, N - 1); Box(40, 184, 560, 7, Q.Color); for (int32 I = 0; I < N; I++) { const bool b = Q.Stops[I] == S; const float R = b ? 13 : 7; Box(40 + I * D - R, 187.5f - R, R * 2, R * 2, b ? FLinearColor(.8f, .3f, .02f) : Q.Color * .6f); }
	const FString A = G->Stations[Q.Stops[0]].Name, B = G->Stations[Q.Stops.Last()].Name; Box(0, 296, 320, 62, Q.Color * .8f); Box(320, 296, 320, 62, FLinearColor(.05f, .28f, .09f)); Put(TEXT("←  ") + A, 160, 327, 17, FLinearColor::White); Put(B + TEXT("  →"), 480, 327, 17, FLinearColor::White); UKismetRenderingLibrary::EndDrawCanvasToRenderTarget(this, X); return T;
}
UTextureRenderTarget2D* ABakuMetro::Memo(const TArray<FString>& Lines)
{
	const FLinearColor Back(.012f, .09f, .075f); auto* T = UKismetRenderingLibrary::CreateRenderTarget2D(this, 512, 1054, RTF_RGBA8, Back, false); Keep.Add(T); if (!FApp::CanEverRender()) return T; UCanvas* C; FVector2D Size; FDrawToRenderTargetContext X; UKismetRenderingLibrary::BeginDrawCanvasToRenderTarget(this, T, C, Size, X); FCanvasTileItem B(FVector2D(0, 0), FVector2D(512, 1054), Back); B.BlendMode = SE_BLEND_Opaque; C->DrawItem(B); const float H = 1054.f / (Lines.Num() + 1); for (int32 I = 0; I < Lines.Num(); I++) { if (Lines[I].IsEmpty()) { FCanvasTileItem R(FVector2D(0, H * (I + .55f)), FVector2D(512, H * .9f), FLinearColor(.32f, .02f, .03f)); R.BlendMode = SE_BLEND_Opaque; C->DrawItem(R); continue; } FCanvasTextItem M(FVector2D(256, H * (I + 1)), FText::FromString(Lines[I]), ABakuGuide::Letters(true, FMath::Min(48.f, 460.f / FMath::Max(1, Lines[I].Len()) * 1.3f)), FLinearColor(.85f, .82f, .7f)); M.bCentreX = M.bCentreY = true; C->DrawItem(M); } UKismetRenderingLibrary::EndDrawCanvasToRenderTarget(this, X); return T;
}
int32 ABakuMetro::NextStop(int32 Side) const { auto* G = ABakuGuide::Get(this); const auto& L = G->Lines[G->Stations[Station].Line].Stops; const int32 I = L.IndexOfByKey(Station) + (Side == 0 ? 1 : -1); return L.IsValidIndex(I) ? L[I] : -1; }
void ABakuMetro::Dress(UStaticMeshComponent* C, int32 S)
{
	C->EmptyOverrideMaterials(); auto* G = ABakuGuide::Get(this); const auto& L = LookOf(S, G->Stations[S].Name); const auto Names = C->GetMaterialSlotNames(); for (int32 I = 0; I < Names.Num(); I++)
	{
		FString N = Names[I].ToString().Mid(2); if (OneTrack(S) && N.StartsWith(TEXT("way"))) N = N == TEXT("way0") ? TEXT("way1") : TEXT("way0"); uint32 K = 0; if (N == TEXT("wall")) K = L.Wall; else if (N == TEXT("column")) K = L.Column; else if (N == TEXT("floor")) K = L.Floor; else if (N == TEXT("accent")) K = L.Accent; else if (N == TEXT("ceil")) K = 0xe9e7e2; if (K) { if (auto* D = C->CreateDynamicMaterialInstance(I)) { D->SetVectorParameterValue(TEXT("Color"), Tone(K)); D->SetScalarParameterValue(TEXT("Tile"), N == TEXT("floor") ? .6f : N == TEXT("ceil") ? 0.f : 1.2f); D->SetScalarParameterValue(TEXT("Rough"), N == TEXT("floor") ? .27f : N == TEXT("ceil") ? .8f : .28f); } continue; }
		UTextureRenderTarget2D* T = nullptr; if (N == TEXT("name")) T = NameBoard(S); else if (N == TEXT("letters")) { FString W; for (TCHAR Q : Upper(G->Stations[S].Name)) { W.AppendChar(Q); W.AppendChar(TEXT(' ')); } const bool bSteel = S == 1 || S == 15 || S >= 22; T = Board(W.TrimEnd(), FLinearColor::Black, 1024, 64, false, bSteel ? FLinearColor(.62f, .64f, .68f) : FLinearColor(.42f, .26f, .09f)); } else if (N == TEXT("plates")) T = Plates(S); else if (N == TEXT("screen")) T = Screen(S); else if (N == TEXT("sos")) T = Board(TEXT("SOS"), FLinearColor(.5f, .01f, .015f), 256, 170); else if (N == TEXT("line")) T = Scheme(G->Stations[S].Line, S); else if (N == TEXT("memo0")) T = Memo({ TEXT("AZƏRBAYCAN"), TEXT("XALQI"), TEXT("20 YANVAR"), TEXT(""), TEXT("ŞƏHİDLƏRİNİ"), TEXT("HEÇ VAXT"), TEXT("UNUTMAYACAQ") }); else if (N == TEXT("memo1")) T = Memo({ TEXT("BİZİM"), TEXT("QƏLBİMİZDƏ"), TEXT("DAİM"), TEXT(""), TEXT("YAŞAYACAQLAR") }); else if (N == TEXT("way0") || N == TEXT("way1")) { const FString To = Towards(N == TEXT("way1") ? 1 : 0); T = Board(To.IsEmpty() ? TEXT("Son stansiya") : To + TEXT(" istiqaməti"), FLinearColor(.008f, .05f, .25f), 512, 96); } else if (N == TEXT("exit")) T = Board(TEXT("Şəhərə çıxış"), FLinearColor(.01f, .2f, .06f), 512, 128); if (T) if (auto* D = C->CreateDynamicMaterialInstance(I)) D->SetTextureParameterValue(TEXT("Base"), T);
	}
}
// Qatarın yazıları: qabaqda getdiyi son stansiya, qapıların üstündə növbəti stansiya və xətt; axırdakı başın fənərləri qırmızıdır
void ABakuMetro::Write()
{
	auto* G = ABakuGuide::Get(this); const FLinearColor Dark(.002f, .002f, .002f), Amber(1, .52f, .06f), Green(.05f, 1, .22f); for (int32 S = 0; S < 2; S++)
	{
		const FString To = Towards(S), End = To.IsEmpty() ? FString(TEXT("Son stansiya")) : To; const int32 N = NextStop(S); auto* Dest = Board(Upper(End), Dark, 512, 112, false, Amber); auto* Led = Board(N >= 0 ? G->Stations[N].Name : End, Dark, 512, 48, false, Green); auto* Map = Scheme(G->Stations[Station].Line, Station);
		for (int32 I = 0; I < 4; I++) { auto* C = Cars[S * 4 + I].Get(); const auto Names = C->GetMaterialSlotNames(); for (int32 K = 0; K < Names.Num(); K++) { const FString Q = Names[K].ToString().Mid(2); if (Q == TEXT("head") && I == 3) { if (auto* Red = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Autos/M_MetroStop.M_MetroStop"))) C->SetMaterial(K, Red); } UTextureRenderTarget2D* T = Q == TEXT("dest") ? Dest : Q == TEXT("led") ? Led : Q == TEXT("line") ? Map : nullptr; if (!T) continue; auto* D = Cast<UMaterialInstanceDynamic>(C->GetMaterial(K)); if (!D) D = C->CreateDynamicMaterialInstance(K); if (D) D->SetTextureParameterValue(TEXT("Base"), T); } }
	}
}
void ABakuMetro::Tell(const FString& Text) { auto* T = Board(Text, FLinearColor(.002f, .002f, .002f), 512, 48, false, FLinearColor(.05f, 1, .22f)); const auto Names = Coach->GetMaterialSlotNames(); for (int32 I = 0; I < Names.Num(); I++) if (Names[I] == TEXT("T_led")) { auto* D = Cast<UMaterialInstanceDynamic>(Coach->GetMaterial(I)); if (!D) D = Coach->CreateDynamicMaterialInstance(I); if (D) D->SetTextureParameterValue(TEXT("Base"), T); } }
// Over each tunnel mouth hangs a black board with yellow-green digits, as in the real stations: where the line goes, the time of day, and how long ago the last train left
void ABakuMetro::Face(float Dt)
{
	const bool bOn = Station >= 0 && !bRide; if (!Panels.Num()) { if (!bOn) return; auto* M = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")); auto* Q = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Autos/M_MetroBoard.M_MetroBoard")); auto* Bk = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Autos/M_Post.M_Post")); auto* Pl = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane"));
		for (int32 I = 0; I < 4; I++) { const int32 Sd = I / 2; const float E = I % 2 ? 1 : -1, X = (Sd == 0 ? -1 : 1) * 760.f; if (I < 2 * 2 && I % 2 == 0) { auto* T = UKismetRenderingLibrary::CreateRenderTarget2D(this, 1024, 160, RTF_RGBA8, FLinearColor::Black, false); Faces.Add(T); }
			auto* C = NewObject<UStaticMeshComponent>(this); C->SetupAttachment(RootComponent); C->SetStaticMesh(M); C->SetMaterial(0, Bk); C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetCastShadow(false); C->SetWorldLocation(HallAt + FVector(X, E * 4160, 352)); C->SetWorldScale3D(FVector(3.3f, .22f, .58f)); C->RegisterComponent(); Panels.Add(C);
			auto* F = NewObject<UStaticMeshComponent>(this); F->SetupAttachment(RootComponent); F->SetStaticMesh(Pl); F->SetCollisionEnabled(ECollisionEnabled::NoCollision); F->SetCastShadow(false); F->SetWorldLocation(HallAt + FVector(X, E * 4148, 352)); const FVector Look(0, -E, 0), Right(E > 0 ? -1 : 1, 0, 0); F->SetWorldRotation(FRotationMatrix::MakeFromXZ(Right, Look).ToQuat()); F->SetWorldScale3D(FVector(3.1f, .485f, 1)); F->RegisterComponent(); Panels.Add(F); if (Q) if (auto* D = UMaterialInstanceDynamic::Create(Q, this)) { D->SetTextureParameterValue(TEXT("Base"), Faces[Sd]); F->SetMaterial(0, D); } } }
	for (auto& P : Panels) if (P->IsVisible() != bOn) P->SetVisibility(bOn); if (!bOn) return; for (int32 S = 0; S < 2; S++) { const float Was = Since[S]; Since[S] += Dt; if (Trains[S].T >= 24 && Trains[S].T - Dt < 24 && Was > 3) Since[S] = 0; } if ((NextFace -= Dt) > 0) return; NextFace = .5f;
	const FDateTime Now = FDateTime::Now(); for (int32 S = 0; S < 2; S++)
	{
		FString To = Towards(S); if (To.IsEmpty()) To = TEXT("Son stansiya"); UCanvas* C; FVector2D Size; FDrawToRenderTargetContext X; UKismetRenderingLibrary::BeginDrawCanvasToRenderTarget(this, Faces[S], C, Size, X); FCanvasTileItem B(FVector2D(0, 0), FVector2D(1024, 160), FLinearColor(.002f, .003f, .002f)); B.BlendMode = SE_BLEND_Opaque; C->DrawItem(B); const FLinearColor G(.62f, .95f, .06f); auto Put2 = [&](const FString& T, float X0, float W, int32 Px, float Y0) { const int32 P = FMath::FloorToInt(FMath::Min((float)Px, W / FMath::Max(1, T.Len()) / .56f)); FCanvasTextItem I(FVector2D(X0 + W / 2, Y0), FText::FromString(T), ABakuGuide::Letters(true, P * .8f), G); I.bCentreX = I.bCentreY = true; C->DrawItem(I); };
		Put2(To, 14, 400, 74, 80); Put2(FString::Printf(TEXT("%02d:%02d:%02d"), Now.GetHour(), Now.GetMinute(), Now.GetSecond()), 430, 350, 92, 80); Put2(FString::Printf(TEXT("%02d:%02d"), int32(Since[S]) / 60, int32(Since[S]) % 60), 800, 214, 92, 80); for (float L : { 422.f, 792.f }) { FCanvasTileItem R(FVector2D(L, 0), FVector2D(6, 160), FLinearColor(.05f, .05f, .05f)); C->DrawItem(R); } UKismetRenderingLibrary::EndDrawCanvasToRenderTarget(this, X);
	}
}
// ---- entrances on the street
void ABakuMetro::Put(int32 S, int32 K)
{
	auto* G = ABakuGuide::Get(this); const auto& C = Baku::City(); const auto& St = G->Stations[S]; const bool bPyramid = St.Name == TEXT("İçərişəhər") && K == 0; const FVector P0 = St.Doors[K]; const float Half = bPyramid ? 720 : 330; FCollisionQueryParams Ask(NAME_None, true, this); FHitResult H; FTransform Best; bool bOk = false;
	auto Road = [&](const FVector& P, FVector& Foot, float& W) { double BD = 1e18; const FIntPoint Q(FMath::FloorToInt32(P.X / 6000), FMath::FloorToInt32(P.Y / 6000)); for (int32 X = -1; X <= 1; X++) for (int32 Y = -1; Y <= 1; Y++) if (const auto* L = C.EdgeGrid.Find(Q + FIntPoint(X, Y))) for (int32 I : *L) { const auto& E = C.Edges[I]; const FVector A(C.Nodes[E.A].X, C.Nodes[E.A].Y, 0), B(C.Nodes[E.B].X, C.Nodes[E.B].Y, 0), F = FMath::ClosestPointOnSegment(FVector(P.X, P.Y, 0), A, B); const double D = FVector::Dist2D(F, P) - E.W * 50; if (D < BD) { BD = D; Foot = F; const double Len = FMath::Max(1., FVector::Dist2D(A, B)); Foot.Z = FMath::Lerp(C.Nodes[E.A].Z, C.Nodes[E.B].Z, FVector::Dist2D(A, F) / Len); W = E.W; } } return BD; };
	for (int32 R = 0; R < 15 && !bOk; R++) for (int32 A = 0; A < (R ? 10 : 1) && !bOk; A++)
	{
		const double T = A / 10. * UE_TWO_PI + R * .3; const FVector P = P0 + FVector(FMath::Cos(T), FMath::Sin(T), 0) * R * 260; FVector Foot; float W = 0; if (Road(P, Foot, W) < Half * .75f) continue; if (!GetWorld()->LineTraceSingleByChannel(H, FVector(P.X, P.Y, 60000), FVector(P.X, P.Y, -5000), ECC_Visibility, Ask) || H.ImpactNormal.Z < .9f || FMath::Abs(H.ImpactPoint.Z - Foot.Z) > 260) continue; const FVector D = (Foot - P).GetSafeNormal2D(); const FRotator Rot(0, FMath::RadiansToDegrees(FMath::Atan2(D.Y, D.X)) - 90, 0); const FVector At = H.ImpactPoint;
		if (Baku::ByStairs(At)) continue;
		if (GetWorld()->OverlapBlockingTestByChannel(At + FVector(0, 0, 190), Rot.Quaternion(), ECC_Visibility, FCollisionShape::MakeBox(FVector(bPyramid ? 680 : 235, bPyramid ? 680 : 335, 120)), Ask)) continue; float Low = 0, High = 0; for (const FVector2D& Q : { FVector2D(1, 1), FVector2D(-1, 1), FVector2D(1, -1), FVector2D(-1, -1) }) { const FVector Z = At + Rot.RotateVector(FVector(Q.X * Half * .65, Q.Y * Half, 0)); if (GetWorld()->LineTraceSingleByChannel(H, Z + FVector(0, 0, 300), Z - FVector(0, 0, 400), ECC_Visibility, Ask)) { Low = FMath::Min(Low, H.ImpactPoint.Z - At.Z); High = FMath::Max(High, H.ImpactPoint.Z - At.Z); } else Low = -999; } if (Low < -95 || High > 60) continue; Best = FTransform(Rot, At + FVector(0, 0, FMath::Min(0.f, High) - 4)); bOk = true;
	}
	Tried++; if (!bOk) { FVector P = P0; { double BD = 1e18; for (const FVector& Q : C.Paths) { const double D = FVector::DistSquared2D(Q, P0); if (D < BD) { BD = D; P = Q; } } } Doors.Add({ S, K, FTransform(FRotator::ZeroRotator, P) }); DoorParts.Add(nullptr); return; }
	auto* M = NewObject<UStaticMeshComponent>(this); M->SetupAttachment(RootComponent); M->SetStaticMesh(Shape(bPyramid ? TEXT("Pyramid") : TEXT("Entrance"))); M->SetWorldTransform(Best); M->SetCollisionProfileName(TEXT("BlockAll")); M->SetCullDistance(60000); M->RegisterComponent(); Dress(M, S); Doors.Add({ S, K, FTransform(Best.GetRotation(), Best.TransformPosition(FVector(0, bPyramid ? 860 : 60, 0))) }); DoorParts.Add(M);
}
// ---- under the ground
void ABakuMetro::Show(int32 S)
{
	auto* G = ABakuGuide::Get(this); Station = S; const auto& L = LookOf(S, G->Stations[S].Name); Hall->SetStaticMesh(Shape(*FString::Printf(TEXT("Hall_s%d"), S))); Hall->SetWorldLocationAndRotation(HallAt, FRotator(0, OneTrack(S) ? 180 : 0, 0)); Hall->SetCollisionProfileName(TEXT("BlockAll")); Hall->SetVisibility(true); Dress(Hall, S);
	const float Y = L.Kind == 1 ? 390 : L.Kind == 2 ? 480 : 380; for (int32 I = 0; I < Lamps.Num(); I++) { const float Z = -39 + (I / 2) * 13.f; Lamps[I]->SetWorldLocation(HallAt + FVector((I % 2 ? 1 : -1) * (L.Kind == 1 ? (I / 2 % 2 ? 710 : 60) : 460), Z * 100, Y - 30)); Lamps[I]->SetIntensity(L.Kind == 1 ? 900 : 800); }
	FRandomStream R(S * 77 + 5); for (int32 I = 0; I < Folk.Num(); I++) { Folk[I]->SetVisibility(true); ABakuPeople::Dress(Folk[I], R.RandHelper(FMath::Max(1, ABakuPeople::Models()))); const float X = (R.FRand() < .5f || OneTrack(S) ? -1 : 1) * R.FRandRange(380, 480), Z = R.FRandRange(-3700, 3700); Folk[I]->SetWorldLocationAndRotation(HallAt + FVector(X, Z, 0), FRotator(0, (X > 0 ? -90 : 90) + R.FRandRange(-50, 50), 0)); }
	Trains[0].T = 14; Trains[1].T = 34; bRide = false; Coach->SetVisibility(false); Write(); MoveTrains(0); if (auto* Sk = Cast<ABakuSky>(UGameplayStatics::GetActorOfClass(this, ABakuSky::StaticClass()))) Sk->SetInside(true, true); News = G->Stations[S].Name + TEXT(" stansiyası"); Clock = 5;
}
void ABakuMetro::Place(ABakuWalker* W, const FVector& At, float Yaw) { W->SetActorLocationAndRotation(At + FVector(0, 0, 96), FRotator(0, Yaw, 0), false, nullptr, ETeleportType::TeleportPhysics); if (auto* PC = Cast<APlayerController>(W->GetController())) PC->SetControlRotation(FRotator(-5, Yaw, 0)); }
void ABakuMetro::Enter(ABakuWalker* W, int32 S, int32 K) { Exit = K; Show(S); const float E = K % 2 && !OneEnd(S) ? -1 : 1; Place(W, HallAt + FVector(0, E * 5250, 240), -90 * E); }
// 46 seconds between two trains of one direction: in from the dark, 15 s at the platform, out again
void ABakuMetro::MoveTrains(float Dt)
{
	for (int32 S = 0; S < 2; S++)
	{
		auto& T = Trains[S]; const bool bEnd = Station >= 0 && NextStop(S) < 0 && Towards(S).IsEmpty(); T.T = FMath::Fmod(T.T + Dt, 46.f); float Z = 1e6; const float A = T.T; if (A < 9) Z = -FMath::Square(9 - A) * 1.55f; else if (A < 24) Z = 0; else if (A < 33) Z = FMath::Square(A - 24) * 1.1f; if (S == 1 && OneTrack(Station)) Z = 1e6; T.bStands = A >= 9 && A < 24; T.Z = Z; const float D = S == 0 ? 1 : -1; for (int32 I = 0; I < 4; I++) { auto* C = Cars[S * 4 + I].Get(); const bool bShow = Z < 1e5; if (C->IsVisible() != bShow) C->SetVisibility(bShow); if (bShow) C->SetWorldLocationAndRotation(HallAt + FVector(-D * 760, D * (Z + 29.7f - I * 19.8f) * 100, -112), FRotator(0, (D > 0 ? 0 : 180) + (I == 3 ? 180 : 0), 0)); }
		// qapılar: qatar dayananda perron tərəfdəkilər yana sürüşür, getməzdən əvvəl bağlanır
		{ const bool bShow = Z < 1e5; const float Open = bEnd ? 0 : FMath::SmoothStep(9.7f, 11.4f, A) * (1 - FMath::SmoothStep(21.4f, 23.1f, A)); static const float At[2][4] = { { -7.1f, -2.42f, 2.22f, 6.72f }, { -7.1f, -2.37f, 2.37f, 7.1f } }; for (int32 L = 0; L < 2; L++) { auto* M = Leaves[S * 2 + L].Get(); if (M->IsVisible() != bShow) M->SetVisibility(bShow); if (!bShow) continue; TArray<FTransform> P; for (int32 I = 0; I < 4; I++) { const FTransform Car = Cars[S * 4 + I]->GetComponentTransform(); const bool bHead = I == 0 || I == 3; for (int32 K = 0; K < 4; K++) for (int32 Q = 0; Q < 2; Q++) { const bool bPlatform = (Q == 0) != (I == 3); const float O = bPlatform ? Open * 66 : 0; P.Add(FTransform(FRotator(0, Q ? 180 : 0, 0), FVector(Q ? -O * .03f : O * .03f, At[bHead ? 0 : 1][K] * 100 + ((L == 0) != (Q == 1) ? O : -O), 0)) * Car); } } M->BatchUpdateInstancesTransforms(0, P, true, true, true); } } if (bEnd && Z < 1e5) T.bStands = false;
		if (A < 9 || (A > 24 && A < 33)) Rumble = FMath::Max(Rumble, .8f * FMath::Clamp(1 - FMath::Abs(Z) / 130, 0.f, 1.f));
	}
}
float ABakuMetro::TrainStands(int32 S) const { return Trains[S].bStands ? 24 - Trains[S].T : 0; }
FString ABakuMetro::Ask(const FVector& At)
{
	auto* G = ABakuGuide::Get(this); if (!G) return FString(); if (bRide) return Speed < .5f && Dwell > 0 ? TEXT("E  Düş: ") + G->Stations[Station].Name : FString();
	if (Station >= 0) { const FVector L = At - HallAt; if (FMath::Abs(L.Y) > 5080 && L.Z > 150) { const int32 T = G->Stations[Station].Twin; return L.Y < 0 && T >= 0 ? FString::Printf(TEXT("E  Keçid: %s, %s"), *G->Stations[T].Name, *G->Lines[G->Stations[T].Line].Name.ToLower()) : TEXT("E  Şəhərə çıx"); } if (FMath::Abs(L.X) > 380 && FMath::Abs(L.Y) < 3900) { const int32 S = L.X < 0 ? 0 : 1; const FString To = Towards(S); return Trains[S].bStands ? FString::Printf(TEXT("E  Qatara min: %s istiqaməti"), *To) : To.IsEmpty() ? TEXT("Bu tərəf son stansiyadır, o biri tərəfə keç") : FString::Printf(TEXT("%s istiqaməti: qatar %d saniyəyə gəlir"), *To, FMath::Max(1, FMath::RoundToInt(FMath::Fmod(55 - Trains[S].T, 46.f)))); } return FString(); }
	for (const auto& D : Doors) if (FVector::DistSquared(D.At.GetLocation(), At) < 9.6e4 + 4e4) return FString::Printf(TEXT("E  Metro: %s"), *G->Stations[D.Station].Name); return FString();
}
void ABakuMetro::Ride(ABakuWalker* W, int32 Side)
{
	auto* G = ABakuGuide::Get(this); Line = G->Stations[Station].Line; Dir = Side == 0 ? 1 : -1; Stop = NextStop(Side); if (Stop < 0) return; bRide = true; Way = Speed = 0; Dwell = 0; Trip = FMath::Clamp(FVector::Dist2D(G->Stations[Station].At, G->Stations[Stop].At) / 100, 700., 3000.) * .16f; Hall->SetVisibility(false); Hall->SetCollisionEnabled(ECollisionEnabled::NoCollision); for (auto& C : Cars) C->SetVisibility(false); for (auto& C : Leaves) C->SetVisibility(false); Coach->SetVisibility(true); Tell(G->Stations[Stop].Name);
	const auto Names = Coach->GetMaterialSlotNames(); Tunnel.Reset(); for (int32 I = 0; I < Names.Num(); I++) { const FString N = Names[I].ToString(); if (N == TEXT("T_tunnel")) { if (auto* D = Coach->CreateDynamicMaterialInstance(I)) Tunnel.Add(D); } if (N == TEXT("T_line")) if (auto* D = Coach->CreateDynamicMaterialInstance(I)) D->SetTextureParameterValue(TEXT("Base"), Scheme(Line, Station)); }
	for (int32 I = 0; I < Lamps.Num(); I++) { Lamps[I]->SetWorldLocation(CoachAt + FVector(0, (-8.4 + I * 1.4) * 100, 195)); Lamps[I]->SetIntensity(I < 13 ? 90 : 0); } FRandomStream R(FMath::Rand()); for (int32 I = 0; I < Folk.Num(); I++) { const bool b = I < 7; Folk[I]->SetVisibility(b); if (b) Folk[I]->SetWorldLocationAndRotation(CoachAt + FVector((I % 2 ? 1 : -1) * R.FRandRange(35, 60), -760 + I * 250 + R.FRandRange(-40, 40), 0), FRotator(0, R.FRandRange(0, 360), 0)); }
	Place(W, CoachAt + FVector(0, 120, 0), 90); News = FString::Printf(TEXT("Növbəti stansiya: %s"), *G->Stations[Stop].Name); Clock = 7;
}
void ABakuMetro::Leave(ABakuWalker* W, bool bFar)
{
	auto* G = ABakuGuide::Get(this); const auto& S = G->Stations[Station]; if (bFar && S.Doors.Num() > 1) Exit = (Exit + S.Doors.Num() / 2) % S.Doors.Num(); const int32 Was = Station; FVector Door; Below(this, Door); FQuat Rot = FQuat::Identity; bool bBuilt = false; for (int32 I = 0; I < Doors.Num(); I++) if (Doors[I].Station == Was && Doors[I].Door == Exit) { Door = Doors[I].At.GetLocation(); Rot = Doors[I].At.GetRotation(); bBuilt = DoorParts[I] != nullptr; }
	Station = -1; bRide = false; Hall->SetVisibility(false); Hall->SetCollisionEnabled(ECollisionEnabled::NoCollision); Coach->SetVisibility(false); for (auto& C : Cars) C->SetVisibility(false); for (auto& C : Leaves) C->SetVisibility(false); for (auto& L : Lamps) L->SetIntensity(0); for (auto& P : Folk) P->SetVisibility(false); if (auto* Sk = Cast<ABakuSky>(UGameplayStatics::GetActorOfClass(this, ABakuSky::StaticClass()))) Sk->SetInside(false);
	const FVector To = Door + Rot.RotateVector(FVector(0, bBuilt ? 390 : 0, 0)); if (auto* Wd = ABakuWorld::Get(this)) { Wd->Rush(To); if (!bBuilt || !Wd->Solid(To)) { FVector P = To; const auto& C = Baku::City(); double BD = 1e18; for (const FVector& Q : C.Paths) { const double D = FVector::DistSquared2D(Q, To); if (D < BD) { BD = D; P = Q; } } Place(W, P + FVector(0, 0, 25), Rot.Rotator().Yaw + 90); W->Hold(false); News.Empty(); return; } } FHitResult H; FCollisionQueryParams Q(NAME_None, true, W); FVector At = To + FVector(0, 0, 100); if (GetWorld()->LineTraceSingleByChannel(H, To + FVector(0, 0, 250), To - FVector(0, 0, 900), ECC_Visibility, Q)) At = H.ImpactPoint; Place(W, At, Rot.Rotator().Yaw + 90); News.Empty();
}
bool ABakuMetro::Use(ABakuWalker* W)
{
	const FVector At = W->GetActorLocation(); auto* G = ABakuGuide::Get(this); if (!G || Ask(At).IsEmpty()) return Station >= 0; if (bRide) { const int32 S = Dir > 0 ? 0 : 1; Exit = 0; Show(Station); Trains[S].T = 13; MoveTrains(0); Place(W, HallAt + FVector(S == 0 ? -430 : 430, 0, 0), S == 0 ? 0 : 180); return true; }
	if (Station >= 0) { const FVector L = At - HallAt; if (FMath::Abs(L.Y) > 5080 && L.Z > 150) { const int32 T = G->Stations[Station].Twin; if (L.Y < 0 && T >= 0) Enter(W, T, 0); else Leave(W, !OneEnd(Station) && (L.Y < 0) != (Exit % 2 == 1)); } else { const int32 S = L.X < 0 ? 0 : 1; if (Trains[S].bStands) Ride(W, S); } return true; }
	for (const auto& D : Doors) if (FVector::DistSquared(D.At.GetLocation(), At) < 1.4e5) { Enter(W, D.Station, D.Door); return true; } return false;
}
void ABakuMetro::Tick(float Dt)
{
	Super::Tick(Dt); Face(Dt); static const bool bTest = FParse::Param(FCommandLine::Get(), TEXT("BakuMetroTest")); if (bTest) Test(Dt); Rumble = FMath::Max(0.f, Rumble - Dt * .7f); Clock -= Dt; if (Clock <= 0) News.Empty(); auto* G = ABakuGuide::Get(this); if (!G) return; const float Now = GetWorld()->GetTimeSeconds();
	if (bRide)
	{
		// speeds up, runs, slows down before the station; the tunnel lamps fly past the windows
		if (Dwell > 0) { Speed = 0; Dwell -= Dt; if (Dwell <= 0) { const auto& L = G->Lines[Line].Stops; const int32 I = L.IndexOfByKey(Station) + Dir; if (L.IsValidIndex(I)) { Stop = L[I]; Trip = FMath::Clamp(FVector::Dist2D(G->Stations[Station].At, G->Stations[Stop].At) / 100, 700., 3000.) * .16f; Way = 0; News = FString::Printf(TEXT("Növbəti stansiya: %s"), *G->Stations[Stop].Name); Tell(G->Stations[Stop].Name); Clock = 7; } else Dwell = 1; } }
		else { const float Rest = Trip - Way, Top = 17; Speed = FMath::Min(FMath::Min(Speed + 1.6f * Dt, Top), FMath::Sqrt(FMath::Max(.3f, 2 * 1.5f * Rest))); Way += Speed * Dt; if (Way >= Trip - .15f) { Station = Stop; Exit = 0; Dwell = 14; Speed = 0; News = FString::Printf(TEXT("%s stansiyası"), *G->Stations[Station].Name); Clock = 8; const auto Names = Coach->GetMaterialSlotNames(); for (int32 I = 0; I < Names.Num(); I++) if (Names[I] == TEXT("T_line")) if (auto* D = Cast<UMaterialInstanceDynamic>(Coach->GetMaterial(I))) D->SetTextureParameterValue(TEXT("Base"), Scheme(Line, Station)); } }
		static float Shift = 0; Shift = FMath::Fmod(Shift + Speed * Dt * Dir, 5200.f); for (auto& T : Tunnel) { T->SetScalarParameterValue(TEXT("Shift"), Shift); T->SetScalarParameterValue(TEXT("Stand"), Dwell > 0 ? 1 : 0); } Rumble = FMath::Max(Rumble, .25f + Speed / 30); Coach->SetWorldLocation(CoachAt + FVector(FMath::Sin(Now * 7) * .25f, 0, FMath::Sin(Now * 11) * .2f) * Speed / 17); return;
	}
	if (Station >= 0) { MoveTrains(Dt); return; }
	if (Now < NextDoors) return; NextDoors = Now + .6f; auto* W = ABakuWorld::Get(this); FVector Me; if (const auto* P = UGameplayStatics::GetPlayerPawn(this, 0)) Me = P->GetActorLocation(); else return; if (const auto* PC = UGameplayStatics::GetPlayerController(this, 0); PC && PC->PlayerCameraManager && PC->GetViewTarget() != PC->GetPawn()) Me = PC->PlayerCameraManager->GetCameraLocation();
	for (int32 I = Doors.Num() - 1; I >= 0; I--) if (FVector::DistSquared2D(Doors[I].At.GetLocation(), Me) > 6.4e9) { if (DoorParts[I]) DoorParts[I]->DestroyComponent(); Doors.RemoveAt(I); DoorParts.RemoveAt(I); } int32 Made = 0;
	for (int32 S = 0; S < G->Stations.Num() && Made < 1; S++) for (int32 K = 0; K < G->Stations[S].Doors.Num() && Made < 1; K++) { const FVector& D = G->Stations[S].Doors[K]; if (FVector::DistSquared2D(D, Me) > 2.5e9 || (W && !W->Solid(D)) || Doors.ContainsByPredicate([&](const FDoor& Q) { return Q.Station == S && Q.Door == K; })) continue; Put(S, K); Made++; }
}

// -BakuMetroTest [-MetroAt=Sahil]: street door, hall, train, ride, next station, back to the street, then all halls; -MetroHalls only the halls (metro_h<n>a, metro_h<n>b)
void ABakuMetro::Test(float Dt)
{
	static int32 Step = 0, S = -1, Seen = 0; static float T = 0, Limit = 0; T += Dt; Limit += Dt; auto* G = ABakuGuide::Get(this); auto* PC = GetWorld()->GetFirstPlayerController(); auto* W = PC ? Cast<ABakuWalker>(PC->GetPawn()) : nullptr; if (!W || !G || !G->Stations.Num()) return; auto Shot = [](const TCHAR* N) { FScreenshotRequest::RequestScreenshot(Baku::Shots() / FString::Printf(TEXT("metro_%s.png"), N), true, false); }; auto Go = [&]() { Step++; T = 0; }; if (Limit > 170) { UE_LOG(LogTemp, Error, TEXT("BAKU METRO TEST stuck at step %d"), Step); FPlatformMisc::RequestExit(false); return; }
	switch (Step)
	{
	case 0: if (T > 3 && FParse::Param(FCommandLine::Get(), TEXT("MetroHalls"))) { W->Hold(true); Step = 18; T = 0; } else if (T > 3) { FString N = TEXT("Sahil"); FParse::Value(FCommandLine::Get(), TEXT("MetroAt="), N); for (int32 I = 0; I < G->Stations.Num(); I++) if (ABakuGuide::Plain(G->Stations[I].Name).Contains(ABakuGuide::Plain(N))) { S = I; break; } const FVector D = G->Stations[S].Doors[0]; if (auto* Wd = ABakuWorld::Get(this)) Wd->Rush(D); W->Hold(true); W->SetActorLocation(D + FVector(0, 1500, 3000), false, nullptr, ETeleportType::TeleportPhysics); Go(); } break;
	case 1: if (T > 9) { int32 K = -1; for (int32 I = 0; I < Doors.Num(); I++) if (Doors[I].Station == S && (K < 0 || DoorParts[I])) K = I; if (K < 0) { UE_LOG(LogTemp, Error, TEXT("BAKU METRO no door")); Step = 90; break; } const FTransform D = Doors[K].At; Place(W, D.TransformPosition(FVector(420, 560, 0)), D.Rotator().Yaw - 128); UE_LOG(LogTemp, Display, TEXT("BAKU METRO doors near %s: %d, built %d"), *G->Stations[S].Name, Doors.Num(), DoorParts.FilterByPredicate([](const auto& Q) { return Q != nullptr; }).Num()); Go(); } break;
	case 2: if (T > 2.5f) { Shot(TEXT("1_giris")); Go(); } break;
	case 3: if (T > .8f) { for (const auto& D : Doors) if (D.Station == S) { W->SetActorLocation(D.At.TransformPosition(FVector(0, 200, 100)), false, nullptr, ETeleportType::TeleportPhysics); break; } Go(); } break;
	case 4: if (T > .6f) { const FString Q = Ask(W->GetActorLocation()); const bool b = Use(W); UE_LOG(LogTemp, Display, TEXT("BAKU METRO prompt '%s' used %d now at station %d"), *Q, b, Station); Go(); } break;
	case 5: if (T > 1.2f) { Shot(TEXT("2_pilleken")); Go(); } break;
	case 6: if (T > .6f) { if (FParse::Param(FCommandLine::Get(), TEXT("MetroPanel"))) Place(W, HallAt + FVector(-440, 3150, 0), 108); else Place(W, HallAt + FVector(-330, 2600, 0), -100); Go(); } break;
	case 7: if (T > 1.5f) { Shot(TEXT("3_zal")); Go(); if (FParse::Param(FCommandLine::Get(), TEXT("MetroPanel"))) Step = 60; } break;
	case 60: if (T > 1) { UE_LOG(LogTemp, Display, TEXT("BAKU METRO DONE")); FPlatformMisc::RequestExit(false); Step = 61; } break;
	case 8: if (T > .6f) { Place(W, HallAt + FVector(-400, 900, 0), -120); Go(); } break;
	case 9: if (Trains[0].bStands && T > 1) { Shot(TEXT("4_qatar")); Go(); } break;
	case 10: if (T > .6f) { const FString Q = Ask(W->GetActorLocation()); Use(W); UE_LOG(LogTemp, Display, TEXT("BAKU METRO '%s' riding %d to %s, %.0f m"), *Q, bRide, Stop >= 0 ? *G->Stations[Stop].Name : TEXT("-"), Trip); Go(); } break;
	case 11: if (T > 7) { Shot(TEXT("5_vaqon")); Go(); } break;
	case 12: if (Dwell > 0) { UE_LOG(LogTemp, Display, TEXT("BAKU METRO arrived at %s after %.0f s"), *G->Stations[Station].Name, T + 7); Go(); } break;
	case 13: if (T > 1.5f) { Shot(TEXT("6_catdi")); Go(); } break;
	case 14: if (T > .6f) { Use(W); Go(); } break;
	case 15: if (T > 1.5f) { Shot(TEXT("7_novbeti")); Go(); } break;
	case 16: if (T > .6f) { Leave(W, false); Go(); } break;
	case 17: if (T > 6) { const FVector P = W->GetActorLocation(); UE_LOG(LogTemp, Display, TEXT("BAKU METRO outside at %.0f, %.0f, height %.1f, street %s, %s"), -P.X / 100, P.Y / 100, P.Z / 100, *G->Street, *G->District); Shot(TEXT("8_cixis")); Go(); } break;
	case 18: if (T > .8f) { if (!FParse::Param(FCommandLine::Get(), TEXT("MetroHalls"))) { Step = 90; break; } if (Seen >= G->Stations.Num()) { UE_LOG(LogTemp, Display, TEXT("BAKU METRO all %d halls shown"), Seen); Step = 90; break; } Enter(W, Seen, 0); Place(W, HallAt + FVector(LookOf(Seen, G->Stations[Seen].Name).Kind == 1 ? 0 : OneTrack(Seen) ? -300 : -150, 3300, 0), LookOf(Seen, G->Stations[Seen].Name).Kind == 1 ? -92 : -84); Trains[0].T = 11.8f; MoveTrains(0); T = 0; Step = 19; } break;
	case 19: if (T > 1.1f) { Shot(*FString::Printf(TEXT("h%da"), Seen)); T = 0; Step = 20; } break;
	case 20: if (T > .35f) { const bool b = LookOf(Seen, G->Stations[Seen].Name).Kind == 1; if (Seen == 7) Place(W, HallAt + FVector(-400, 4140, 0), -128); else Place(W, HallAt + FVector(b ? -480 : -120, 1500, 0), OneTrack(Seen) ? -35 : -140); Trains[0].T = 13; T = 0; Step = 21; } break;
	case 21: if (T > .7f) { Shot(*FString::Printf(TEXT("h%db"), Seen)); T = 0; Step = 22; } break;
	case 22: if (T > .35f) { Seen++; T = 1; Step = 18; } break;
	case 90: UE_LOG(LogTemp, Display, TEXT("BAKU METRO TEST DONE")); FPlatformMisc::RequestExit(false); Step = 91; break;
	}
}
