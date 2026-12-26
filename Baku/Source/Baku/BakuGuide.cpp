#include "BakuGuide.h"
#include "BakuCar.h"
#include "BakuCity.h"
#include "BakuMetro.h"
#include "BakuRooms.h"
#include "BakuWorld.h"
#include "CanvasItem.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Dom/JsonObject.h"
#include "Engine/Canvas.h"
#include "Engine/CanvasRenderTarget2D.h"
#include "Engine/Font.h"
#include "Engine/StaticMesh.h"
#include "UObject/StrongObjectPtr.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Fonts/CompositeFont.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Styling/CoreStyle.h"

using namespace Baku;
static const int32 CellCount = 64;   // name plates in one picture: 2 columns, 32 rows
ABakuGuide::ABakuGuide()
{
	PrimaryActorTick.bCanEverTick = true; RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	for (int32 K = 0; K < 2; K++) { auto* C = CreateDefaultSubobject<UInstancedStaticMeshComponent>(K ? TEXT("Posts") : TEXT("Plates")); C->SetupAttachment(RootComponent); C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetCullDistances(9000, 11000); (K ? Posts : Plates) = C; } Plates->NumCustomDataFloats = 1; Plates->SetCastShadow(false);
}
ABakuGuide* ABakuGuide::Get(const UObject* O) { static TWeakObjectPtr<ABakuGuide> G; UWorld* W = O ? O->GetWorld() : nullptr; if (!W) return nullptr; if (!G.IsValid() || G->GetWorld() != W) { TActorIterator<ABakuGuide> I(W); G = I ? *I : nullptr; } return G.Get(); }
void ABakuGuide::BeginPlay()
{
	Super::BeginPlay(); FString S; TSharedPtr<FJsonObject> J; if (FFileHelper::LoadFileToString(S, *(FPaths::ProjectContentDir() / TEXT("BakuData/geo.json"))) && FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(S), J) && J)
	{
		auto At = [](double X, double Z) { return ToWorld(X, 0, Z); };
		for (auto& V : J->GetArrayField(TEXT("areas"))) { auto O = V->AsObject(); Areas.Add({ O->GetStringField(TEXT("n")), At(O->GetNumberField(TEXT("x")), O->GetNumberField(TEXT("z"))), O->GetIntegerField(TEXT("k")) }); }
		for (auto& V : J->GetArrayField(TEXT("metro"))) { auto O = V->AsObject(); FStation T; T.Name = O->GetStringField(TEXT("n")); T.At = At(O->GetNumberField(TEXT("x")), O->GetNumberField(TEXT("z"))); T.Line = O->GetIntegerField(TEXT("l")); O->TryGetNumberField(TEXT("t"), T.Twin); for (auto& E : O->GetArrayField(TEXT("e"))) { const auto& P = E->AsArray(); T.Doors.Add(At(P[0]->AsNumber(), P[1]->AsNumber())); } Stations.Add(T); }
		for (auto& V : J->GetArrayField(TEXT("lines"))) { auto O = V->AsObject(); FLine L; L.Name = O->GetStringField(TEXT("n")); L.Color = FLinearColor(FColor::FromHex(O->GetStringField(TEXT("c")))); for (auto& Q : O->GetArrayField(TEXT("s"))) if (Q->AsNumber() >= 0) L.Stops.Add((int32)Q->AsNumber()); Lines.Add(L); }
	}
	else UE_LOG(LogTemp, Error, TEXT("BAKU geo.json missing"));
	const auto& C = City(); In.SetNum(C.Nodes.Num()); for (int32 I = 0; I < C.Edges.Num(); I++) In[C.Edges[I].B].Add(I);
	auto* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")); auto* Rod = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder")); Plates->SetStaticMesh(Cube); Posts->SetStaticMesh(Rod); CellText.SetNum(CellCount);
	Atlas = UCanvasRenderTarget2D::CreateCanvasRenderTarget2D(this, UCanvasRenderTarget2D::StaticClass(), 2048, 2048); Atlas->bAutoGenerateMips = true; Atlas->ClearColor = FLinearColor(.004f, .03f, .16f, 1); Atlas->OnCanvasRenderTargetUpdate.AddDynamic(this, &ABakuGuide::Paint); Atlas->UpdateResource();
	if (auto* M = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Autos/M_StreetName.M_StreetName"))) { auto* D = UMaterialInstanceDynamic::Create(M, this); D->SetTextureParameterValue(TEXT("Base"), Atlas); Plates->SetMaterial(0, D); } if (auto* M = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Autos/M_Post.M_Post"))) Posts->SetMaterial(0, M);
	UE_LOG(LogTemp, Display, TEXT("BAKU guide: %d districts, %d stations"), Areas.Num(), Stations.Num());
}
void ABakuGuide::Paint(UCanvas* Canvas, int32 W, int32 H)
{
	for (int32 I = 0; I < CellCount; I++) if (!CellText[I].IsEmpty())
	{
		const float X = (I % 2) * W / 2, Y = (I / 2) * H / 32; FCanvasTileItem Edge(FVector2D(X + 4, Y + 3), FVector2D(W / 2 - 8, H / 32 - 6), FLinearColor(.85f, .87f, .9f)); Canvas->DrawItem(Edge); FCanvasTileItem Back(FVector2D(X + 8, Y + 6), FVector2D(W / 2 - 16, H / 32 - 12), FLinearColor(.006f, .04f, .22f)); Canvas->DrawItem(Back);
		int32 Size = 31; float TW = 0, TH = 0; const float Room = W / 2 - 44; FSlateFontInfo F = Letters(true, Size); const int32 Guess = FMath::Max(1, CellText[I].Len()); Size = FMath::Min(31, FMath::FloorToInt(Room / (Guess * .78f))); F = Letters(true, Size); FCanvasTextItem T(FVector2D(X + W / 4, Y + H / 64), FText::FromString(CellText[I]), F, FLinearColor::White); T.bCentreX = T.bCentreY = true; Canvas->DrawItem(T);
	}
}
FString ABakuGuide::Plain(const FString& T)
{
	FString O; O.Reserve(T.Len()); for (TCHAR C : T) { switch (C) { case 0x259: case 0x18F: C = 'e'; break; case 0x131: case 0x130: case 'I': C = 'i'; break; case 0x15F: case 0x15E: C = 's'; break; case 0x11F: case 0x11E: C = 'g'; break; case 0xE7: case 0xC7: C = 'c'; break; case 0xF6: case 0xD6: C = 'o'; break; case 0xFC: case 0xDC: C = 'u'; break; default: C = FChar::ToLower(C); } O.AppendChar(C); } return O;
}
const ABakuGuide::FArea* ABakuGuide::AreaAt(const FVector& W) const { const FArea* B = nullptr; double BD = 3600; for (const auto& A : Areas) { const double D = FVector::Dist2D(A.At, W) / 100 * (A.Kind == 1 ? 1 : 1.9); if (D < BD) { BD = D; B = &A; } } return B; }
FVector ABakuGuide::Heading() const { const APawn* P = UGameplayStatics::GetPlayerPawn(this, 0); const auto* C = Cast<ABakuCar>(P); return C ? C->Nose() : P ? P->GetActorForwardVector() : FVector::ForwardVector; }
void ABakuGuide::Where(const FVector& Me)
{
	if (const auto* Mt = ABakuMetro::Get(this); Mt && Mt->Station >= 0) { Street = Stations[Mt->Station].Name + TEXT(" metrosu"); District = Lines[Stations[Mt->Station].Line].Name; return; }
	const auto* S = City().StreetAt(Me, 2600); if (S) Street = S->Name; else { const auto* N = City().StreetAt(Me, 16000); Street = N ? N->Name + TEXT(" yaxınlığı") : FString(); } const auto* A = AreaAt(Me); District = A ? A->Name : TEXT("Bakı");
}
// ---- the route
bool ABakuGuide::Plan(const FVector& From, const FVector& Dir)
{
	const auto& C = City(); Edges.Reset(); Route.Reset(); auto Near = [&C](const FVector& P, const FVector* D, bool bWalk) { int32 Best = -1; double BD = 1e18; const FIntPoint K(FMath::FloorToInt32(P.X / 6000), FMath::FloorToInt32(P.Y / 6000)); for (int32 R = 0; R < 14 && Best < 0; R++) for (int32 X = -R; X <= R; X++) for (int32 Y = -R; Y <= R; Y++) { if (FMath::Max(FMath::Abs(X), FMath::Abs(Y)) != R && R) continue; for (int32 X2 = R ? 0 : -1; X2 <= (R ? 0 : 1); X2++) for (int32 Y2 = R ? 0 : -1; Y2 <= (R ? 0 : 1); Y2++) if (const auto* L = C.EdgeGrid.Find(K + FIntPoint(X + X2, Y + Y2))) for (int32 I : *L) { const auto& E = C.Edges[I]; const FVector A = C.Nodes[E.A], B = C.Nodes[E.B]; double S = FMath::PointDistToSegment(FVector(P.X, P.Y, 0), FVector(A.X, A.Y, 0), FVector(B.X, B.Y, 0)); if (D && !bWalk && FVector::DotProduct((B - A).GetSafeNormal2D(), D->GetSafeNormal2D()) < 0) S += 2500; if (S < BD) { BD = S; Best = I; } } } return Best; };
	const int32 S = Near(From, &Dir, bWalk), T = Near(Goal, nullptr, true); if (S < 0 || T < 0) return false; const int32 A = C.Edges[S].B, Z1 = C.Edges[T].A, Z2 = C.Edges[T].B;
	static TArray<float> Cost; static TArray<int32> Via; static TArray<int32> Stamp; static int32 Now = 0; if (Cost.Num() != C.Nodes.Num()) { Cost.SetNumUninitialized(C.Nodes.Num()); Via.SetNumUninitialized(C.Nodes.Num()); Stamp.Init(0, C.Nodes.Num()); } Now++;
	struct FQ { float F; int32 N; bool operator<(const FQ& O) const { return F < O.F; } }; TArray<FQ> Heap; auto Hx = [&](int32 N) { return (float)FVector::Dist2D(C.Nodes[N], Goal) / 100 / (bWalk ? 1.6f : 24.f); }; Cost[A] = 0; Via[A] = -1; Stamp[A] = Now; Heap.HeapPush({ Hx(A), A }); int32 End = -1, Steps = 0;
	while (Heap.Num() && ++Steps < 700000)
	{
		FQ Q; Heap.HeapPop(Q, EAllowShrinking::No); const int32 N = Q.N; if (Q.F > Cost[N] + Hx(N) + .01f) continue; if (N == Z1 || N == Z2) { End = N; break; }
		auto Go = [&](int32 I, int32 M) { const auto& E = C.Edges[I]; const float L = FVector::Dist2D(C.Nodes[E.A], C.Nodes[E.B]) / 100, V = bWalk ? 1.6f : (E.Speed > 0 ? E.Speed : E.W >= 12 ? 60.f : E.W >= 8 ? 42.f : 24.f) / 3.6f; const float K = Cost[N] + L / V + (bWalk ? 0 : .8f); if (Stamp[M] != Now || K < Cost[M]) { Stamp[M] = Now; Cost[M] = K; Via[M] = I; Heap.HeapPush({ K + Hx(M), M }); } };
		for (int32 I : C.Out[N]) Go(I, C.Edges[I].B); if (bWalk) for (int32 I : In[N]) Go(I, C.Edges[I].A);
	}
	if (End < 0) return false; int32 N = End; TArray<FVector> Back; Back.Add(FVector(Goal.X, Goal.Y, C.Nodes[End].Z)); while (true) { Back.Add(C.Nodes[N]); const int32 I = Via[N]; if (I < 0) break; Edges.Add(I); N = C.Edges[I].B == N ? C.Edges[I].A : C.Edges[I].B; } Edges.Add(S); Algo::Reverse(Edges); Algo::Reverse(Back); Route = Back; return true;
}
void ABakuGuide::Aim(const FVector& W, const FString& Name)
{
	const APawn* P = UGameplayStatics::GetPlayerPawn(this, 0); if (!P) return; bWalk = !P->IsA(ABakuCar::StaticClass()); Goal = W; GoalName = Name; bGoal = true; Arrived = 0; const double T0 = FPlatformTime::Seconds(); if (!Plan(P->GetActorLocation(), Heading())) { Hint = TEXT("Yol tapılmadı"); Turn = 0; } UE_LOG(LogTemp, Display, TEXT("BAKU route to %s: %d points, %.0f ms"), *Name, Route.Num(), (FPlatformTime::Seconds() - T0) * 1000); NextRoute = 0; Follow(P->GetActorLocation());
}
void ABakuGuide::Drop() { bGoal = false; Route.Reset(); Edges.Reset(); Hint.Empty(); Turn = 0; Left = 0; }
void ABakuGuide::Follow(const FVector& Me)
{
	if (!bGoal) return; const auto& C = City(); if (FVector::Dist2D(Me, Goal) < 2600) { Drop(); Arrived = 5; return; } if (Route.Num() < 2) return;
	int32 At = 0; double BD = 1e18; const int32 Most = FMath::Min(Route.Num() - 1, 40); for (int32 I = 0; I < Most; I++) { const double D = FMath::PointDistToSegment(FVector(Me.X, Me.Y, 0), FVector(Route[I].X, Route[I].Y, 0), FVector(Route[I + 1].X, Route[I + 1].Y, 0)) + I * 4; if (D < BD) { BD = D; At = I; } } const double D0 = FVector::Dist2D(Me, Route[0]); const bool bStart = D0 < BD + 1;
	if (FMath::Min(BD, D0) > 6500 && GetWorld()->GetTimeSeconds() > NextRoute) { NextRoute = GetWorld()->GetTimeSeconds() + 2.5f; bWalk = !UGameplayStatics::GetPlayerPawn(this, 0)->IsA(ABakuCar::StaticClass()); Plan(Me, Heading()); return; }
	if (!bStart && At > 0) { Route.RemoveAt(0, At); Edges.RemoveAt(0, FMath::Min(At, Edges.Num())); }
	const int32 First = bStart ? 0 : 1; Left = FVector::Dist2D(Me, Route[First]) / 100; for (int32 I = First; I + 1 < Route.Num(); I++) Left += FVector::Dist2D(Route[I], Route[I + 1]) / 100;
	// the next real turn: a junction where the way bends or the name of the street changes with a bend
	float Run = FVector::Dist2D(Me, Route[First]) / 100; Turn = 0; Hint.Empty(); for (int32 I = First; I + 1 < Route.Num() && Run < 1500; I++)
	{
		const FVector Was = I ? Route[I] - Route[I - 1] : Route[I] - Me, Now = Route[I + 1] - Route[I]; const float A = FMath::RadiansToDegrees(FMath::Atan2(Was.X * Now.Y - Was.Y * Now.X, Was.X * Now.X + Was.Y * Now.Y)); const int32 E = I + 1; const FString To = Edges.IsValidIndex(E) ? C.Edges[Edges[E]].Name : FString(); const FString Old = Edges.IsValidIndex(E - 1) ? C.Edges[Edges[E - 1]].Name : FString();
		if (FMath::Abs(A) > 48 || (FMath::Abs(A) > 24 && !To.IsEmpty() && To != Old)) { Turn = FMath::Abs(A) > 150 ? 2 : A > 0 ? 1 : -1; Hint = FString::Printf(TEXT("%s  %s%s%s"), Run > 950 ? *FString::Printf(TEXT("%.1f km"), Run / 1000) : *FString::Printf(TEXT("%d m"), FMath::Max(0, FMath::RoundToInt(Run / 10) * 10)), Turn == 2 ? TEXT("geri dön") : Turn > 0 ? TEXT("sağa") : TEXT("sola"), To.IsEmpty() ? TEXT("") : TEXT(": "), *To); break; }
		Run += Now.Size2D() / 100;
	}
	if (Hint.IsEmpty()) Hint = Left < 400 ? FString::Printf(TEXT("%d m  %s"), FMath::RoundToInt(Left), *GoalName) : TEXT("Düz sür");
}
TArray<ABakuGuide::FHit> ABakuGuide::Find(const FString& Text, const FVector& Me) const
{
	TArray<FHit> L; const FString Q = Plain(Text).TrimStartAndEnd(); if (Q.Len() < 2) return L; const auto& C = City(); TMap<FString, int32> Has; auto Add = [&](const FString& N, const TCHAR* K, const FVector& At, float Bonus) { const FString P = Plain(N); const int32 I = P.Find(Q); if (I < 0) return; const float R = Bonus + (I == 0 ? 0 : I > 0 && P[I - 1] == ' ' ? 2 : 5) + FMath::Min(6., FVector::Dist2D(At, Me) / 400000) + P.Len() * .03f; const FString Id = FString(K) + N; if (const int32* O = Has.Find(Id)) { if (R < L[*O].Rank) { L[*O].Rank = R; L[*O].At = At; } return; } Has.Add(Id, L.Num()); L.Add({ N, K, At, R }); };
	for (const auto& S : Stations) for (const auto& D : S.Doors) Add(S.Name, TEXT("metro"), D, -2); for (const auto& P : C.Places) Add(P.Name, TEXT("məşhur yer"), P.At, -2); for (const auto& A : Areas) Add(A.Name, TEXT("rayon"), A.At, 0); for (const auto& F : C.Fronts) if (!F.bHome) Add(F.Text, TEXT("mağaza"), F.Door, 1);
	// street names repeat many times: every name is folded once
	static TMap<FString, FString> Folded; for (const auto& E : C.Edges) if (!E.Name.IsEmpty() && E.A < E.B) { FString* P = Folded.Find(E.Name); if (!P) P = &Folded.Add(E.Name, Plain(E.Name)); if (P->Contains(Q)) Add(E.Name, TEXT("küçə"), C.Nodes[E.A], .5f); }
	L.Sort([](const FHit& A, const FHit& B) { return A.Rank < B.Rank; }); if (L.Num() > 10) L.SetNum(10); return L;
}
// ---- name plates on posts at the corners around the player
void ABakuGuide::Signs(const FVector& Me)
{
	const auto& C = City(); struct FPick { double D; int32 N; }; TArray<FPick> Pick; TSet<int32> Seen; const FIntPoint K(FMath::FloorToInt32(Me.X / 6000), FMath::FloorToInt32(Me.Y / 6000)); for (int32 X = -2; X <= 2; X++) for (int32 Y = -2; Y <= 2; Y++) if (const auto* L = C.EdgeGrid.Find(K + FIntPoint(X, Y))) for (int32 I : *L) for (int32 N : { C.Edges[I].A, C.Edges[I].B }) { bool b; Seen.Add(N, &b); if (b) continue; const double D = FVector::DistSquared2D(C.Nodes[N], Me); if (D < 1.6e8 && FMath::Abs(C.Nodes[N].Z - Me.Z) < 3000) Pick.Add({ D, N }); }
	Pick.Sort([](const FPick& A, const FPick& B) { return A.D < B.D; }); TArray<FSign> Want; FCollisionQueryParams Ask(NAME_None, true, this);
	for (const auto& P : Pick)
	{
		if (Want.Num() >= 46) break; TArray<int32, TInlineAllocator<8>> Ways; TSet<int32> Peers; auto Way = [&](int32 I, int32 O) { bool b; Peers.Add(O, &b); if (!b) Ways.Add(I); }; for (int32 I : C.Out[P.N]) Way(I, C.Edges[I].B); for (int32 I : In[P.N]) Way(I, C.Edges[I].A); if (Ways.Num() < 3) continue; TSet<FString> Done; float Wide = 0; for (int32 I : Ways) Wide = FMath::Max(Wide, C.Edges[I].W); int32 Level = 0; FVector Post = FVector::ZeroVector;
		for (int32 I : Ways)
		{
			const auto& E = C.Edges[I]; if (E.Name.IsEmpty() || Done.Contains(E.Name) || Level > 1) continue; const FVector N = C.Nodes[P.N], O = C.Nodes[E.A == P.N ? E.B : E.A]; if (FVector::Dist2D(N, O) < 900) continue; const FVector D = (O - N).GetSafeNormal2D(), R(-D.Y, D.X, 0); if (Level == 0) { Post = N + D * (Wide * 50 + 260) + R * (E.W * 50 + 95); bool bRoad = false; for (int32 Q : Ways) { const auto& G = C.Edges[Q]; const FVector A = C.Nodes[G.A], B = C.Nodes[G.B]; if (FMath::PointDistToSegment(FVector(Post.X, Post.Y, 0), FVector(A.X, A.Y, 0), FVector(B.X, B.Y, 0)) < G.W * 50 + 25) bRoad = true; } if (bRoad) continue; FHitResult H; if (!GetWorld()->LineTraceSingleByChannel(H, FVector(Post.X, Post.Y, N.Z + 450), FVector(Post.X, Post.Y, N.Z - 500), ECC_Visibility, Ask) || H.ImpactNormal.Z < .8f || FMath::Abs(H.ImpactPoint.Z - N.Z) > 160) continue; Post.Z = H.ImpactPoint.Z; }
			Done.Add(E.Name); FSign S; S.Key = int64(P.N) * 4 + Level; S.Text = E.Name; S.At = Post + FVector(0, 0, 262 + Level * 30); S.Yaw = FMath::RadiansToDegrees(FMath::Atan2(D.Y, D.X)); Want.Add(S); Level++;
		}
	}
	// a cell of the picture for every name; cells of names that are gone are used again
	TSet<FString> Now; for (const auto& S : Want) Now.Add(S.Text); for (auto I = Cells.CreateIterator(); I; ++I) if (!Now.Contains(I.Key())) { CellText[I.Value()].Empty(); I.RemoveCurrent(); }
	TArray<FTransform> TP, TR; TArray<float> Cell; for (const auto& S : Want) { int32* Q = Cells.Find(S.Text); if (!Q) { int32 F = CellText.IndexOfByPredicate([](const FString& T) { return T.IsEmpty(); }); if (F < 0) continue; CellText[F] = S.Text; bDraw = true; Q = &Cells.Add(S.Text, F); } TP.Add(FTransform(FRotator(0, S.Yaw, 0), S.At + FRotator(0, S.Yaw, 0).RotateVector(FVector(86, 0, 0)), FVector(1.7, .035, .27))); Cell.Add(*Q); if (S.Key % 4 == 0) TR.Add(FTransform(FQuat::Identity, S.At - FVector(0, 0, 118), FVector(.06, .06, 3.05))); }
	Plates->ClearInstances(); Posts->ClearInstances(); if (TP.Num()) Plates->AddInstances(TP, false, true); if (TR.Num()) Posts->AddInstances(TR, false, true); for (int32 I = 0; I < Cell.Num(); I++) Plates->SetCustomDataValue(I, 0, Cell[I], I == Cell.Num() - 1); if (bDraw) { bDraw = false; Atlas->UpdateResource(); }
}
void ABakuGuide::Tick(float Delta)
{
	Super::Tick(Delta); Arrived = FMath::Max(0.f, Arrived - Delta); const APawn* P = UGameplayStatics::GetPlayerPawn(this, 0); if (!P) return; FVector Me = P->GetActorLocation(), Door; if (ABakuRooms::Inside(this, Door)) Me = Door; if (const auto* PC = UGameplayStatics::GetPlayerController(this, 0); PC && PC->GetViewTarget() != P && PC->PlayerCameraManager) Me = PC->PlayerCameraManager->GetCameraLocation(); const float Now = GetWorld()->GetTimeSeconds();
	if (Now > Next) { Next = Now + .25f; Where(Me); Follow(Me); } if (Now > NextSigns && FVector::DistSquared2D(Me, SignsAt) > 9e6) { NextSigns = Now + .7f; const auto* G = ABakuWorld::Get(this); if (!G || G->Solid(Me)) { SignsAt = Me; Signs(Me); } }
}
// Roboto Medium (Apache 2.0) has every Azerbaijani letter; the engine's own Roboto lacks the capital schwa
FSlateFontInfo ABakuGuide::Letters(bool bBold, int32 Size)
{
	static TStrongObjectPtr<UFont> F; if (!F.IsValid()) { auto* N = NewObject<UFont>(GetTransientPackage()); N->FontCacheType = EFontCacheType::Runtime; const FString File = FPaths::ConvertRelativePathToFull(FPaths::ProjectContentDir() / TEXT("BakuData/Roboto-Medium.ttf")); auto& C = N->GetMutableInternalCompositeFont(); for (const TCHAR* K : { TEXT("Regular"), TEXT("Bold") }) C.DefaultTypeface.AppendFont(K, File, EFontHinting::Default, EFontLoadingPolicy::LazyLoad); F.Reset(N); if (!FPaths::FileExists(File)) UE_LOG(LogTemp, Error, TEXT("BAKU no font %s"), *File); }
	return FSlateFontInfo(F.Get(), Size, bBold ? FName("Bold") : FName("Regular"));
}
