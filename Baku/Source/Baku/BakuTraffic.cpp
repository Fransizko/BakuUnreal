#include "BakuTraffic.h"
#include "BakuLanes.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "BakuPeople.h"
#include "BakuBuses.h"
#include "BakuCar.h"
#include "BakuCity.h"
#include "BakuRooms.h"
#include "BakuWorld.h"
#include "Camera/CameraActor.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/BoxComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/VolumetricCloudComponent.h"
#include "HAL/IConsoleManager.h"
#include "Misc/ConfigCacheIni.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/PostProcessVolume.h"
#include "Engine/SkyLight.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialParameterCollection.h"
#include "Materials/MaterialParameterCollectionInstance.h"

using namespace Baku;
float ABakuTraffic::NightNow = 0;
UStaticMesh* ABakuTraffic::Mesh(const FString& N, const TCHAR* Folder) { UStaticMesh* M = FCString::Strcmp(Folder, TEXT("Cars")) == 0 ? LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Autos/%s.%s"), *N, *N)) : LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/%s/%s/StaticMeshes/%s.%s"), Folder, *N, *N, *N)); if (!M) UE_LOG(LogTemp, Error, TEXT("BAKU no mesh %s/%s"), Folder, *N); return M; }
ABakuTraffic::ABakuTraffic() { PrimaryActorTick.bCanEverTick = true; RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root")); }
FVector ABakuTraffic::Focus() const { FVector Door; if (ABakuRooms::Inside(this, Door)) return Door; if (const APawn* P = UGameplayStatics::GetPlayerPawn(this, 0)) if (!UGameplayStatics::GetPlayerController(this, 0)->GetViewTarget()->IsA(ACameraActor::StaticClass())) return P->GetActorLocation(); const auto* C = UGameplayStatics::GetPlayerCameraManager(this, 0); return C ? C->GetCameraLocation() : FVector::ZeroVector; }
FVector ABakuTraffic::PlayerCar() const { const APawn* P = UGameplayStatics::GetPlayerPawn(this, 0); return P && P->IsA(ABakuCar::StaticClass()) ? P->GetActorLocation() : FVector(1e9, 1e9, 0); }

ABakuTraffic::FSet ABakuTraffic::MakeSet(int32 Model, bool bParked)
{
	FSet S; const FCarModel& M = City().Cars[Model];
	for (int32 K = 0; K < 2; K++)
	{
		UInstancedStaticMeshComponent* C = NewObject<UInstancedStaticMeshComponent>(this); C->SetMobility(EComponentMobility::Movable); C->SetupAttachment(RootComponent); C->SetStaticMesh(Mesh((K ? TEXT("Wheel_") : TEXT("Car_")) + M.Id)); C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->NumCustomDataFloats = 3; C->SetCullDistances(bParked ? 17000 : 40000, bParked ? 21000 : 48000); if (K) C->SetCastShadow(false); C->RegisterComponent(); if (!bParked) Keep.Add(C); (K ? S.Wheel : S.Body) = C;
	}
	return S;
}
int32 ABakuTraffic::Pick(bool bBus, float MaxLength)
{
	const auto& L = City().Cars; float T = 0; auto Ok = [&](const FCarModel& M) { return (M.Kind == TEXT("bus")) == bBus && M.Weight > 0 && M.Length < MaxLength; }; auto W = [](const FCarModel& M) { return M.Weight; }; for (auto& M : L) if (Ok(M)) T += W(M); T *= Dice.GetFraction(); for (int32 I = 0; I < L.Num(); I++) if (Ok(L[I]) && (T -= W(L[I])) <= 0) return I; return 0;
}
void ABakuTraffic::WheelsOf(const FTransform& T, int32 Model, float Spin, TArray<FTransform>& Out, float Steer) const
{
	const FCarModel& M = City().Cars[Model]; for (int32 I = 0; I < 4; I++) { const bool bLeft = I % 2 == 0; Out.Add(FTransform(FQuat(FVector::UpVector, I < 2 ? Steer : 0) * FQuat(FVector::ForwardVector, -Spin) * FQuat(FVector::UpVector, bLeft ? UE_PI : 0), FVector((bLeft ? 1 : -1) * M.Track * 100, (I < 2 ? M.AxleF : M.AxleR) * 100, M.Radius * 100)) * T); }
}
void ABakuTraffic::BeginPlay()
{
	Super::BeginPlay(); const FCity& C = City(); if (!C.Cars.Num() || !C.Edges.Num()) { SetActorTickEnabled(false); return; } Dice.Initialize(4711);
	Trim.SetNumZeroed(C.Nodes.Num()); { TArray<TArray<int32, TInlineAllocator<4>>> Peers; Peers.SetNum(C.Nodes.Num()); for (auto& E : C.Edges) { Peers[E.A].AddUnique(E.B); Peers[E.B].AddUnique(E.A); Trim[E.A] = FMath::Max(Trim[E.A], E.W / 2 + 1); Trim[E.B] = FMath::Max(Trim[E.B], E.W / 2 + 1); } for (int32 I = 0; I < Trim.Num(); I++) if (Peers[I].Num() < 3) Trim[I] = 0; } NodeHalf = Trim;
	for (int32 I = 0; I < C.Cars.Num(); I++) { Moves.Add(MakeSet(I, false)); }
	const FTransform Hidden(FQuat::Identity, FVector(0, 0, -5e5), FVector(.001));
	for (int32 I = 0; I < Count; I++)
	{
		FMover M; M.Model = Pick(false, 99); /* marşrutsuz avtobus yoxdur: avtobuslar ABakuBuses-dədir */ M.Zeal = C.Cars[M.Model].Length > 8 ? .1f : Dice.GetFraction(); FSet& S = Moves[M.Model]; M.Index = S.Num++; const FLinearColor K = PaintFor(C.Cars[M.Model].Colors, Dice); S.Body->AddInstance(Hidden, true); M.Color = K; S.Body->SetCustomData(M.Index, { K.R, K.G, K.B }); for (int32 W = 0; W < 4; W++) S.Wheel->AddInstance(Hidden, true);
		auto* B = NewObject<UBoxComponent>(this); B->SetupAttachment(RootComponent); const auto& Q = C.Cars[M.Model]; B->SetBoxExtent(FVector(Q.Width * 50, Q.Length * 50, Q.Height * 40)); B->SetCollisionProfileName(TEXT("BlockAllDynamic")); B->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore); B->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore); B->RegisterComponent(); B->SetWorldLocation(FVector(0, 0, -5e5), false, nullptr, ETeleportType::TeleportPhysics); Boxes.Add(B); Cars.Add(M);
	}
	for (int32 I = 0; I < 36; I++) { auto* B = NewObject<UBoxComponent>(this); B->SetupAttachment(RootComponent); B->SetCollisionProfileName(TEXT("BlockAllDynamic")); B->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore); B->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore); B->RegisterComponent(); B->SetWorldLocation(FVector(0, 0, -5e5), false, nullptr, ETeleportType::TeleportPhysics); ParkBoxes.Add(B); }
	Lamps = NewObject<UInstancedStaticMeshComponent>(this); Lamps->SetupAttachment(RootComponent); Lamps->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"))); Lamps->SetMaterial(0, LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Materials/M_BakuLight.M_BakuLight"))); Lamps->SetCollisionEnabled(ECollisionEnabled::NoCollision); Lamps->SetCastShadow(false); Lamps->NumCustomDataFloats = 3; Lamps->SetCullDistances(24000, 30000); Lamps->RegisterComponent();
	if (C.Jets.Num()) { auto* J = NewObject<UHierarchicalInstancedStaticMeshComponent>(this); J->SetupAttachment(RootComponent); J->SetStaticMesh(Mesh(TEXT("Prop_jet"), TEXT("Props"))); J->SetCollisionEnabled(ECollisionEnabled::NoCollision); J->SetCastShadow(false); J->SetCullDistances(26000, 30000); J->RegisterComponent(); Keep.Add(J); for (const FVector4& Q : C.Jets) J->AddInstance(FTransform(FQuat(FVector::UpVector, Q.X), FVector(Q.X, Q.Y, Q.Z), FVector(FMath::Max(.5, Q.W * .42), FMath::Max(.5, Q.W * .42), Q.W)), true); }
	// Əyləc işığı yalnız arxa şüşəsi ölçülən maşınlarda göstərilir.
    static const TMap<FString,FVector> Mounts = {
#include "CityBrake.inl"
    };
    for (const auto& Spec : C.Cars) RearGlass.Add(Mounts.FindRef(Spec.Id));
    BrakeBars = NewObject<UInstancedStaticMeshComponent>(this);
    BrakeBars->SetupAttachment(RootComponent);
    BrakeBars->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube")));
    BrakeBars->SetMaterial(0,Lamps->GetMaterial(0));
    BrakeBars->SetCastShadow(false);
    BrakeBars->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    BrakeBars->NumCustomDataFloats=3;
    BrakeBars->SetCullDistances(8000,10000);
    for (int32 I=0; I<Cars.Num(); ++I)
    {
        BrakeBars->AddInstance(Hidden,true);
        BrakeBars->SetCustomData(I,{1.f,.018f,.009f});
    }
    BrakeBars->RegisterComponent();
    // arxa və dönmə işıqları, yerləri modellərdən
    struct FLampAt { const TCHAR* Id; FVector Tail, Head; }; static const FLampAt Known[] = {
#include "CarLamps.inl"
    };
    for (const auto& Spec : C.Cars) { FVector Tail(Spec.Width * 38, -Spec.Length * 48, 72), Head(Spec.Width * 36, Spec.Length * 47, 68); for (const auto& K : Known) if (Spec.Id == K.Id) { Tail = K.Tail; Head = K.Head; } LampAt.Emplace(Tail, Head); }
    Glow = NewObject<UInstancedStaticMeshComponent>(this); Glow->SetupAttachment(RootComponent); Glow->SetStaticMesh(Lamps->GetStaticMesh()); Glow->SetMaterial(0, Lamps->GetMaterial(0)); Glow->SetCastShadow(false); Glow->SetCollisionEnabled(ECollisionEnabled::NoCollision); Glow->NumCustomDataFloats = 3; Glow->SetCullDistances(14000, 18000); GlowNow.Init(Hidden, Cars.Num() * 6); Glow->AddInstances(GlowNow, false, true); for (int32 I = 0; I < GlowNow.Num(); I++) { if (I % 6 < 2) Glow->SetCustomData(I, { .4f, 0.f, 0.f }); else Glow->SetCustomData(I, { .8f, .16f, 0.f }); } Glow->SetHasPerInstancePrevTransforms(true); Glow->RegisterComponent();
    for (int32 I = 0; I < Cars.Num(); I++) Spawn(I, 30);
	UE_LOG(LogTemp, Display, TEXT("BAKU traffic: %d moving, %d signals"), Moving(), C.Signals.Num());
}
int32 ABakuTraffic::Moving() const { int32 N = 0; for (auto& C : Cars) N += C.Edge >= 0; return N; }
void ABakuTraffic::ParkBlock(int32 Block)
{
	// the same cars stand there every time the block comes back, except the ones the player drove away
	const FCity& C = City(); if (!C.Cars.Num() || Parked.Contains(Block)) return; const FBlock& Bk = C.Blocks[Block]; FRandomStream D0(Bk.Key.X * 7919 + Bk.Key.Y * 104729 + 17); struct FPlaceAt { FVector P; float Yaw; }; TArray<FPlaceAt> L; for (int32 I : Bk.Lots) L.Add({ FVector(C.Lots[I].X, C.Lots[I].Y, 60000), (float)C.Lots[I].Z });
	for (int32 I : Bk.Streets) { const FStreet& E = C.Edges[I]; if (E.W > 10 || E.W < 4 || ABakuLanes::Bus(I)) continue; const FVector A = C.Nodes[E.A]; FVector D = C.Nodes[E.B] - A; const float Len = D.Size() / 100; if (Len < 22) continue; D = D.GetSafeNormal(); const FVector R(-D.Y, D.X, 0); for (float S = 10; S < Len - 9; S += 6.2f) if (D0.GetFraction() < .42f) L.Add({ A + D * (S + D0.GetFraction()) * 100 + R * (E.W / 2 + .15f) * 100, float(FMath::RadiansToDegrees(FMath::Atan2(-D.X, D.Y)) + D0.FRandRange(-2.5f, 2.5f)) }); }
	FParked& Pk = Parked.Add(Block); FCollisionQueryParams Ask(NAME_None, true, this); TSet<FIntPoint> Used; TArray<TArray<FTransform>> Body, Wheel; TArray<TArray<FLinearColor>> Col; Body.SetNum(C.Cars.Num()); Wheel.SetNum(C.Cars.Num()); Col.SetNum(C.Cars.Num()); Swap(Dice, D0);
	for (auto& Q : L)
	{
		const bool bLot = Q.P.Z > 50000; FHitResult H; if (!GetWorld()->LineTraceSingleByChannel(H, bLot ? Q.P : Q.P + FVector(0, 0, 500), Q.P - FVector(0, 0, bLot ? 61000 : 900), ECC_Visibility, Ask) || H.ImpactNormal.Z < .8f || (H.GetComponent() && H.GetComponent()->IsA(UInstancedStaticMeshComponent::StaticClass()))) continue;
		const FIntPoint K(FMath::RoundToInt32(H.ImpactPoint.X / 320), FMath::RoundToInt32(H.ImpactPoint.Y / 320)); if (Used.Contains(K)) continue; if (!bLot) { FHitResult Up; if (GetWorld()->LineTraceSingleByChannel(Up, H.ImpactPoint + FVector(0, 0, 40), H.ImpactPoint + FVector(0, 0, 900), ECC_Visibility, Ask)) continue; } const FVector F = Heading(Q.Yaw); FQuat Rot = FRotationMatrix::MakeFromZY(H.ImpactNormal, F).ToQuat();
        if (Baku::StreetZone(H.ImpactPoint))
        {
            // Dik küçədə dörd təkərin dayaq nöqtələrinə görə mailliyi hesabla.
            const FVector Along=F.GetSafeNormal2D()*137., Across=FVector(-F.Y,F.X,0).GetSafeNormal2D()*76.;
            FVector Corners[4];
            bool Ok=true;
            for (int J=0;J<4;++J)
            {
                const FVector At=H.ImpactPoint+((J&1)?Along:-Along)+((J&2)?Across:-Across);
                FHitResult Hit;
                if (!GetWorld()->LineTraceSingleByChannel(Hit,At+FVector(0,0,65),At-FVector(0,0,65),ECC_Visibility,Ask)
                    || Hit.ImpactNormal.Z<.88) { Ok=false; break; }
                Corners[J]=Hit.ImpactPoint;
            }
            if (!Ok) continue;
            const FVector A=Corners[1]+Corners[3]-Corners[0]-Corners[2];
            const FVector B=Corners[2]+Corners[3]-Corners[0]-Corners[1];
            const FVector Normal=FVector::CrossProduct(A,B).GetSafeNormal();
            if (Normal.Z<.985 || FMath::Abs(B.Z)>23.) continue;
            const FVector Center=(Corners[0]+Corners[1]+Corners[2]+Corners[3])*.25;
            if (FMath::Abs(Center.Z-H.ImpactPoint.Z)>8.) continue;
            for (const FVector& Pt : Corners)
                if (FMath::Abs(FVector::DotProduct(Pt-Center,Normal))>5.) Ok=false;
            if (!Ok) continue;
            H.ImpactPoint=Center;
            Rot=FRotationMatrix::MakeFromZY(Normal,F).ToQuat();
        }
		if (GetWorld()->OverlapBlockingTestByChannel(H.ImpactPoint + FVector(0, 0, 125), Rot, ECC_Visibility, FCollisionShape::MakeBox(FVector(100, 235, 55)), Ask)) continue; Used.Add(K);
		FSlot S; S.Pos = H.ImpactPoint + FVector(0, 0, 2); S.Rot = Rot; S.Model = Pick(false, 5.6f); S.Color = PaintFor(C.Cars[S.Model].Colors, Dice); if (Gone.Contains(NameOf(S.Pos))) continue; S.Index = Body[S.Model].Num(); const FTransform T(S.Rot, S.Pos); Body[S.Model].Add(T); WheelsOf(T, S.Model, 0, Wheel[S.Model]); Col[S.Model].Add(S.Color); Pk.Slots.Add(S);
	}
	Swap(Dice, D0); Pk.Sets.SetNum(C.Cars.Num()); for (int32 I = 0; I < C.Cars.Num(); I++) if (Body[I].Num()) { FSet& S = Pk.Sets[I]; S = MakeSet(I, true); S.Body->AddInstances(Body[I], false, true); S.Wheel->AddInstances(Wheel[I], false, true); for (int32 K = 0; K < Col[I].Num(); K++) S.Body->SetCustomData(K, { Col[I][K].R, Col[I][K].G, Col[I][K].B }, K == Col[I].Num() - 1); }
	NextBoxes = 0;
}
void ABakuTraffic::ClearBlock(int32 Block) { if (FParked* P = Parked.Find(Block)) { for (auto& S : P->Sets) { if (S.Body) S.Body->DestroyComponent(); if (S.Wheel) S.Wheel->DestroyComponent(); } Parked.Remove(Block); } }
ABakuTraffic::FSlot* ABakuTraffic::Closest(const FVector& At, float Reach, int32* Block)
{
	double BD = Reach * Reach; FSlot* Best = nullptr; const FIntPoint K = BlockOf(At); for (int32 X = -1; X <= 1; X++) for (int32 Y = -1; Y <= 1; Y++) if (const int32* B = City().BlockAt.Find(K + FIntPoint(X, Y))) if (FParked* P = Parked.Find(*B)) for (FSlot& S : P->Slots) { const double D = FVector::DistSquared(S.Pos, At); if (!S.bTaken && D < BD) { BD = D; Best = &S; if (Block) *Block = *B; } } return Best;
}
bool ABakuTraffic::Near(const FVector& At, float Reach, FString& Name) { const FSlot* S = Closest(At, Reach); if (S) Name = City().Cars[S->Model].Name; return S != nullptr; }
bool ABakuTraffic::Take(const FVector& At, float Reach, int32& Model, FLinearColor& Color, FTransform& Where)
{
	int32 B = -1; FSlot* S = Closest(At, Reach, &B); if (!S) return false; Model = S->Model; Color = S->Color; Where = FTransform(S->Rot, S->Pos); Hide(Parked[B], *S); NextBoxes = 0; return true;
}
FVector ABakuTraffic::LaneAt(int32 I, const FVector& At, int32 Lane) const
{
	const FCity& C = City(); const FStreet& E = C.Edges[I]; FVector D = C.Nodes[E.B] - C.Nodes[E.A]; D.Z = 0; D = D.GetSafeNormal(); return At + FVector(-D.Y, D.X, 0) * ABakuLanes::Offset(I, Lane) * 100;
}
FVector ABakuTraffic::Gate(int32 I, bool bEnd, int32 Lane) const { const FCity& C = City(); const FStreet& E = C.Edges[I]; const FVector A = C.Nodes[E.A], B = C.Nodes[E.B], D = B - A; const float L = FMath::Max(10.f, (float)D.Size()); return LaneAt(I, bEnd ? B - D / L * FMath::Min(Trim[E.B] * 100, L * .45f) : A + D / L * FMath::Min(Trim[E.A] * 100, L * .45f), Lane); }
bool ABakuTraffic::Spawn(int32 I, float Near)
{
	const FCity& C = City(); FMover& M = Cars[I]; const float Len = C.Cars[M.Model].Length; const FVector P = Focus(), PC = PlayerCar();
	for (int32 K = 0; K < 60; K++)
	{
		const TArray<int32>* L = C.EdgeGrid.Find(FIntPoint(FMath::FloorToInt32(P.X / 6000) + FMath::RandRange(-6, 6), FMath::FloorToInt32(P.Y / 6000) + FMath::RandRange(-6, 6))); if (!L) continue; const int32 E = (*L)[FMath::RandHelper(L->Num())]; const FStreet& Q = C.Edges[E]; const FVector A = C.Nodes[Q.A], B = C.Nodes[Q.B]; if (FVector::Dist(A, B) < 1200 || (Len > 8 && Q.W < 6.4f) || FMath::FRand() > FMath::Square(FMath::Clamp(Q.W / 11, .25f, 1.f))) continue;
		M.Lane = Len > 8 ? -1 : FMath::RandHelper(ABakuLanes::Cars(E)); const FVector At = LaneAt(E, FMath::Lerp(A, B, FMath::FRandRange(.1f, .8f)), M.Lane); const float D = FVector::Dist(At, P) / 100; if (D < Near || D > 350) continue; bool bFree = FVector::DistSquared(PC, At) > 1e6; for (int32 J = 0; J < Cars.Num() && bFree; J++) if (J != I && Cars[J].Edge >= 0 && FVector::DistSquared(Cars[J].Pos, At) < 1e6) bFree = false; if (!bFree) continue;
		M.Edge = E; M.BrakeTime=0; M.bIn = false; M.Blocked = 0; M.Aside = M.Waited = M.WinkEnd = 0; M.NextPass = GetWorld()->GetTimeSeconds() + 2; M.Cruise = FMath::Lerp(7.f, 15.f, FMath::Clamp((Q.W - 5) / 8, 0.f, 1.f)) * FMath::Lerp(.82f, 1.3f, M.Zeal); M.Route.Reset(); M.Turn = 0; M.Rate = M.Push = M.Nod = M.NodV = M.Lean = M.LeanV = 0; M.Speed = FMath::Min(M.Cruise, Q.Speed > 0 ? Q.Speed / 3.6f : 99) * .6f; M.Pos = At; M.Road = 1e9; M.Up = M.Soft = FVector::UpVector; M.Rot = Facing(B - A).Quaternion(); return true;
	}
	M.Edge = -1; M.Pos = FVector(0, 0, -5e5); M.Retry = GetWorld()->GetTimeSeconds() + FMath::FRandRange(.3f, .8f); return false;
}
int32 ABakuTraffic::Next(int32 I) { const FCity& C = City(); const FStreet& E = C.Edges[I]; const FVector D = (C.Nodes[E.B] - C.Nodes[E.A]).GetSafeNormal2D(); int32 P = -1; float Sum = 0; for (int32 K : C.Out[E.B]) { const FStreet& F = C.Edges[K]; if (F.B == E.A) continue; const float Same = FVector::DotProduct(D, (C.Nodes[F.B] - C.Nodes[F.A]).GetSafeNormal2D()), Weight = FMath::Square(FMath::Clamp(F.W, 3.f, 16.f)) * (Same > .85f ? 3.f : Same < -.6f ? .15f : 1.f); Sum += Weight; if (FMath::FRand() * Sum < Weight) P = K; } return P >= 0 ? P : C.Out[E.B].Num() ? C.Out[E.B][0] : -1; }
float ABakuTraffic::Closed(int32 Edge, float Remaining, float Speed) const { const TArray<int32>* L = City().SignalsOf.Find(Edge); if (!L) return 999; float B = 999; for (int32 I : *L) { const FSignal& S = City().Signals[I]; const float D = Remaining - S.Back; if (D < -1.5f) continue; const int32 St = SignalState(S, GetWorld()->GetTimeSeconds()); if (St == 0 || (St == 1 && D < Speed * Speed / 14)) continue; B = FMath::Min(B, FMath::Max(0.f, D)); } return B; }
// do two car outlines, seen from above, touch? Half sizes in cm, L along the nose
static bool Meet(const FVector& PA, const FVector& NA, double LA, double WA, const FVector& PB, const FVector& NB, double LB, double WB)
{
	if (FMath::Abs(PA.Z - PB.Z) > 260) return false; const FVector D = PB - PA, SA(-NA.Y, NA.X, 0), SB(-NB.Y, NB.X, 0); for (const FVector& X : { NA, SA, NB, SB }) { auto R = [&X](const FVector& N, const FVector& S, double L, double W) { return FMath::Abs(X.X * N.X + X.Y * N.Y) * L + FMath::Abs(X.X * S.X + X.Y * S.Y) * W; }; if (FMath::Abs(D.X * X.X + D.Y * X.Y) > R(NA, SA, LA, WA) + R(NB, SB, LB, WB)) return false; } return true;
}
ABakuCar* ABakuTraffic::Free(int32 Model, const FLinearColor& Color, const FVector& Foot, const FQuat& Rot, const FVector& Velocity)
{
	const FTransform T(ABakuCar::Stand(Rot), Foot + Rot.GetUpVector() * (ABakuCar::Middle(Model) + 1)); auto* C = GetWorld()->SpawnActorDeferred<ABakuCar>(ABakuCar::StaticClass(), T, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn); if (!C) return nullptr; C->FinishSpawning(T); C->Setup(Model, Color); C->Roll(Velocity); Loose.Add(C); Others.Add(C); Woken++; return C;
}
// A street car is only a picture on rails with a wall-like box. Just before the player (or a car already hit) reaches it, it becomes a real car with its own weight.
void ABakuTraffic::Wake()
{
	const FCity& C = City(); const float Now = GetWorld()->GetTimeSeconds(); if (Now > NextOthers) { NextOthers = Now + .5f; Others.Reset(); for (TActorIterator<ABakuCar> I(GetWorld()); I; ++I) Others.Add(*I); }
	const FVector Me = Focus(); for (int32 I = Loose.Num() - 1; I >= 0; I--) { ABakuCar* Q = Loose[I]; if (!IsValid(Q)) { Loose.RemoveAt(I); continue; } if (Q->Driver || Q->IsPlayerControlled()) { Loose.RemoveAt(I); continue; } const double D = FVector::Dist(Q->GetActorLocation(), Me); if (D > 22000 || (Loose.Num() > 14 && D > 3500) || (Q->Resting() && D > 9000)) { Q->Destroy(); Loose.RemoveAt(I); } }
	const TArray<TWeakObjectPtr<ABakuCar>> Run = Others; for (const auto& W : Run)
	{
		ABakuCar* A = W.Get(); if (!A || Loose.Num() > 26) continue; const FVector VA = A->GetVelocity(); const bool bMine = A->IsPlayerControlled() || A->bTest; if (!bMine && VA.SizeSquared2D() < 2500) continue; const FCarModel& QA = C.Cars[A->ModelIndex]; const FVector PA = A->GetActorLocation(), NA = A->Nose().GetSafeNormal2D(); const double LA = QA.Length * 50 + 22, WA = QA.Width * 50 + 16;
		auto Soon = [&](const FVector& P, const FVector& N, const FCarModel& Q, const FVector& V) { for (float T : { 0.f, .05f, .1f }) if (Meet(PA + VA * T, NA, LA, WA, P + V * T + FVector(0, 0, 70), N, Q.Length * 50, Q.Width * 50)) return true; return false; };
		for (int32 I = 0; I < Cars.Num(); I++) { FMover& M = Cars[I]; if (M.Edge < 0 || FVector::DistSquared2D(M.Pos, PA) > 4e6) continue; const FVector N = M.Rot.GetRightVector(), V = N * M.Speed * 100; if (!Soon(M.Pos, N.GetSafeNormal2D(), C.Cars[M.Model], V)) continue; const FVector P = M.Pos; const FQuat R = M.Rot; if (!Spawn(I, 180)) M.Edge = -1; Boxes[I]->SetWorldLocation(FVector(0, 0, -5e5), false, nullptr, ETeleportType::TeleportPhysics); Free(M.Model, M.Color, P, R, V); }
		const FIntPoint K = BlockOf(PA); for (int32 X = -1; X <= 1; X++) for (int32 Y = -1; Y <= 1; Y++) if (const int32* B = C.BlockAt.Find(K + FIntPoint(X, Y))) if (FParked* Pk = Parked.Find(*B)) for (FSlot& S : Pk->Slots)
		{
			if (S.bTaken || FVector::DistSquared2D(S.Pos, PA) > 2.5e5 || !Soon(S.Pos, S.Rot.GetRightVector().GetSafeNormal2D(), C.Cars[S.Model], FVector::ZeroVector)) continue; Hide(*Pk, S); Free(S.Model, S.Color, S.Pos, S.Rot, FVector::ZeroVector);
		}
	}
}
void ABakuTraffic::Hide(FParked& Pk, FSlot& S)
{
	S.bTaken = true; Gone.Add(NameOf(S.Pos)); const FTransform Hidden(FQuat::Identity, FVector(0, 0, -5e5), FVector(.001)); FSet& Q = Pk.Sets[S.Model]; Q.Body->UpdateInstanceTransform(S.Index, Hidden, true, true, true); for (int32 W = 0; W < 4; W++) Q.Wheel->UpdateInstanceTransform(S.Index * 4 + W, Hidden, true, true, true); for (auto& B : ParkBoxes) if (FVector::DistSquared2D(B->GetComponentLocation(), S.Pos) < 1e4) B->SetWorldLocation(FVector(0, 0, -5e5), false, nullptr, ETeleportType::TeleportPhysics);
}
// Qabaqdakına görə icazə verilən sürət: rahat əyləclə (3 m/s2) onun arxasında, onun sürətinə düşmək üçün. Lead: qabaqdakının bizim istiqamətdə sürəti.
static float Gap(const FVector& Pos, const FVector& Fwd, const FVector& Other, float Stop, float Lead = 0, float Reach = 16, float Wide = 3) { const FVector D = (Other - Pos) / 100; if (FMath::Abs(D.Z) > 4) return 99; const float A = FVector::DotProduct(D, Fwd); if (A < 0 || A > Reach + Stop || (D - Fwd * A).SizeSquared() > Wide) return 99; const float L = FMath::Max(0.f, Lead), Free = A - Stop; return Free > 0 ? FMath::Sqrt(L * L + 6 * Free) : FMath::Max(0.f, L + Free * 1.5f); }
void ABakuTraffic::Look()
{
	Things.Reset(); const FCity& C = City(); for (int32 I = 0; I < Cars.Num(); I++) if (Cars[I].Edge >= 0) { const auto& Q = C.Cars[Cars[I].Model]; Things.Add({ Cars[I].Pos, Cars[I].Rot.GetRightVector().GetSafeNormal2D(), Cars[I].Speed, Q.Length / 2, Q.Width / 2, 0, I }); }
	const APawn* P = UGameplayStatics::GetPlayerPawn(this, 0); for (const auto& W : Others) if (const ABakuCar* A = W.Get()) { const auto& Q = C.Cars[A->ModelIndex]; const FVector N = A->Nose().GetSafeNormal2D(); Things.Add({ A->GetActorLocation() - FVector(0, 0, 70), N, float(FVector::DotProduct(A->GetVelocity(), N) / 100), Q.Length / 2, Q.Width / 2, A == P ? 1 : 2, -1 }); }
	for (int32 I = 0; I < ABakuBuses::Where.Num() && I < ABakuBuses::Which.Num(); I++) { const float V = I < ABakuBuses::Speed.Num() ? ABakuBuses::Speed[I] : 0; Things.Add({ ABakuBuses::Where[I], ABakuBuses::Which[I].Key.GetRightVector().GetSafeNormal2D(), V, 6.1f, 1.28f, 3, -1 }); }
}
void ABakuTraffic::Tick(float Delta)
{
	Super::Tick(Delta);
	const ABakuPeople* Crowd = Cast<ABakuPeople>(UGameplayStatics::GetActorOfClass(this, ABakuPeople::StaticClass()));
	const FCity& C = City(); const float Dt = FMath::Min(Delta, .05f), Now = GetWorld()->GetTimeSeconds(); Wake(); Look(); const FVector Me = Focus(), PC = PlayerCar(); FCollisionQueryParams Ask(NAME_None, false, this); FVector Going = FVector::ZeroVector; if (auto* P = UGameplayStatics::GetPlayerPawn(this, 0)) { Ask.AddIgnoredActor(P); Going = P->GetVelocity() / 100; } Ask.bTraceComplex = true;
	TArray<TArray<FTransform>> Bodies, Wheels; Bodies.SetNum(C.Cars.Num()); Wheels.SetNum(C.Cars.Num()); for (int32 I = 0; I < C.Cars.Num(); I++) { Bodies[I].SetNum(Moves[I].Num); Wheels[I].SetNum(Moves[I].Num * 4); }
	for (int32 I = 0; I < Cars.Num(); I++)
	{
		FMover& M = Cars[I]; const FCarModel& Q = C.Cars[M.Model];
		if (M.Edge < 0) { if (Now >= M.Retry) Spawn(I, 120); }
		else if (FVector::DistSquared(M.Pos, Me) > FMath::Square(40000.)) Spawn(I, 180);
		else
		{
			FVector To = Gate(M.Edge, !M.bIn, M.Lane) - M.Pos; To.Z = 0; FVector Fwd = M.Rot.GetRightVector(); const FStreet* E = &C.Edges[M.Edge]; FVector Dir = C.Nodes[E->B] - C.Nodes[E->A]; Dir.Z = 0; bool bGone = false;
			if (M.bIn && (To.Size() < 300 || FVector::DotProduct(To, Fwd) < 0)) { M.bIn = false; To = Gate(M.Edge, true, M.Lane) - M.Pos; To.Z = 0; }
			else if (!M.bIn && (To.Size() < 250 || FVector::DotProduct(To, Dir) < 0)) { const int32 N = M.Route.Num() && C.Edges[M.Route[0]].A == E->B ? M.Route[0] : Next(M.Edge); if (M.Route.Num() && M.Route[0] == N) M.Route.RemoveAt(0); else M.Route.Reset(); if (N < 0) { Spawn(I, 180); bGone = true; } else { const int32 Old = M.Edge; if (M.Aside > 0) { const FVector D0 = (C.Nodes[C.Edges[Old].B] - C.Nodes[C.Edges[Old].A]) / 100, D1 = (C.Nodes[C.Edges[N].B] - C.Nodes[C.Edges[N].A]) / 100; M.AsideTill -= D0.Size2D(); if (M.AsideTill <= 0 || FVector::DotProduct(D0.GetSafeNormal2D(), D1.GetSafeNormal2D()) < .8) M.Aside = 0; } M.Edge = N; E = &C.Edges[N]; Dir = C.Nodes[E->B] - C.Nodes[E->A]; Dir.Z = 0; if (Q.Length > 8) M.Lane = -1; else { const int32 Spare = ABakuLanes::Cars(N); M.Lane += (ABakuLanes::Bus(Old) && ABakuLanes::Mine(Old) > 1 ? 1 : 0) - (ABakuLanes::Bus(N) && ABakuLanes::Mine(N) > 1 ? 1 : 0); const FVector DirNew = C.Nodes[C.Edges[N].B] - C.Nodes[C.Edges[N].A]; const float Side = FMath::RadiansToDegrees(FMath::Atan2(Dir.X * DirNew.Y - Dir.Y * DirNew.X, Dir.X * DirNew.X + Dir.Y * DirNew.Y)); M.Lane = Side > 32 ? 0 : Side < -32 ? Spare - 1 : FMath::Clamp(M.Lane, 0, Spare - 1); } M.bIn = true; To = Gate(N, false, M.Lane) - M.Pos; To.Z = 0; if (To.Size() < 250) { M.bIn = false; To = Gate(N, true, M.Lane) - M.Pos; To.Z = 0; } } }
			if (!bGone)
			{
				if (To.SizeSquared() < 100) To = Fwd; const float Turn = FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(FVector::DotProduct(Fwd.GetSafeNormal2D(), To.GetSafeNormal()), -1., 1.))); const float Limit = E->Speed > 0 ? E->Speed / 3.6f * FMath::Lerp(.92f, 1.15f, M.Zeal) : 99; float Want = FMath::Min(Limit, FMath::Lerp(M.Cruise, 4.f, FMath::Clamp(Turn / 60, 0.f, 1.f)));
				// döngədən əvvəl sürəti azaldır, işıqforsuz yolayrıcında içəridəkinə yol verir
				if (!M.bIn)
				{
					while (M.Route.Num() < 6) { const int32 K = Next(M.Route.Num() ? M.Route.Last() : M.Edge); if (K < 0) break; M.Route.Add(K); }
					// yol qabaqcadan bilinir: dönməyə 90 m qalmış lazımi zolağa keçir, 45 m qalmış işıq yandırır
					// yan zolağa yalnız orada yer olanda keçir, hər dəfə bir zolaq
					const FVector Ax = Dir.GetSafeNormal(), Rt(-Ax.Y, Ax.X, 0); const int32 Lanes = ABakuLanes::Cars(M.Edge);
					auto LaneSide = [&](int32 L) { return FVector::DotProduct(LaneAt(M.Edge, C.Nodes[E->A], L) - M.Pos, Rt) / 100; }; // zolağın ortası məndən nə qədər sağdadır, m
					// bu zolaqda qabaqda duran ilk şey: tamponlar arasındakı məsafə, m
					auto AheadIn = [&](double Side, float Reach, const FThing*& Who) { float Best = 999; Who = nullptr; for (const FThing& T : Things) { if (T.Car == I) continue; const FVector D = (T.Pos - M.Pos) / 100; if (FMath::Abs(D.Z) > 3.5) continue; const double U = FVector::DotProduct(D, Ax), Along = FMath::Abs(FVector::DotProduct(T.Nose, Ax)), Half = T.Half * Along + T.Wide * (1 - Along), Wide = T.Wide * Along + T.Half * (1 - Along); if (U < .5 || U > Reach + Half || FMath::Abs(FVector::DotProduct(D, Rt) - Side) > Wide + Q.Width / 2 + .15) continue; const float Free = U - Half - Q.Length / 2; if (Free < Best) { Best = Free; Who = &T; } } return Best; };
					auto Shift = [&](int32 To2)
					{
						if (To2 == M.Lane || Q.Length > 8 || M.Aside > 0) return false; const int32 New = M.Lane + (To2 > M.Lane ? 1 : -1); if (New < 0 || New >= Lanes) return false; const double Side = LaneSide(New);
						for (const FThing& T : Things) { if (T.Car == I) continue; const FVector D = (T.Pos - M.Pos) / 100; if (FMath::Abs(D.Z) > 3 || FMath::Abs(FVector::DotProduct(D, Rt) - Side) > T.Wide + Q.Width / 2 + .35) continue; const double U = FVector::DotProduct(D, Ax), V = T.Speed * FVector::DotProduct(T.Nose, Ax), Need = Q.Length / 2 + T.Half; if (U < Need + 2.5 + FMath::Max(0., M.Speed - V) * 1.5 && U > -Need - 2.5 - FMath::Max(0., V - M.Speed) * 1.8) return false; }
						M.Wink = New > M.Lane ? -1 : 1; M.WinkEnd = Now + 2.6f; M.Lane = New; return true;
					};
					const float ToEnd = To.Size() / 100, Red = Closed(M.Edge, FVector::DotProduct(C.Nodes[E->B] - M.Pos, Ax) / 100, M.Speed); const FThing* Who; const float Room = AheadIn(LaneSide(M.Lane), 70, Who); const float Its = Who ? Who->Speed * FVector::DotProduct(Who->Nose, Ax) : 99;
					// qırmızı işıqda gözləyən növbə maneə deyil, onu ötmürlər
					const bool bQueue = Red < 900 && Who && Red > Room - 6 && Red < Room + 60;
					if (Now > M.NextPass && Lanes > 1 && ToEnd > 22 && M.Turn == 0)
					{
						const bool bSlow = Who && Its < Limit * .72f && Room < FMath::Max(24.f, M.Speed * 3.4f); const FThing* Far0;
						if (bSlow && !bQueue) { for (int32 K : { M.Lane + 1, M.Lane - 1 }) if (K >= 0 && K < Lanes && AheadIn(LaneSide(K), 70, Far0) > Room + 11 && Shift(K)) { M.NextPass = Now + FMath::Lerp(4.5f, 2.2f, M.Zeal); break; } }
						else if (M.Lane > 0 && FMath::FRand() < Dt * .22f && AheadIn(LaneSide(M.Lane - 1), 60, Far0) > FMath::Max(38.f, M.Speed * 4) && Shift(M.Lane - 1)) M.NextPass = Now + 6;
						else if (bQueue && Room > 6 && FMath::FRand() < Dt * 1.5f) { for (int32 K : { M.Lane - 1, M.Lane + 1 }) if (K >= 0 && K < Lanes && AheadIn(LaneSide(K), 70, Far0) > Room + 9 && Shift(K)) { M.NextPass = Now + 3; break; } } // qısa növbəni seçir
					}
					// tək zolaqda: yolu bağlayan dayanıbsa və qarşı tərəf boşdursa, yanından ehtiyatla keçir
					const double U0 = FVector::DotProduct(M.Pos - C.Nodes[E->A], Ax) / 100; if (M.Aside > 0 && U0 > M.AsideTill) { M.Aside = 0; M.Wink = 1; M.WinkEnd = Now + 1.5f; }
					M.Waited = Who && !bQueue && FMath::Abs(Its) < .5f && Room < 11 ? M.Waited + Dt : 0;
					if (M.Aside <= 0 && Q.Length < 8 && Who && M.Waited > FMath::Lerp(1.6f, .5f, M.Zeal) && M.Speed < 5 && Room > 1.6f && (Who->Kind > 0 || Cars[Who->Car].Waited < .2f))
					{
						const double Mid = FVector::DotProduct(Who->Pos - M.Pos, Rt) / 100, Need = Who->Wide + Q.Width / 2 + .55 - Mid + LaneSide(M.Lane), Line = ABakuLanes::Offset(M.Edge, M.Lane) - Need, Past = U0 + Room + Who->Half * 2 + Q.Length + 1.5; bool bOk = Need > .2 && Line - Q.Width / 2 > -E->W / 2 - (E->One ? 0 : .1) && Past + 3 < U0 + ToEnd + (Trim[E->B] > 0 ? 0 : 32);
						for (const FThing& T : Things) { if (!bOk) break; if (T.Car == I || &T == Who) continue; const FVector D = (T.Pos - M.Pos) / 100; if (FMath::Abs(D.Z) > 3) continue; const double U = FVector::DotProduct(D, Ax), V = FVector::DotProduct(D, Rt) - (LaneSide(M.Lane) - Need), Come = FMath::Max(0., -T.Speed * FVector::DotProduct(T.Nose, Ax)); if (FMath::Abs(V) < T.Wide + Q.Width / 2 + .4 && U > -T.Half - Q.Length && U < Past - U0 + 5 + Come * 6) bOk = false; }
						if (bOk) { M.Aside = Need; M.AsideTill = Past; M.Wink = -1; M.WinkEnd = Now + 2.5f; }
					}
					if (M.Aside > 0) Want = FMath::Min(Want, 4.6f); else if (Who && Who->Kind > 0 && !bQueue && FMath::Abs(Its) < .5f && Lanes < 2) Want = FMath::Min(Want, FMath::Sqrt(5 * FMath::Max(0.f, Room - 5.2f))); // çıxmağa yer saxlayır
					FVector Way0 = Dir.GetSafeNormal(); float Left = To.Size() / 100, Bend = 0; M.Turn = 0; float Far = Left; bool bFirst = true;
					for (int32 K : M.Route)
					{
						const FStreet& F = C.Edges[K]; FVector Way = C.Nodes[F.B] - C.Nodes[F.A]; Way.Z = 0; const float Part = Way.Size() / 100; Way = Way.GetSafeNormal(); const float Angle = FMath::RadiansToDegrees(FMath::Atan2(Way0.X * Way.Y - Way0.Y * Way.X, FVector::DotProduct(Way0, Way))), Hard = FMath::Abs(Angle); if (bFirst) { Bend = Hard; bFirst = false; }
						if (Hard > 8) { const float Slow = FMath::Lerp(11.f, 4.1f, FMath::Clamp((Hard - 8) / 48, 0.f, 1.f)); Want = FMath::Min(Want, FMath::Sqrt(Slow * Slow + 4.6f * FMath::Max(0.f, Far - 2))); }
						if (!M.Turn && Hard > 32 && Far < 90 && Trim[F.A] > 0) { M.Turn = Angle > 0 ? 1 : -1; M.Signal = Far < 45 ? M.Turn : 0; if (Left > 14) Shift(M.Turn > 0 ? 0 : Lanes - 1); } Way0 = Way; Far += Part; if (Far > 95) break;
					}
					if (!M.Turn) M.Signal = Now < M.WinkEnd ? M.Wink : 0;
					// qarşıda avtobus zolağı başlayırsa, ona çatmamış bir zolaq sola keçir
					if (Q.Length < 8 && !ABakuLanes::Bus(M.Edge) && ABakuLanes::Mine(M.Edge) > 1) { float Ahead = To.Size() / 100; for (int32 K : M.Route) { if (Ahead > 70) break; if (ABakuLanes::Bus(K) && ABakuLanes::Mine(K) > 1) { if (M.Lane < 1) Shift(1); break; } Ahead += FVector::Dist2D(C.Nodes[C.Edges[K].A], C.Nodes[C.Edges[K].B]) / 100; } }
					if (M.Route.Num())
					{
						// böyük yoldan və sağdan gələnə, sola dönəndə isə qarşıdan düz gələnə yol verilir
						if (Left < 26 && Trim[E->B] > 0 && M.Waited < 7 && (M.Turn < 0 || Red > 900 && !C.SignalsOf.Contains(M.Edge)))
						{
							const FVector Node = C.Nodes[E->B]; const bool bLit = C.SignalsOf.Contains(M.Edge); const float Mine = FMath::Max(1.2f, Left / FMath::Max(3.f, M.Speed)); bool bGive = false;
							for (const FThing& T : Things)
							{
								if (T.Car == I || T.Speed < 1.2f) continue; const FVector D = (Node - T.Pos) / 100; const double Dist = D.Size2D(); if (Dist > 60 || FMath::Abs(D.Z) > 4 || FVector::DotProduct(D, T.Nose) < Dist * .8) continue; const float When = FMath::Max(0., Dist - Trim[E->B]) / T.Speed; if (When > Mine + 2.2f) continue;
								const double Same = FVector::DotProduct(T.Nose, Ax), FromRight = FVector::DotProduct(T.Nose, -Rt); const FMover* O = T.Car >= 0 ? &Cars[T.Car] : nullptr; /* O bu kadrda yoldan götürülmüş ola bilər, onda Edge -1-dir */ if (O && (O->Edge < 0 || O->bIn || C.Edges[O->Edge].B != E->B)) continue;
								if (Same < -.7) { if (M.Turn < 0 && (!O || O->Turn >= 0)) bGive = true; } else if (!bLit && FMath::Abs(Same) < .7) { const float Wide = O ? C.Edges[O->Edge].W : 99; if (Wide > E->W + 1.4f || (Wide > E->W - 1.4f && FromRight > .5)) bGive = true; } if (bGive) break;
							}
							if (bGive) Want = FMath::Min(Want, FMath::Sqrt(5.5f * FMath::Max(0.f, Left - .8f)));
						}
						if (Left < 18 && M.Blocked < 4 && C.Out[E->B].Num() > 2 && !C.SignalsOf.Contains(M.Edge)) for (int32 J = 0; J < Cars.Num(); J++)
						{
							const FMover& O = Cars[J]; if (J == I || O.Edge < 0 || !O.bIn || C.Edges[O.Edge].A != E->B) continue; const float Same = FVector::DotProduct(O.Rot.GetRightVector(), Fwd); if (Same > .7f || (Same < -.7f && Bend < 30)) continue; Want = FMath::Min(Want, FMath::Sqrt(6 * FMath::Max(0.f, Left - .5f)));
						}
					}
				}
				const float Head = M.Speed * FMath::Lerp(.95f, .45f, M.Zeal) + FMath::Lerp(1.6f, .3f, M.Zeal);
				if (Crowd && FVector::DistSquared2D(M.Pos, Me) < 400000000.)
					Want = FMath::Min(Want, Crowd->RoadLimit(M.Pos, Fwd, M.Speed, Q.Length, Q.Width));
				if (M.Aside > 0) { for (const FThing& T : Things) { if (T.Car == I || FVector::DistSquared2D(T.Pos, M.Pos) > 4e6) continue; const double Same = FVector::DotProduct(T.Nose, Fwd); if (T.Car >= 0 && T.Speed > .5f) { Want = FMath::Min(Want, Gap(M.Pos, Fwd, T.Pos, Q.Length / 2 + T.Half + 1.2f, T.Speed * Same, 20)); continue; } for (float When : { .25f, .6f, 1.f }) if (Meet(M.Pos + Fwd * FMath::Max(1.f, M.Speed) * When * 100, FQuat(FVector::UpVector, M.Rate * When).RotateVector(Fwd).GetSafeNormal2D(), Q.Length * 50, Q.Width * 50 + 8, T.Pos, T.Nose, T.Half * 100, T.Wide * 100)) { Want = FMath::Min(Want, When > .7f ? 1.6f : When > .4f ? .8f : 0.f); break; } } if (!PC.Equals(Me, 1)) Want = FMath::Min(Want, Gap(M.Pos, Fwd, Me, Q.Length / 2 + 2.2f, 0, 20)); }
				else Want = FMath::Min(Want, Gap(M.Pos, Fwd, Me, Q.Length / 2 + 3.2f + Head, FVector::DotProduct(Going, Fwd), 40)); if (M.Aside <= 0) Want = FMath::Min(Want, Gap(M.Pos, Fwd, PC, Q.Length / 2 + 3.6f + Head, FVector::DotProduct(Going, Fwd), 40)); const float Stop = (M.bIn ? 999 : Closed(M.Edge, FVector::DotProduct(C.Nodes[E->B] - M.Pos, Dir.GetSafeNormal()) / 100, M.Speed)) - Q.Length / 2 - .6f; if (Stop < 70) Want = FMath::Min(Want, FMath::Sqrt(FMath::Max(0.f, Stop) * 6.4f)); if (Stop < 900) M.Blocked = 0;
				if (M.Aside <= 0) for (int32 J = 0; J < Cars.Num(); J++) if (J != I && Cars[J].Edge >= 0) { const float Same = FVector::DotProduct(Cars[J].Rot.GetRightVector(), Fwd); Want = FMath::Min(Want, Gap(M.Pos, Fwd, Cars[J].Pos, (Q.Length + C.Cars[Cars[J].Model].Length) / 2 + 1.4f + (Same > .5f ? Head : 0), Cars[J].Speed * Same, Same > .5f ? 45 : 14, Same > .5f && FVector::DistSquared2D(M.Pos, Cars[J].Pos) < 1.7e6 ? 4.6f : 3.f)); }
				// yolayrıcında yolları kəsişəcək iki maşından biri əvvəlcədən yavaşlayır: qarşı tərəf qabaqdadırsa, ona yol verilir
				if (M.Blocked < 3 && M.Speed > .2f) for (int32 J = 0; J < Cars.Num(); J++)
				{
					const FMover& O = Cars[J]; if (J == I || O.Edge < 0 || O.Speed < .2f || FVector::DistSquared2D(O.Pos, M.Pos) > 6.8e6) continue; const FVector Its = O.Rot.GetRightVector(), D = O.Pos - M.Pos; const float Same = FVector::DotProduct(Its, Fwd); if (Same > .6f || Same < -.9f) continue;
					const double Mine = FVector::DotProduct(D, Fwd), Theirs = -FVector::DotProduct(D, Its); if (Mine < 0 || (Theirs > 0 && (Mine < Theirs || (Mine == Theirs && I < J)))) continue;
					for (float When : { .4f, .8f, 1.2f, 1.6f }) if (Meet(M.Pos + Fwd * M.Speed * When * 100, Fwd.GetSafeNormal2D(), Q.Length * 50 + 30, Q.Width * 50 + 20, O.Pos + Its * O.Speed * When * 100, Its.GetSafeNormal2D(), C.Cars[O.Model].Length * 50 + 30, C.Cars[O.Model].Width * 50 + 20)) { Want = FMath::Min(Want, FMath::Sqrt(7 * FMath::Max(0.f, M.Speed * When - 1.2f))); break; }
				}
				// avtobus 12 metrdir: burnundan arxasına qədər dörd yerdən yoxlanır, qarşıdan keçəcəyi yer də nəzərə alınır
				if (M.Aside <= 0) for (int32 J = 0; J < ABakuBuses::Where.Num() && J < ABakuBuses::Which.Num(); J++)
				{
					const FVector O = ABakuBuses::Where[J]; if (FVector::DistSquared2D(O, M.Pos) > 2.5e7) continue; const FVector Its = ABakuBuses::Which[J].Key.GetRightVector(); const float Same = FVector::DotProduct(Its, Fwd); for (float U : { -450.f, -150.f, 150.f, 450.f }) Want = FMath::Min(Want, Gap(M.Pos, Fwd, O + Its * U, Q.Length / 2 + (FMath::Abs(Same) > .7f ? 2.9f : 2.6f) + Head * .6f, 0, 32, 4.4f));
					if (M.Blocked < 4 && FMath::Abs(Same) < .85f && FVector::DotProduct(O - M.Pos, Fwd) > 0) for (float When : { .6f, 1.2f, 1.8f }) if (Meet(M.Pos + Fwd * M.Speed * When * 100, Fwd.GetSafeNormal2D(), Q.Length * 50 + 40, Q.Width * 50 + 30, O + Its * When * 500, Its.GetSafeNormal2D(), 640, 150)) { Want = FMath::Min(Want, FMath::Sqrt(7 * FMath::Max(0.f, M.Speed * When - 1.5f))); break; }
				} if (M.Aside <= 0) for (const auto& O : Others) if (const ABakuCar* L = O.Get()) Want = FMath::Min(Want, Gap(M.Pos, Fwd, L->GetActorLocation() - FVector(0, 0, 70), (Q.Length + C.Cars[L->ModelIndex].Length) / 2 + 1.6f + Head, FVector::DotProduct(L->GetVelocity() / 100, Fwd), 40));
				M.Blocked = M.Speed < .3f ? M.Blocked + Dt : 0; if (M.Blocked > 14 && FVector::DistSquared(M.Pos, Me) > 9e6) { M.Blocked = 0; Spawn(I, 120); }
				else
				{
					const float Was = M.Speed; M.BrakeTime = Want < M.Speed-.55f ? .28f : FMath::Max(0.f,M.BrakeTime-Dt);
                    M.Speed = FMath::FInterpConstantTo(M.Speed, Want, Dt, Want < M.Speed ? FMath::Clamp((M.Speed - Want) * 4, 1.2f, 9.f) : FMath::Lerp(1.5f, 3.4f, M.Zeal) * (Q.Length > 8 ? .7f : 1)); if (Dt > .001f) { M.Push = FMath::FInterpTo(M.Push, (M.Speed - Was) / Dt, Dt, 9); const float Stiff = Q.Length > 8 ? 40 : 85, Damp = Q.Length > 8 ? 4.4f : 6.2f, Rough = FMath::FRandRange(-1.f, 1.f) * M.Speed * .011f; M.NodV += (Stiff * (M.Push * .42f - M.Nod) - Damp * M.NodV + Rough / Dt) * Dt; M.Nod += M.NodV * Dt; M.LeanV += (Stiff * (M.Speed * M.Rate * .5f - M.Lean) - Damp * M.LeanV + Rough * .7f / Dt) * Dt; M.Lean += M.LeanV * Dt; } Fwd.Z = 0; Fwd.Normalize();
					// zolağın ortasını tutur: hədəf zolağın üstündə bir az qabaqdakı nöqtədir
					if (!M.bIn) { FVector P0 = Gate(M.Edge, false, M.Lane), P1 = Gate(M.Edge, true, M.Lane); P0.Z = P1.Z = 0; const FVector Along = (P1 - P0).GetSafeNormal(), Here(M.Pos.X, M.Pos.Y, 0); const FVector Side(-Along.Y, Along.X, 0); P0 -= Side * M.Aside * 100; const double Off = FMath::Abs(FVector::DotProduct(Here - P0, Side)), U = FVector::DotProduct(Here - P0, Along) + (M.Aside > 0 && Off > 40 ? 330.f : FMath::Max(700.f, M.Speed * 115)); To = P0 + Along * U - Here; } else if (M.Aside > 0) { const FVector Ax2 = Dir.GetSafeNormal2D(); To -= FVector(-Ax2.Y, Ax2.X, 0) * M.Aside * 100; }
					const float A = FMath::Atan2(Fwd.X * To.Y - Fwd.Y * To.X, Fwd.X * To.X + Fwd.Y * To.Y), Max = FMath::Min3(1.6f, M.Speed / 4.3f, 6.5f / FMath::Max(M.Speed, 1.f)); M.Rate = FMath::Clamp(FMath::FInterpTo(M.Rate, FMath::Clamp(A * 3.4f, -Max, Max), Dt, 8), -Max, Max); const FVector H = FQuat(FVector::UpVector, M.Rate * Dt).RotateVector(Fwd); M.Pos += H * M.Speed * Dt * 100;
					if ((GFrameCounter + I) % 3 == 0 || M.Road > 1e8) { FHitResult G; if (GetWorld()->LineTraceSingleByChannel(G, M.Pos + FVector(0, 0, M.Road > 1e8 ? 480 : 250), M.Pos - FVector(0, 0, 900), ECC_Visibility, Ask)) { M.Road = G.ImpactPoint.Z; if (G.ImpactNormal.Z > .8f) M.Up = G.ImpactNormal; } } const FVector N = M.Up; if (M.Road>1e8) M.Road=M.Pos.Z; M.Road -= (N.X * H.X + N.Y * H.Y) / N.Z * M.Speed * Dt * 100; M.Pos.Z = FMath::Lerp(M.Pos.Z, M.Road, 1 - FMath::Exp(-22 * Dt)); /* yalnız mailliyi yumşaldır: dönmə yumşalanda maşın yüksək kadrda yoldan çıxırdı */ M.Soft = FMath::Lerp(M.Soft, N, 1 - FMath::Exp(-12 * Dt)).GetSafeNormal(); M.Rot = FRotationMatrix::MakeFromZY(M.Soft, H).ToQuat(); M.Spin = FMath::Fmod(M.Spin + M.Speed / Q.Radius * Dt, UE_TWO_PI);
				}
			}
		}
		const FTransform Flat(M.Rot, M.Pos, M.Edge < 0 ? FVector(.001) : FVector(1));
		// kuzov əyləcdə burnunu əyir, döngədə çölə yatır; ön təkərlər dönür
		const FTransform T(M.Rot * FQuat(FVector::ForwardVector, FMath::DegreesToRadians(FMath::Clamp(M.Nod, -3.4f, 2.6f))) * FQuat(FVector::RightVector, FMath::DegreesToRadians(FMath::Clamp(M.Lean, -4.2f, 4.2f))), M.Pos, Flat.GetScale3D()); const float Steer = M.Speed > .3f ? FMath::Clamp(FMath::Atan((Q.AxleF - Q.AxleR) * M.Rate / M.Speed), -.6f, .6f) : 0; const FVector Mount=RearGlass[M.Model];
        const bool Lit=M.Edge>=0 && (M.BrakeTime>0 || M.Speed<.2f) && !Mount.IsZero()
            && Baku::StreetZone(M.Pos);
        const FTransform Strip = Lit ? FTransform(M.Rot,T.TransformPosition(Mount),FVector(.38,.025,.029))
            : FTransform(FQuat::Identity,FVector(0,0,-5e5),FVector(.001));
        BrakeBars->UpdateInstanceTransform(I,Strip,true,I==Cars.Num()-1,true);
        Shine(I, T, M.BrakeTime > 0 || M.Speed < .2f);
        Bodies[M.Model][M.Index] = T; TArray<FTransform> W; WheelsOf(Flat, M.Model, M.Spin, W, Steer); for (int32 K = 0; K < 4; K++) Wheels[M.Model][M.Index * 4 + K] = W[K]; // Uzaqdan təkrar istifadə edilən qutunun sıçrayışı sürətə çevrilməsin.
		const FVector Center = M.Pos + FVector(0, 0, Q.Height * 55);
		const bool bReused = FVector::DistSquared(Boxes[I]->GetComponentLocation(), Center) > 500. * 500.;
		Boxes[I]->SetWorldLocationAndRotation(Center, M.Rot, false, nullptr, bReused ? ETeleportType::TeleportPhysics : ETeleportType::None);
	}
	for (int32 I = 0; I < C.Cars.Num(); I++) if (Moves[I].Num) { auto& Q = Moves[I]; auto Send = [](UInstancedStaticMeshComponent* K, const TArray<FTransform>& Now2, TArray<FTransform>& Was) { if (Was.Num() != Now2.Num()) { Was = Now2; K->SetHasPerInstancePrevTransforms(true); } else for (int32 J = 0; J < Was.Num(); J++) if (FVector::DistSquared(Was[J].GetLocation(), Now2[J].GetLocation()) > 9e4) Was[J] = Now2[J]; const bool bFirst = !K->GetInstanceCount() || K->PerInstancePrevTransform.Num() != Now2.Num(); K->BatchUpdateInstancesTransforms(0, Now2, Was, true, bFirst, false); /* no full rebuild: it would forget where everything was */ Was = Now2; }; Send(Q.Body, Bodies[I], Q.WasBody); Send(Q.Wheel, Wheels[I], Q.WasWheel); }
	if (Glow) { if (GlowWas.Num() != GlowNow.Num()) GlowWas = GlowNow; const bool bFirst = Glow->PerInstancePrevTransform.Num() != GlowNow.Num(); for (int32 J = 0; J < GlowNow.Num(); J++) if (FVector::DistSquared(GlowWas[J].GetLocation(), GlowNow[J].GetLocation()) > 9e4) GlowWas[J] = GlowNow[J]; Glow->BatchUpdateInstancesTransforms(0, GlowNow, GlowWas, true, bFirst, false); GlowWas = GlowNow; }
	Report(Dt);
	if (Now > NextBoxes) { NextBoxes = Now + .3f; TArray<TPair<double, const FSlot*>> L; const FIntPoint K = BlockOf(Me); for (int32 X = -1; X <= 1; X++) for (int32 Y = -1; Y <= 1; Y++) if (const int32* B = C.BlockAt.Find(K + FIntPoint(X, Y))) if (const FParked* P = Parked.Find(*B)) for (const FSlot& S : P->Slots) { const double D = FVector::DistSquared(S.Pos, Me); if (!S.bTaken && D < 6.4e7) L.Add({ D, &S }); } L.Sort([](const auto& A, const auto& B) { return A.Key < B.Key; }); for (int32 J = 0; J < ParkBoxes.Num(); J++) { if (J < L.Num()) { const FSlot& S = *L[J].Value; const FCarModel& Q = C.Cars[S.Model]; ParkBoxes[J]->SetBoxExtent(FVector(Q.Width * 48, Q.Length * 49, Q.Height * 40)); ParkBoxes[J]->SetWorldLocationAndRotation(S.Pos + S.Rot.GetUpVector() * Q.Height * 55, S.Rot, false, nullptr, ETeleportType::TeleportPhysics); } else ParkBoxes[J]->SetWorldLocation(FVector(0, 0, -5e5), false, nullptr, ETeleportType::TeleportPhysics); } }
	Lights();
}
TArray<float> ABakuTraffic::NodeHalf;
bool ABakuTraffic::Example(int32 Kind, FTransform& Where) const { const FVector Me = Focus(); double BD = 1e18; for (const auto& M : Cars) { if (M.Edge < 0 || City().Cars[M.Model].Length > 6) continue; if (!(Kind == 0 ? M.Signal != 0 && M.Speed > 2 : Kind == 1 ? M.BrakeTime > 0 && M.Speed > 2 : FMath::Abs(M.Rate) > .35f)) continue; const double Q = FVector::DistSquared2D(M.Pos, Me); if (Q < BD) { BD = Q; Where = FTransform(M.Rot, M.Pos); } } return BD < 4e8; }
// 0, 1 arxa işıqlar (gecə zəif, əyləcdə tam yanır), 2-5 dönmə işıqları: arxa və ön, sol və sağ
void ABakuTraffic::Shine(int32 I, const FTransform& T, bool bBrake)
{
	static const FTransform Off(FQuat::Identity, FVector(0, 0, -5e5), FVector(.001)); const FMover& M = Cars[I]; const auto& L = LampAt[M.Model]; const bool bFlash = M.Signal && FMath::Fmod(GetWorld()->GetTimeSeconds() * 1.5 + I * .37, 1.) < .5, bNear = M.Edge >= 0 && FVector::DistSquared(M.Pos, Focus()) < 3.2e8; const float Red = bBrake ? 1 : NightNow > .3f ? .5f : 0;
	for (int32 K = 0; K < 6; K++)
	{
		FTransform& O = GlowNow[I * 6 + K]; const bool bLeft = K % 2 == 0, bTail = K < 4; const float Size = !bNear ? 0 : K < 2 ? Red : bFlash && (M.Signal < 0) == bLeft ? .8f : 0; if (Size <= 0) { O = Off; continue; }
		FVector P = bTail ? L.Key : L.Value; if (K >= 2 && bTail) P.Z += 9; P.X *= bLeft ? 1 : -1; O = FTransform(T.GetRotation(), T.TransformPosition(P), FVector(.17f, .035f, .085f) * Size);
	}
}
// -BakuTrafficLog: küçə maşınlarının sürüşünü ölçür (yalnız sınaq üçün)
void ABakuTraffic::Report(float Dt)
{
	static const bool bOn = FParse::Param(FCommandLine::Get(), TEXT("BakuTrafficLog")); if (!bOn || Dt <= 0) return; static double Time = 0, Speeds = 0, Waits = 0, Hard = 0, Slides = 0, Many = 0; static int32 Touch = 0; static double OnBus = 0, InLane = 0, Astray = 0, Passes = 0; for (const auto& Q : Cars) Passes += Q.Aside > 0; static TSet<uint32> Pairs; static float Worst = 0; const FCity& C = City(); Time += Dt;
	for (int32 I = 0; I < Cars.Num(); I++)
	{
		const FMover& M = Cars[I]; if (M.Edge < 0) continue; Many++; Speeds += M.Speed; Waits += M.Speed < .3f; Hard += M.Push < -4.5f; Slides += M.Speed * FMath::Abs(M.Rate) > 6; Worst = FMath::Min(Worst, M.Push); const FVector N = M.Rot.GetRightVector().GetSafeNormal2D();
		if (!M.bIn) { const FStreet& E = C.Edges[M.Edge]; const FVector A = C.Nodes[E.A], D = (C.Nodes[E.B] - A).GetSafeNormal2D(), W = M.Pos - A; const float Off = (W.X * -D.Y + W.Y * D.X) / 100; static TMap<int32, double> Told; static double Clock = 0; if (I == 0) Clock += Dt; if (FMath::Abs(Off) > E.W / 2 + 2) { Astray++; double& T = Told.FindOrAdd(I, -99); if (Clock - T > 4) { T = Clock; UE_LOG(LogTemp, Display, TEXT("BAKU astray: car %d edge %d, %.0f of %.0f m, off %.1f want %.1f aside %.1f, lane %d, %.0f km/h, heading %.0f, waited %.1f, turn %d"), I, M.Edge, FVector::DotProduct(W, D) / 100, FVector::Dist2D(A, C.Nodes[E.B]) / 100, Off, ABakuLanes::Offset(M.Edge, M.Lane), M.Aside, M.Lane, M.Speed * 3.6f, FMath::RadiansToDegrees(FMath::Atan2(D.X * N.Y - D.Y * N.X, FVector::DotProduct(D, N))), M.Waited, M.Turn); } } }
		if (C.Cars[M.Model].Length < 8 && !M.bIn && ABakuLanes::Bus(M.Edge)) { const FStreet& E = C.Edges[M.Edge]; const FVector A = C.Nodes[E.A], D = (C.Nodes[E.B] - A).GetSafeNormal2D(), W = M.Pos - A; const float Off = (W.X * -D.Y + W.Y * D.X) / 100; OnBus++; InLane += Off > E.W / 2 - .3f - (E.W - .6f) / FMath::Max(1, E.Lanes); { static float Quiet = 0; Quiet -= Dt; if (Off > E.W / 2 - .3f - (E.W - .6f) / FMath::Max(1, E.Lanes) && Quiet < 0) { Quiet = 3; const float Long = FVector::Dist2D(A, C.Nodes[E.B]) / 100, U = FVector::DotProduct(W, D) / 100; UE_LOG(LogTemp, Display, TEXT("BAKU in bus lane: car %d edge %d, %.0f of %.0f m, lane %d of %d, off %.1f want %.1f, width %.1f, %.0f km/h, turn %d, heading %.0f, stood %.1f"), I, M.Edge, U, Long, M.Lane, ABakuLanes::Cars(M.Edge), Off, ABakuLanes::Offset(M.Edge, M.Lane), E.W, M.Speed * 3.6f, M.Turn, FMath::RadiansToDegrees(FMath::Atan2(D.X * N.Y - D.Y * N.X, FVector::DotProduct(D, N))), M.Blocked); } } }
		for (int32 J = I + 1; J < Cars.Num(); J++) if (Cars[J].Edge >= 0 && FVector::DistSquared(M.Pos, Cars[J].Pos) < 2e6 && Meet(M.Pos, N, C.Cars[M.Model].Length * 48, C.Cars[M.Model].Width * 48, Cars[J].Pos, Cars[J].Rot.GetRightVector().GetSafeNormal2D(), C.Cars[Cars[J].Model].Length * 48, C.Cars[Cars[J].Model].Width * 48)) { bool bWas = false; Pairs.Add(I * 1000 + J, &bWas); if (!bWas) { Touch++; const FMover& O = Cars[J]; UE_LOG(LogTemp, Display, TEXT("BAKU touch: same way %.2f, inside %d %d, speeds %.0f %.0f, same street %d, lanes %d %d, signal here %d, lengths %.0f %.0f, stood %.0f %.0f, sideways %.1f along %.1f"), FVector::DotProduct(N, O.Rot.GetRightVector()), M.bIn, O.bIn, M.Speed * 3.6f, O.Speed * 3.6f, M.Edge == O.Edge, M.Lane, O.Lane, C.SignalsOf.Contains(M.Edge) || C.SignalsOf.Contains(O.Edge), C.Cars[M.Model].Length, C.Cars[O.Model].Length, M.Blocked, O.Blocked, FMath::Abs(FVector::DotProduct(O.Pos - M.Pos, FVector(-N.Y, N.X, 0))) / 100, FVector::DotProduct(O.Pos - M.Pos, N) / 100); } }
	}
	static int32 IntoBus = 0; static TSet<int32> BusPairs; for (int32 I = 0; I < Cars.Num(); I++) if (Cars[I].Edge >= 0) for (int32 J = 0; J < ABakuBuses::Where.Num() && J < ABakuBuses::Which.Num(); J++) if (FVector::DistSquared(Cars[I].Pos, ABakuBuses::Where[J]) < 4e6 && Meet(Cars[I].Pos, Cars[I].Rot.GetRightVector().GetSafeNormal2D(), C.Cars[Cars[I].Model].Length * 47, C.Cars[Cars[I].Model].Width * 47, ABakuBuses::Where[J], ABakuBuses::Which[J].Key.GetRightVector().GetSafeNormal2D(), 590, 122)) { bool bWas = false; BusPairs.Add(I * 100 + J, &bWas); if (!bWas) { IntoBus++; const FVector Bf = ABakuBuses::Which[J].Key.GetRightVector(), Dd = Cars[I].Pos - ABakuBuses::Where[J]; UE_LOG(LogTemp, Display, TEXT("BAKU bus touch: same way %.2f, car is %.1f m along the bus and %.1f m right, car %.0f km/h, in junction %d, lane %d of %d, bus lane here %d, stood %.0f"), FVector::DotProduct(Bf, Cars[I].Rot.GetRightVector()), FVector::DotProduct(Dd, Bf) / 100, FVector::DotProduct(Dd, FVector(-Bf.Y, Bf.X, 0)) / 100, Cars[I].Speed * 3.6f, Cars[I].bIn, Cars[I].Lane, ABakuLanes::Cars(Cars[I].Edge), ABakuLanes::Bus(Cars[I].Edge), Cars[I].Blocked); } }
	if (Time > 15) { UE_LOG(LogTemp, Display, TEXT("BAKU TRAFFIC off the road %.2f%% of the time, passing a standing car %.2f%%"), 100 * Astray / FMath::Max(1., Many), 100 * Passes / FMath::Max(1., Many)); UE_LOG(LogTemp, Display, TEXT("BAKU TRAFFIC cars that touched a bus: %d, buses near: %d"), IntoBus, ABakuBuses::Where.Num()); IntoBus = 0; BusPairs.Reset(); UE_LOG(LogTemp, Display, TEXT("BAKU TRAFFIC average %.1f km/h, waiting %.0f%%, hard braking %.1f%%, hard turning %.1f%%, strongest brake %.1f m/s2, pairs that touched %d; beside a bus lane %.0f%% of cars, of them inside it %.1f%%"), Speeds / FMath::Max(1., Many) * 3.6, 100 * Waits / FMath::Max(1., Many), 100 * Hard / FMath::Max(1., Many), 100 * Slides / FMath::Max(1., Many), Worst, Touch, 100 * OnBus / FMath::Max(1., Many), 100 * InLane / FMath::Max(1., OnBus)); OnBus = InLane = 0; Time = Speeds = Waits = Hard = Slides = Many = 0; Worst = 0; Touch = 0; Pairs.Reset(); }
}
void ABakuTraffic::EachCar(TFunctionRef<void(const FVector&, float)> F) const { const FCity& C = City(); for (const auto& M : Cars) if (M.Edge >= 0) F(M.Pos, C.Cars[M.Model].Length / 2); }
void ABakuTraffic::Lights()
{
	const FCity& C = City(); static const FLinearColor On[] = { FLinearColor(.02f, 1, .25f), FLinearColor(1, .55f, .02f), FLinearColor(1, .03f, .02f) }; bool bAny = false; const double Now = GetWorld()->GetTimeSeconds();
	// only the lights of the nine blocks around
	const FIntPoint At = BlockOf(Focus()); if (At != ShownAt) { ShownAt = At; Shown.Reset(); for (int32 X = -1; X <= 1; X++) for (int32 Y = -1; Y <= 1; Y++) if (const auto* B = C.Block(At + FIntPoint(X, Y))) Shown.Append(B->Signals); Lamps->ClearInstances(); TArray<FTransform> L; for (int32 I : Shown) for (int32 K = 0; K < 3; K++) L.Add(FTransform(FQuat::Identity, C.Signals[I].At + FVector(0, 0, K == 2 ? 318 : K == 1 ? 288 : 258) - Heading(C.Signals[I].Heading) * 11, FVector(.2f))); if (L.Num()) Lamps->AddInstances(L, false, true); LampState.Init(-1, Shown.Num()); }
	for (int32 I = 0; I < Shown.Num(); I++) { const int32 S = SignalState(C.Signals[Shown[I]], Now); if (S == LampState[I]) continue; LampState[I] = S; bAny = true; for (int32 K = 0; K < 3; K++) { const FLinearColor L = K == S ? On[K] : FLinearColor(.01f, .01f, .01f); Lamps->SetCustomData(I * 3 + K, { L.R, L.G, L.B }); } }
	if (bAny) Lamps->MarkRenderStateDirty();
}

// ---- day and night
float ABakuSky::WetNow = 0;
// Buludlu havanın rəqəmləri: konsolda dəyişib dərhal baxmaq olur (Baku.Sun 9000)
static bool GTouched = false; static int32 GPart = -1, GHava = -1;
#define KNOB(N, V) static float K##N = V; static FAutoConsoleVariableRef C##N(TEXT("Baku.") TEXT(#N), K##N, TEXT(""), FConsoleVariableDelegate::CreateLambda([](IConsoleVariable*) { GTouched = true; }));
KNOB(Sun, 12000) KNOB(SunDusk, 3000) KNOB(Light, 5600) KNOB(LightDusk, 1600) KNOB(LightNight, 1.6f) KNOB(Town, .34f) KNOB(Fog, .0065f) KNOB(FogFar, 14000) KNOB(ExpLow, 11.7f) KNOB(ExpHigh, 13.8f) KNOB(Sat, .76f) KNOB(Contrast, 1.13f) KNOB(Gamma, .97f) KNOB(Vignette, .36f) KNOB(Bloom, .7f) KNOB(Grain, .1f) KNOB(Blur, .32f) KNOB(Wet, 1) KNOB(Soft, 5) KNOB(SkyLight, 1)
static FAutoConsoleVariableRef CPart(TEXT("Baku.Vaxt"), GPart, TEXT("0 gunduz, 1 axsham, 2 gece")); static FAutoConsoleVariableRef CHava(TEXT("Baku.Hava"), GHava, TEXT("0 gunesli, 1 yagishdan sonra"));
ABakuSky::ABakuSky() { PrimaryActorTick.bCanEverTick = true; RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root")); }
void ABakuSky::BeginPlay()
{
	Super::BeginPlay(); Sun = Cast<ADirectionalLight>(UGameplayStatics::GetActorOfClass(this, ADirectionalLight::StaticClass())); Sky = Cast<ASkyLight>(UGameplayStatics::GetActorOfClass(this, ASkyLight::StaticClass())); Post = Cast<APostProcessVolume>(UGameplayStatics::GetActorOfClass(this, APostProcessVolume::StaticClass())); Mood = LoadObject<UMaterialParameterCollection>(nullptr, TEXT("/Game/Materials/Mood2.Mood2"));
	for (int32 I = 0; I < 26; I++) { auto* S = NewObject<USpotLightComponent>(this); S->SetupAttachment(RootComponent); S->SetIntensityUnits(ELightUnits::Candelas); S->SetIntensity(0); S->SetOuterConeAngle(76); S->SetInnerConeAngle(38); S->SetAttenuationRadius(3000); S->SetLightColor(FLinearColor(1, .72f, .42f)); S->SetCastShadows(false); S->SetWorldRotation(FRotator(-90, 0, 0)); S->RegisterComponent(); Pool.Add(S); }
	if (Sky) SkyWas = Sky->GetLightComponent()->Intensity;
	Air = LoadObject<UMaterialParameterCollection>(nullptr, TEXT("/Game/Materials/Hava.Hava")); for (TActorIterator<AActor> It(GetWorld()); It; ++It) { if (auto* A = It->FindComponentByClass<USkyAtmosphereComponent>()) Clear.Add(A); if (auto* C = It->FindComponentByClass<UVolumetricCloudComponent>()) Clear.Add(C); if (auto* F = It->FindComponentByClass<UExponentialHeightFogComponent>()) { Fog = F; FogWas[0] = F->FogDensity; FogWas[1] = F->StartDistance; FogWas[2] = F->FogMaxOpacity; FogHue = F->FogInscatteringLuminance; } }
	if (auto* Look = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Materials/M_BakuDome.M_BakuDome")); Look && Air) { Dome = NewObject<UStaticMeshComponent>(this); Dome->SetupAttachment(RootComponent); Dome->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"))); Dome->SetMaterial(0, Look); Dome->SetCollisionEnabled(ECollisionEnabled::NoCollision); Dome->SetGenerateOverlapEvents(false); Dome->SetCastShadow(false); Dome->bAffectDistanceFieldLighting = Dome->bAffectDynamicIndirectLighting = Dome->bVisibleInRayTracing = false; Dome->SetWorldScale3D(FVector(1.8e5)); Dome->SetVisibility(false); Dome->RegisterComponent(); }
	if (GConfig) { GConfig->GetInt(TEXT("Baku"), TEXT("Hava"), Weather, GGameUserSettingsIni); GConfig->GetBool(TEXT("Baku"), TEXT("Bulaniqliq"), bBlur, GGameUserSettingsIni); } FParse::Value(FCommandLine::Get(), TEXT("Hava="), Weather); if (!Dome) Weather = 0; Weather = FMath::Clamp(Weather, 0, 1); SetBlur(bBlur, false); Apply();
}
void ABakuSky::SetWeather(int32 W, bool bSave)
{
	W = Dome ? FMath::Clamp(W, 0, 1) : 0; if (W != Weather && GetWorld()->GetTimeSeconds() > 3) Veil = .55f; Weather = W; bDirty = true; Settle = 1.5f; if (bSave && GConfig) { GConfig->SetInt(TEXT("Baku"), TEXT("Hava"), Weather, GGameUserSettingsIni); GConfig->Flush(false, GGameUserSettingsIni); }
}
void ABakuSky::SetBlur(bool b, bool bSave)
{
	bBlur = b; bDirty = true; if (auto* V = IConsoleManager::Get().FindConsoleVariable(TEXT("r.MotionBlur.Amount"))) V->Set(b ? TEXT("-1") : TEXT("0"), ECVF_SetByConsole); if (bSave && GConfig) { GConfig->SetBool(TEXT("Baku"), TEXT("Bulaniqliq"), b, GGameUserSettingsIni); GConfig->Flush(false, GGameUserSettingsIni); }
}
// Yağışdan sonra: atmosfer və həcmli buludlar əvəzinə bir dəfə hesablanmış səma (Generator/Tools/sky), zəif və yumşaq günəş, duman, kino rəngləri. D axşama, N gecəyə keçid
void ABakuSky::Rain(float D, float N)
{
	const bool bWet = Weather > 0 && Dome; WetNow = bWet ? KWet : 0; if (bWet != bShown) { bShown = bWet; if (Dome) Dome->SetVisibility(bWet); for (auto& C : Clear) C->SetVisibility(!bWet); if (Fog && !bWet) { Fog->SetFogCutoffDistance(0); Fog->SetFogDensity(FogWas[0]); Fog->SetStartDistance(FogWas[1]); Fog->SetFogMaxOpacity(FogWas[2]); Fog->SetFogInscatteringColor(FogHue); } }
	const float Lamp = FMath::Lerp(FMath::Lerp(KLight, KLightDusk, D), KLightNight, FMath::Pow(N, .22f)); if (Air) if (auto* M = GetWorld()->GetParameterCollectionInstance(Air)) { M->SetScalarParameterValue(TEXT("Wet"), WetNow); M->SetScalarParameterValue(TEXT("Evening"), D); M->SetScalarParameterValue(TEXT("Light"), Lamp); M->SetScalarParameterValue(TEXT("Town"), KTown * N); }
	auto* L = Sun ? Sun->GetLightComponent() : nullptr; if (auto* DL = Cast<UDirectionalLightComponent>(L)) DL->SetLightSourceAngle(bWet ? KSoft : .5357f);
	if (Post) { auto& S = Post->Settings; S.bOverride_MotionBlurAmount = S.bOverride_MotionBlurMax = S.bOverride_VignetteIntensity = S.bOverride_BloomIntensity = S.bOverride_FilmGrainIntensity = S.bOverride_ColorGainHighlights = S.bOverride_ColorGainShadows = S.bOverride_ScreenSpaceReflectionIntensity = S.bOverride_ScreenSpaceReflectionQuality = S.bOverride_ScreenSpaceReflectionMaxRoughness = true; S.MotionBlurAmount = KBlur; S.MotionBlurMax = 4; S.VignetteIntensity = bWet ? KVignette : .12f; S.BloomIntensity = bWet ? KBloom : .675f; S.FilmGrainIntensity = bWet ? KGrain : 0; S.ColorGainHighlights = bWet ? FVector4(1.03, 1, .955, 1) : FVector4(1, 1, 1, 1); S.ColorGainShadows = bWet ? FVector4(.93, .985, 1.05, 1) : FVector4(1, 1, 1, 1); S.ScreenSpaceReflectionIntensity = 100; S.ScreenSpaceReflectionQuality = bWet ? 70 : 50; S.ScreenSpaceReflectionMaxRoughness = bWet ? .55f : .6f; }
	if (!bWet) return; const FVector Noon(.7855, .3256, -.5346), Dusk(-.89, .1045, -.445), Moon(-.4, .55, .6); const bool bMoon = N > .5f; FVector To = FMath::Lerp(Noon, Dusk, D).GetSafeNormal(); if (N > 0 && !bMoon) To.Y = FMath::Lerp(To.Y, -.12, N * 2); if (bMoon) To = Moon;
	if (L) { Sun->SetActorRotation(ToWorld(-To).Rotation()); L->SetIntensity(bDeep ? 0 : bMoon ? .8f * (N * 2 - 1) : FMath::Lerp(KSun, KSunDusk, D) * (1 - FMath::Clamp(N * 2, 0.f, 1.f))); L->SetLightColor(bMoon ? FLinearColor(.7f, .8f, 1) : FMath::Lerp(FLinearColor(1, .95f, .88f), FLinearColor(1, .66f, .38f), D)); }
	if (Fog) { /* səma günbəzi 90 km-dədir: duman ona çatmır, yoxsa buludlar görünmür */ Fog->SetFogCutoffDistance(6.5e6); Fog->SetFogDensity(KFog); Fog->SetStartDistance(KFogFar); Fog->SetFogMaxOpacity(.96f); Fog->SetFogInscatteringColor(FMath::Lerp(FLinearColor(.80f, .82f, .84f), FLinearColor(.36f, .32f, .335f), D) * Lamp + FLinearColor(1, .62f, .34f) * (KTown * N * .6f)); }
	if (Post) { auto& S = Post->Settings; if (!bInside) { S.AutoExposureMinBrightness = FMath::Lerp(FMath::Lerp(KExpLow, KExpLow - 2.6f, D), 2.2f, FMath::Clamp(N * 2.4f, 0.f, 1.f)); S.AutoExposureMaxBrightness = FMath::Lerp(FMath::Lerp(KExpHigh, KExpHigh - 2.f, D), 4.2f, N * N); } if (Sky) Sky->GetLightComponent()->SetIntensity(bDeep ? 0 : SkyWas * KSkyLight); S.ColorSaturation = FVector4(1, 1, 1, KSat); S.ColorContrast = FVector4(1, 1, 1, FMath::Lerp(KContrast, 1.f, N)); S.ColorGamma = FVector4(1, 1, 1, KGamma); }
	if (Mood) if (auto* M = GetWorld()->GetParameterCollectionInstance(Mood)) M->SetScalarParameterValue(TEXT("SunUp"), FMath::Max(0., To.Y));
}
void ABakuSky::Set(int32 P, bool bNow) { /* menyudan birdən dəyişəndə səma və işıq bir neçə kadr köhnə qalır: həmin an qısa qaralma ilə örtülür */ if (bNow && !FMath::IsNearlyEqual(Mix, (float)P) && GetWorld()->GetTimeSeconds() > 3) Veil = .55f; Part = P; if (bNow) Mix = P; bDirty = true; Settle = 1.5f; }
void ABakuSky::Apply()
{
	// Mix: 0 day, 1 dusk, 2 night. Directions are the same as in the first version of the game (x east, y up, z north, towards the light)
	const FVector Day(.5547, .7415, -.3775), Dusk(-.88, .13, -.44), Moon(-.4, .55, .6); const float D = FMath::Clamp(Mix, 0.f, 1.f), N = FMath::Clamp(Mix - 1, 0.f, 1.f), Night = FMath::SmoothStep(.15f, .75f, Mix / 2); const bool bMoon = N > .5f; FVector To = FMath::Lerp(Day, Dusk, D).GetSafeNormal(); if (N > 0 && !bMoon) To.Y = FMath::Lerp(To.Y, -.12, N * 2); if (bMoon) To = Moon;
	if (Sun) { auto* L = Sun->GetLightComponent(); Sun->SetActorRotation(ToWorld(-To).Rotation()); L->SetIntensity(bMoon ? 4.5f * (N * 2 - 1) : FMath::Lerp(90000.f, 26000.f, D) * (1 - FMath::Clamp(N * 2, 0.f, 1.f))); if (bDeep) L->SetIntensity(0); L->SetLightColor(bMoon ? FLinearColor(.62f, .74f, 1) : FLinearColor(1.f, 1.f - .20f * D, 1.f - .40f * D)); }
	if (Post) { auto& S = Post->Settings; S.bOverride_AutoExposureMinBrightness = S.bOverride_AutoExposureMaxBrightness = true; /* günəş sönəndə alt hədd işıqdan əvvəl enir, üst hədd ondan sonra: arada nə ağarma, nə qaralma olur */ S.AutoExposureMinBrightness = FMath::Lerp(FMath::Lerp(12.f, 9.f, D), 2.4f, FMath::Clamp(N * 2.4f, 0.f, 1.f)); S.AutoExposureMaxBrightness = FMath::Lerp(FMath::Lerp(15.f, 12.5f, D), 4.2f, N * N); S.bOverride_AutoExposureSpeedUp = S.bOverride_AutoExposureSpeedDown = true; S.AutoExposureSpeedUp = Settle > 0 ? 30.f : 3.f; S.AutoExposureSpeedDown = Settle > 0 ? 30.f : 1.f; if (bInside) { S.AutoExposureMinBrightness = 5.2f; S.AutoExposureMaxBrightness = 5.9f; } if (Sky) Sky->GetLightComponent()->SetIntensity(bDeep ? 0 : SkyWas * FMath::Lerp(1.45f, 1.f, FMath::Clamp(Mix, 0.f, 1.f))); S.bOverride_ColorSaturation = S.bOverride_ColorContrast = S.bOverride_ColorGamma = true; S.ColorSaturation = FVector4(1, 1, 1, .94); S.ColorContrast = FVector4(1, 1, 1, .97); S.ColorGamma = FVector4(1, 1, 1, 1.03); }
	Rain(D, N);
	ABakuTraffic::NightNow = Night; if (Mood) if (auto* M = GetWorld()->GetParameterCollectionInstance(Mood)) { M->SetScalarParameterValue(TEXT("Night"), Night); M->SetScalarParameterValue(TEXT("Sun"), Sun ? Sun->GetLightComponent()->Intensity : 0); if (!bShown) M->SetScalarParameterValue(TEXT("SunUp"), FMath::Max(0., To.Y)); }
}
void ABakuSky::Tick(float Delta)
{
	Super::Tick(Delta); if (GPart >= 0) { Set(FMath::Clamp(GPart, 0, 2), true); GPart = -1; } if (GHava >= 0) { SetWeather(GHava, false); GHava = -1; } if (GTouched) { GTouched = false; bDirty = true; }
	if (Veil > 0) if (auto* Cm = UGameplayStatics::GetPlayerCameraManager(this, 0)) { if (Veil == .55f) Cm->StartCameraFade(1, 1, 1, FLinearColor::Black, false, true); if ((Veil -= FMath::Min(Delta, .05f)) <= 0) Cm->StartCameraFade(1, 0, .45f, FLinearColor::Black); }
	if (bDirty || !FMath::IsNearlyEqual(Mix, (float)Part)) { Mix = FMath::FInterpConstantTo(Mix, Part, Delta, .45f); bDirty = false; Settle = 1.5f; Apply(); } else if (Settle > 0 && (Settle -= Delta) <= 0) Apply();
	const float Night = ABakuTraffic::Night(); const float Now = GetWorld()->GetTimeSeconds(); if (Now < NextLamps) return; NextLamps = Now + .25f; if (Night < .05f) { for (auto& L : Pool) L->SetIntensity(0); return; }
	const auto* C = UGameplayStatics::GetPlayerCameraManager(this, 0); if (!C) return; const FVector E = C->GetCameraLocation() + C->GetCameraRotation().Vector() * 1500; if (const FIntPoint K = BlockOf(E); K != PostsAt) { PostsAt = K; Posts.Reset(); for (int32 X = -1; X <= 1; X++) for (int32 Y = -1; Y <= 1; Y++) if (const auto* B = City().Block(K + FIntPoint(X, Y))) Posts.Append(B->Posts); } TArray<TPair<double, int32>> L; for (int32 I = 0; I < Posts.Num(); I++) { const double D = FVector::DistSquared(Posts[I], E); if (D < 6.4e7) L.Add({ D, I }); } L.Sort([](const auto& A, const auto& B) { return A.Key < B.Key; }); for (int32 I = 0; I < Pool.Num(); I++) { if (I < L.Num()) { Pool[I]->SetWorldLocation(Posts[L[I].Value]); Pool[I]->SetIntensity(4200 * Night); } else Pool[I]->SetIntensity(0); }
}
