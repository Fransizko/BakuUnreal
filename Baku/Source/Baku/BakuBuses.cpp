#include "BakuBuses.h"
#include "BakuLanes.h"
#include "Async/Async.h"
#include "BakuCar.h"
#include "Misc/App.h"
#include "BakuCity.h"
#include "BakuGuide.h"
#include "BakuMetro.h"
#include "BakuRooms.h"
#include "BakuTraffic.h"
#include "BakuWorld.h"
#include "CanvasItem.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Dom/JsonObject.h"
#include "Engine/Canvas.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetRenderingLibrary.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

using namespace Baku;
TArray<float> ABakuBuses::Speed; TArray<FVector> ABakuBuses::Where; TArray<TPair<FQuat, int32>> ABakuBuses::Which;
// first bus at 6:00, last one leaves at 23:30; a stop takes 18 s; between two stops 27 km/h on average
static const double First = 6 * 3600., LastRun = 23.5 * 3600.; static const float Dwell = 18, Pace = 7.5f, Axle = 5.9f, Radius = .492f; static const int32 Most = 26;

ABakuBuses::ABakuBuses() { PrimaryActorTick.bCanEverTick = true; RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root")); }
ABakuBuses* ABakuBuses::Get(const UObject* O) { static TWeakObjectPtr<ABakuBuses> G; UWorld* W = O ? O->GetWorld() : nullptr; if (!W) return nullptr; if (!G.IsValid() || G->GetWorld() != W) { TActorIterator<ABakuBuses> I(W); G = I ? *I : nullptr; } return G.Get(); }
double ABakuBuses::Clock() const
{
	double S = Day0 + GetWorld()->GetRealTimeSeconds(); S = FMath::Fmod(S, 86400.); return S;
}
void ABakuBuses::BeginPlay()
{
	Super::BeginPlay(); Where.Reset(); FString T, H, M; if (FParse::Value(FCommandLine::Get(), TEXT("BakuClock="), T) && T.Split(TEXT(":"), &H, &M)) Day0 = FCString::Atoi(*H) * 3600. + FCString::Atoi(*M) * 60.; else Day0 = FDateTime::Now().GetTimeOfDay().GetTotalSeconds();
	// the real city has no buses at night; the game then shows the streets as they are twelve hours later
	Day0 -= GetWorld()->GetRealTimeSeconds(); if (Day0 < 0) Day0 += 86400; Loading = Async(EAsyncExecution::ThreadPool, [] { return Load(); });
}
TArray<ABakuBuses::FLine> ABakuBuses::Load()
{
	TArray<FLine> Out; FString S; TArray<TSharedPtr<FJsonValue>> J; if (!FFileHelper::LoadFileToString(S, *(FPaths::ProjectContentDir() / TEXT("BakuData/bus.json"))) || !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(S), J)) { UE_LOG(LogTemp, Error, TEXT("BAKU buses: no data")); return Out; }
	for (const auto& V : J)
	{
		const auto O = V->AsObject(); FLine& L = Out.AddDefaulted_GetRef(); L.Ref = O->GetStringField(TEXT("ref")); L.To = O->GetStringField(TEXT("to")); L.Kind = O->GetIntegerField(TEXT("op")); const auto& P = O->GetArrayField(TEXT("path")); for (int32 I = 0; I + 1 < P.Num(); I += 2) { const FVector W = ToWorld(P[I]->AsNumber(), 0, P[I + 1]->AsNumber()); L.P.Add(FVector2f(W.X, W.Y)); L.C.Add(L.C.Num() ? L.C.Last() + FVector2f::Distance(L.P.Last(), L.P.Last(1)) / 100 : 0); }
		L.Length = L.C.Last(); for (const auto& Q : O->GetArrayField(TEXT("stops"))) { const auto& A = Q->AsArray(); L.At.Add(FMath::Min((float)A[0]->AsNumber(), L.Length - 1)); L.Stop.Add(A[1]->AsString()); }
		float T = 0, Was = 0; for (float A : L.At) { T += (A - Was) / Pace + 5; L.When.Add(T); T += Dwell; Was = A; } L.Total = T + (L.Length - Was) / Pace + 5;
		L.Every = L.Kind == 1 ? 480 : L.Kind == 2 ? 600 : 900; L.Shift = GetTypeHash(L.Ref + L.To) % L.Every;
	}
	return Out;
}
// metres from the start after so many seconds; between two stops the bus gathers speed and brakes
double ABakuBuses::Along(const FLine& L, double T, bool& bStop)
{
	bStop = false; const int32 I = Algo::UpperBound(L.When, (float)T) - 1; if (I >= 0 && T < L.When[I] + Dwell) { bStop = true; return L.At[I]; } const double A = I < 0 ? 0 : L.At[I], T0 = I < 0 ? 0 : L.When[I] + Dwell, B = L.At.IsValidIndex(I + 1) ? L.At[I + 1] : L.Length, T1 = L.When.IsValidIndex(I + 1) ? L.When[I + 1] : L.Total;
	const double U = FMath::Clamp((T - T0) / FMath::Max(1., T1 - T0), 0., 1.), R = FMath::Min(.3, 9 / FMath::Max(1., T1 - T0)); const double F = U < R ? U * U / (2 * R * (1 - R)) : U > 1 - R ? 1 - (1 - U) * (1 - U) / (2 * R * (1 - R)) : (U - R / 2) / (1 - R); return A + (B - A) * F;
}
FVector2f ABakuBuses::PointAt(const FLine& L, double S) { S = FMath::Clamp(S, 0., (double)L.Length); const int32 I = FMath::Clamp(Algo::UpperBound(L.C, (float)S), 1, L.C.Num() - 1); const float D = FMath::Max(.01f, L.C[I] - L.C[I - 1]); return FMath::Lerp(L.P[I - 1], L.P[I], ((float)S - L.C[I - 1]) / D); }
UTextureRenderTarget2D* ABakuBuses::Sign(const FString& Text, int32 W, int32 H)
{
	auto* T = UKismetRenderingLibrary::CreateRenderTarget2D(this, W, H, RTF_RGBA8, FLinearColor(.004f, .004f, .004f), false); if (!FApp::CanEverRender()) return T; UCanvas* C; FVector2D Size; FDrawToRenderTargetContext X; UKismetRenderingLibrary::BeginDrawCanvasToRenderTarget(this, T, C, Size, X); FCanvasTileItem B(FVector2D(0, 0), FVector2D(W, H), FLinearColor(.004f, .004f, .004f)); B.BlendMode = SE_BLEND_Opaque; C->DrawItem(B);
	const int32 Px = FMath::FloorToInt(FMath::Min(H * .74f, W * .96f / FMath::Max(1, Text.Len()) / .56f)); FCanvasTextItem I(FVector2D(W / 2, H / 2), FText::FromString(Text), ABakuGuide::Letters(true, Px * .8f), FLinearColor(1, .5f, .04f)); I.bCentreX = I.bCentreY = true; C->DrawItem(I); UKismetRenderingLibrary::EndDrawCanvasToRenderTarget(this, X); return T;
}
void ABakuBuses::Dress(FBus& B)
{
	const FLine& L = Lines[B.Line]; static const TCHAR* N[] = { TEXT("Bus_plain"), TEXT("Bus_bakubus"), TEXT("Bus_faiqoglu") }; B.Body->EmptyOverrideMaterials(); B.Body->SetStaticMesh(ABakuTraffic::Mesh(N[L.Kind])); auto* Pair = Signs.Find(B.Line); if (!Pair) { if (Signs.Num() > 40) { Signs.Reset(); Keep.Reset(); } TArray<TObjectPtr<UTextureRenderTarget2D>> S; S.Add(Sign(L.Ref + TEXT("  ") + L.To, 768, 104)); S.Add(Sign(L.Ref, 256, 92)); for (auto& Q : S) Keep.Add(Q); Pair = &Signs.Add(B.Line, S); }
	const auto Names = B.Body->GetMaterialSlotNames(); for (int32 I = 0; I < Names.Num(); I++) { const int32 K = Names[I] == TEXT("A_led0") ? 0 : Names[I] == TEXT("A_led1") ? 1 : -1; if (K >= 0) if (auto* D = B.Body->CreateDynamicMaterialInstance(I)) D->SetTextureParameterValue(TEXT("Base"), (*Pair)[K]); }
}
void ABakuBuses::Tick(float Delta)
{
	Super::Tick(Delta); if (!bReady) { if (!Loading.IsValid() || !Loading.IsReady()) return; Lines = Loading.Get(); Loading.Reset(); bReady = true; UE_LOG(LogTemp, Display, TEXT("BAKU buses: %d lines, clock %02d:%02d"), Lines.Num(), int32(Clock() / 3600), int32(Clock() / 60) % 60); }
	auto* Tr = Cast<ABakuTraffic>(UGameplayStatics::GetActorOfClass(this, ABakuTraffic::StaticClass())); if (!Tr) return; const FVector Me = Tr->Focus(); if ((NextLook -= Delta) < 0)
	{
		NextLook = .5f; double Now = Clock(); if (Now < First) Now += 43200; struct FSeen { int32 Line, Run; double D, S; }; TArray<FSeen> Seen; const FVector2f Q(Me.X, Me.Y);
		if (Me.Z < 60000) for (int32 I = 0; I < Lines.Num(); I++) { const FLine& L = Lines[I]; const double T0 = First + L.Shift; for (int32 K = FMath::Max(0, FMath::CeilToInt((Now - L.Total - T0) / L.Every)); T0 + K * L.Every <= FMath::Min(Now, LastRun); K++) { bool b; const double S = Along(L, Now - T0 - K * (double)L.Every, b); const double D = FVector2f::DistSquared(PointAt(L, S), Q); if (D < 1.9e9) Seen.Add({ I, K, D, S }); } }
		Seen.Sort([](const FSeen& A, const FSeen& B) { return A.D < B.D; }); if (Seen.Num() > Most) Seen.SetNum(Most);
		for (auto& B : Buses) if (B.Line >= 0 && !Seen.ContainsByPredicate([&](const FSeen& S) { return S.Line == B.Line && S.Run == B.Run; })) { B.Line = -1; B.Body->SetVisibility(false); for (auto& W : B.Wheel) W->SetVisibility(false); B.Box->SetWorldLocation(FVector(0, 0, -5e5)); }
		for (const auto& S : Seen) { if (Buses.ContainsByPredicate([&](const FBus& B) { return B.Line == S.Line && B.Run == S.Run; })) continue; FBus* B = Buses.FindByPredicate([](const FBus& V) { return V.Line < 0; }); if (!B) { B = &Buses.AddDefaulted_GetRef(); auto Make = [this] { auto* C = NewObject<UStaticMeshComponent>(this); C->SetupAttachment(RootComponent); C->SetMobility(EComponentMobility::Movable); C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->RegisterComponent(); Keep.Add(C); return C; }; B->Body = Make(); for (auto& W : B->Wheel) { W = Make(); W->SetStaticMesh(ABakuTraffic::Mesh(TEXT("Wheel_manbus"))); } auto* X = NewObject<UBoxComponent>(this); X->SetupAttachment(RootComponent); X->SetBoxExtent(FVector(125, 600, 130)); X->SetCollisionProfileName(TEXT("BlockAllDynamic")); X->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore); X->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore); X->RegisterComponent(); Keep.Add(X); B->Box = X; }
			B->Line = S.Line; B->Run = S.Run; B->S = S.S; B->V = 0; B->Edge = -1; B->Look = 0; B->Z0 = B->Z1 = 1e9; Dress(*B); B->Body->SetVisibility(true); for (auto& W : B->Wheel) W->SetVisibility(true); }
	}
	Where.Reset(); Which.Reset(); Speed.Reset(); for (auto& B : Buses) if (B.Line >= 0) { Move(B, FMath::Min(Delta, .05f)); Where.Add(B.Mid); Speed.Add(B.V); Which.Emplace(B.Body->GetComponentQuat(), Lines[B.Line].Kind); }
	if (FParse::Param(FCommandLine::Get(), TEXT("BakuBusTest"))) { static float T = 0; static int32 K = 0; T += Delta; if (T > 6 && K < 4) { T = 0; K++; Say(); } }
}
void ABakuBuses::Say() const
{
	{ FString Bad; int32 Under = 0, Many = 0; for (const auto& B : Buses) if (B.Line >= 0 && !B.Mid.IsZero()) { FHitResult H; FCollisionQueryParams Ask(NAME_None, true, this); if (!GetWorld()->LineTraceSingleByChannel(H, B.Mid + FVector(0, 0, 430), B.Mid - FVector(0, 0, 430), ECC_Visibility, Ask)) continue; Many++; const float Off = (H.ImpactPoint.Z - B.Mid.Z) / 100; if (FMath::Abs(Off) > .5f) { Under++; Bad += FString::Printf(TEXT(" [%s at %.0f, %.0f: road %.1f m higher]"), *Lines[B.Line].Ref, -B.Mid.X / 100, B.Mid.Y / 100, Off); } } UE_LOG(LogTemp, Display, TEXT("BAKU bus heights: %d looked at, %d wrong%s"), Many, Under, *Bad); }
	const double C = Clock(); int32 N = 0; float Late = 0; FString Out; for (const auto& B : Buses) if (B.Line >= 0) { const FLine& L = Lines[B.Line]; bool b; double Now = C < First ? C + 43200 : C; const double S = Along(L, Now - First - L.Shift - B.Run * (double)L.Every, b); Late = FMath::Max(Late, (float)FMath::Abs(S - B.S)); if (N++ < 6) Out += FString::Printf(TEXT(" [%s to %s, %.0f km/h, %s]"), *L.Ref, *L.To, B.V * 3.6f, b ? TEXT("at a stop") : TEXT("moving")); } FString St; TArray<TPair<FString, int32>> Nx; auto* Tr = Cast<ABakuTraffic>(UGameplayStatics::GetActorOfClass(this, ABakuTraffic::StaticClass())); const bool bSt = Arrivals(Tr->Focus(), St, Nx);
	UE_LOG(LogTemp, Display, TEXT("BAKU buses at %02d:%02d:%02d: %d near, furthest from the timetable %.0f m%s"), int32(C / 3600), int32(C / 60) % 60, int32(C) % 60, N, Late, *Out); if (bSt) { FString R; for (int32 I = 0; I < FMath::Min(6, Nx.Num()); I++) R += FString::Printf(TEXT(" %s in %d s;"), *Nx[I].Key, Nx[I].Value); UE_LOG(LogTemp, Display, TEXT("BAKU stop %s:%s"), *St, *R); }
}
void ABakuBuses::Move(FBus& B, float Dt)
{
	const FLine& L = Lines[B.Line]; const FCity& C = City(); double Now = Clock(); if (Now < First) Now += 43200; bool bStop; const double Aim = Along(L, Now - First - L.Shift - B.Run * (double)L.Every, bStop); const FVector2f A = PointAt(L, B.S), H2 = PointAt(L, B.S - Axle); FVector2f D = (A - H2).GetSafeNormal(); if (D.IsNearlyZero()) D = FVector2f(0, 1); const FVector Fwd(D.X, D.Y, 0), Nose = B.Mid + Fwd * 600;
	// how far the way ahead is free: other cars, the player, the lights
	if ((B.Look -= Dt) < 0) { B.Look = .2f; const FIntPoint K(FMath::FloorToInt32(A.X / 6000), FMath::FloorToInt32(A.Y / 6000)); double BD = 2500; B.Edge = -1; for (int32 X = -1; X <= 1; X++) for (int32 Y = -1; Y <= 1; Y++) if (const auto* G = C.EdgeGrid.Find(K + FIntPoint(X, Y))) for (int32 I : *G) { const auto& E = C.Edges[I]; const FVector P = C.Nodes[E.A], Q = C.Nodes[E.B], V = (Q - P).GetSafeNormal2D(); if (V.X * D.X + V.Y * D.Y < .7) continue; const double Z = FMath::PointDistToSegment(FVector(A.X, A.Y, 0), FVector(P.X, P.Y, 0), FVector(Q.X, Q.Y, 0)); if (Z < BD) { BD = Z; B.Edge = I; } }
		const FVector2f P1 = PointAt(L, B.S + 14), D1 = (P1 - PointAt(L, B.S + 11)).GetSafeNormal(); double BD1 = 600; B.Ahead = -1; const FIntPoint K1(FMath::FloorToInt32(P1.X / 6000), FMath::FloorToInt32(P1.Y / 6000)); for (int32 X = -1; X <= 1; X++) for (int32 Y = -1; Y <= 1; Y++) if (const auto* G = C.EdgeGrid.Find(K1 + FIntPoint(X, Y))) for (int32 I : *G) { const auto& E = C.Edges[I]; const FVector P = C.Nodes[E.A], Q = C.Nodes[E.B], V = (Q - P).GetSafeNormal2D(); if (V.X * D1.X + V.Y * D1.Y < .7) continue; const double Z = FMath::PointDistToSegment(FVector(P1.X, P1.Y, 0), FVector(P.X, P.Y, 0), FVector(Q.X, Q.Y, 0)); if (Z < BD1) { BD1 = Z; B.Ahead = I; } } }
	float Free = 999, Side = 0; auto* Tr = Cast<ABakuTraffic>(GetWorld()->GetFirstPlayerController() ? UGameplayStatics::GetActorOfClass(this, ABakuTraffic::StaticClass()) : nullptr);
	if (B.Edge >= 0) { const auto& E = C.Edges[B.Edge]; const bool bBack = C.Out[E.B].ContainsByPredicate([&](int32 I) { return C.Edges[I].B == E.A; }); Side = bBack ? FMath::Max(1.6f, E.W * .25f) : FMath::Max(0.f, E.W * .5f - 1.9f); if (bBack && E.W > 9) Side = E.W * .5f - 2; if (ABakuLanes::Bus(B.Edge)) Side = ABakuLanes::Offset(B.Edge, -1);
		// qarşıda yol daralırsa, qabaqcadan daralan yolun yerinə keçir; sağa dönəndə küncü kəsməmək üçün sola açılır
		if (B.Ahead >= 0 && B.Ahead != B.Edge) { const auto& F = C.Edges[B.Ahead]; const float Next = ABakuLanes::Bus(B.Ahead) ? ABakuLanes::Offset(B.Ahead, -1) : F.One ? FMath::Max(0.f, F.W * .5f - 1.9f) : FMath::Max(1.6f, F.W > 9 ? F.W * .5f - 2 : F.W * .25f); Side = FMath::Min(Side, Next); }
		const FVector2f Y0 = (PointAt(L, B.S) - PointAt(L, B.S - 8)).GetSafeNormal(), Y1 = (PointAt(L, B.S + 18) - PointAt(L, B.S + 8)).GetSafeNormal(); const float Bend = FMath::RadiansToDegrees(FMath::Atan2(Y0.X * Y1.Y - Y0.Y * Y1.X, FVector2f::DotProduct(Y0, Y1))); if (Bend > 18) Side = FMath::Min(Side, FMath::Lerp(Side, .4f, FMath::Clamp((Bend - 18) / 45, 0.f, 1.f)));
	 if (Tr) Free = FMath::Min(Free, Tr->Closed(B.Edge, FVector::Dist2D(C.Nodes[E.B], FVector(A.X, A.Y, 0)) / 100, B.V)); }
	auto Block = [&](const FVector& P, float Half) { const FVector W = P - Nose; if (FMath::Abs(W.Z) > 400) return; const double F = FVector::DotProduct(W, Fwd) / 100; if (F < -1 || F > 32) return; const FVector R = W - Fwd * F * 100; if (R.SizeSquared2D() < 3.6e4) Free = FMath::Min(Free, (float)F - Half - 1.4f); }; if (Tr) Tr->EachCar([&](const FVector& P, float Half) { Block(P, Half); }); if (const APawn* P = UGameplayStatics::GetPlayerPawn(this, 0)) Block(P->GetActorLocation(), P->IsA(ABakuCar::StaticClass()) ? 2.4f : .5f); for (const auto& O : Buses) if (&O != &B && O.Line >= 0) Block(O.Mid, 6);
	// it follows its timetable; held up by a light or a car it runs late and then catches up
	const float Was = B.V; const double Gap2 = Aim - B.S; if (Gap2 > 900 || Gap2 < -60) { B.S = Aim; B.V = 0; } else { float Want = FMath::Clamp((float)Gap2 * .9f + (bStop ? 0 : 3), 0.f, Gap2 > 60 ? 16.7f : 13.f); if (bStop && Gap2 < .5) Want = 0; Want = FMath::Min(Want, FMath::Sqrt(FMath::Max(0.f, Free) * 4.4f)); B.V = FMath::FInterpConstantTo(B.V, Want, Dt, Want < B.V ? 4 : 1.5f); B.S += B.V * Dt; }
	if (bStop && FMath::Abs(Gap2) < 25) Side += B.Edge >= 0 && ABakuLanes::Bus(B.Edge) ? .25f : .7f; if (FMath::Abs(Side - B.Side) > .06f) { const float To = Side > B.Side ? 1 : -1; const FVector Rt(-D.Y, D.X, 0); bool bShut = false; auto Beside = [&](const FVector& P, float Half) { const FVector W = P - B.Mid; const double U = FVector::DotProduct(W, Fwd) / 100, V = FVector::DotProduct(W, Rt) / 100 * To; if (FMath::Abs(W.Z) < 300 && FMath::Abs(U) < 6.6 + Half && V > .6 && V < 2.5 + FMath::Abs(Side - B.Side)) bShut = true; }; if (Tr) Tr->EachCar([&](const FVector& P, float Half) { Beside(P, Half); }); if (const APawn* P = UGameplayStatics::GetPlayerPawn(this, 0)) Beside(P->GetActorLocation(), 2.3f); if (bShut) Side = B.Side; /* yanında maşın var: gözləyir */ } B.Side = FMath::FInterpTo(B.Side, Side, Dt, Side < B.Side ? 2.2f : 1.1f); const FVector2f R(-D.Y, D.X), F0 = PointAt(L, B.S) + R * B.Side * 100, F1 = PointAt(L, B.S - Axle) + R * B.Side * 100; FCollisionQueryParams Ask(NAME_None, false, this); Ask.bTraceComplex = true; if (Tr) Ask.AddIgnoredActor(Tr); if (const APawn* P = UGameplayStatics::GetPlayerPawn(this, 0)) Ask.AddIgnoredActor(P);
	// Dam və dayanacaq örtüyünün əvəzinə yolun səviyyəsindən ölçürük.
    const bool InZone=StreetZone(FVector(F0.X,F0.Y,0));
    auto Ground = [&](const FVector2f& P, float& Z)
    {
        const bool FirstHit=Z>1e8;
        float Reference=Z;
        bool HasRoad=false;
        if (InZone && C.Edges.IsValidIndex(B.Edge))
        {
            const auto& E=C.Edges[B.Edge];
            const FVector Start=C.Nodes[E.A], Span=C.Nodes[E.B]-Start;
            const FVector DeltaXY(P.X-Start.X,P.Y-Start.Y,0);
            const double T=FMath::Clamp(FVector::DotProduct(Span,DeltaXY)/FMath::Max(1.,Span.SizeSquared2D()),0.,1.);
            const FVector Road=Start+Span*T;
            if (FVector::DistSquared2D(Road,FVector(P.X,P.Y,0))<1500.*1500.)
            {
                Reference=Road.Z;
                FHitResult Middle; if (GetWorld()->LineTraceSingleByChannel(Middle,FVector(Road.X,Road.Y,Road.Z+450),FVector(Road.X,Road.Y,Road.Z-450),ECC_Visibility,Ask) && Middle.ImpactNormal.Z>.8) Reference=Middle.ImpactPoint.Z;
                HasRoad=true;
            }
        }
        const float Top=HasRoad ? Reference+185.f : FirstHit ? 60000.f : Z+300.f;
        const float Bottom=HasRoad ? Reference-300.f : FirstHit ? -5000.f : Z-1500.f;
        FHitResult G;
        if (GetWorld()->LineTraceSingleByChannel(G,FVector(P.X,P.Y,Top),FVector(P.X,P.Y,Bottom),ECC_Visibility,Ask)
            && (!InZone || G.ImpactNormal.Z>.8))
        {
            const float Target=G.ImpactPoint.Z;
            Z=FirstHit || (HasRoad && FMath::Abs(Z-Target)>220.f) ? Target : FMath::Lerp(Z,Target,1-FMath::Exp(-14*Dt));
        }
        else if (HasRoad && FirstHit) Z=Reference;
    };
    Ground(F0,B.Z0);
    Ground(F1,B.Z1);
    if (InZone && B.Z0<1e8 && B.Z1<1e8)
    {
        const float Rise=(F0-F1).Size()*.22f;
        if (FMath::Abs(B.Z0-B.Z1)>Rise)
        {
            // Bir ox örtüyə toxunubsa, o biri oxun səviyyəsini əsas götürürük.
            if (B.Z0>B.Z1) B.Z0=B.Z1;
            else B.Z1=B.Z0;
        }
    }
    if (B.Z0 > 1e8 || B.Z1 > 1e8) { B.Body->SetVisibility(false); for (auto& W : B.Wheel) W->SetVisibility(false); return; } if (!B.Body->IsVisible()) { B.Body->SetVisibility(true); for (auto& W : B.Wheel) W->SetVisibility(true); }
	const FVector P0(F0.X, F0.Y, B.Z0), P1(F1.X, F1.Y, B.Z1), Y = (P0 - P1).GetSafeNormal(); const FQuat Q = FRotationMatrix::MakeFromYZ(Y, FVector::UpVector).ToQuat(); const FVector O = (P0 + P1) / 2; B.Mid = O; if (Dt > .001f) { B.Push = FMath::FInterpTo(B.Push, FMath::Clamp((B.V - Was) / Dt, -6.f, 4.f), Dt, 7); B.NodV += (30 * (B.Push * .32f - B.Nod) - 4 * B.NodV) * Dt; B.Nod += B.NodV * Dt; } B.Body->SetWorldLocationAndRotation(O, Q * FQuat(FVector::ForwardVector, FMath::DegreesToRadians(FMath::Clamp(B.Nod, -2.f, 2.f)))); // kuzov əyləcdə burnunu əyir, təkərlər yerdə qalır
	 B.Box->SetWorldLocationAndRotation(O + FVector(0, 0, 175), Q); B.Spin = FMath::Fmod(B.Spin + B.V / Radius * Dt, UE_TWO_PI);
	const FVector2f Ah = PointAt(L, B.S + 3) - PointAt(L, B.S); const float Turn = FMath::Clamp(FMath::Atan2(D.X * Ah.Y - D.Y * Ah.X, D.X * Ah.X + D.Y * Ah.Y) * 1.6f, -.7f, .7f); for (int32 I = 0; I < 4; I++) { const bool bLeft = I % 2 == 0, bFront = I < 2; const FVector At((bLeft ? 1 : -1) * 108, bFront ? 323 : -267, Radius * 100); B.Wheel[I]->SetWorldLocationAndRotation(O + Q.RotateVector(At), Q * FQuat(FVector::UpVector, bFront ? Turn : 0) * FQuat(FVector::ForwardVector, -B.Spin) * FQuat(FVector::UpVector, bLeft ? UE_PI : 0)); }
}
bool ABakuBuses::Arrivals(const FVector& Me, FString& Stop, TArray<TPair<FString, int32>>& Next) const
{
	if (!bReady) return false; Next.Reset(); double Now = Clock(); if (Now < First) Now += 43200; double BD = 1e18; const FVector2f Q(Me.X, Me.Y); struct FHit { int32 Line, K; }; TArray<FHit> Hits;
	for (int32 I = 0; I < Lines.Num(); I++) { const FLine& L = Lines[I]; for (int32 K = 0; K < L.At.Num(); K++) { const double D = FVector2f::DistSquared(PointAt(L, L.At[K]), Q); if (D > 6.8e6) continue; Hits.Add({ I, K }); if (D < BD && !L.Stop[K].IsEmpty()) { BD = D; Stop = L.Stop[K]; } } } if (!Hits.Num()) return false;
	for (const auto& H : Hits) { const FLine& L = Lines[H.Line]; const double T0 = First + L.Shift + L.When[H.K]; double W = FMath::Fmod(Now - T0, (double)L.Every); W = Now < T0 ? T0 - Now : L.Every - W; if (Now + W - L.When[H.K] > LastRun) continue; Next.Add({ L.Ref + TEXT("  ") + L.To, (int32)W }); } Next.Sort([](const TPair<FString, int32>& A, const TPair<FString, int32>& B) { return A.Value < B.Value; }); return true;
}
